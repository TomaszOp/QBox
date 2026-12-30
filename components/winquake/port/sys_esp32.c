/**
 * @file sys_esp32.c
 * @brief EN: System part of the engine: files, time, errors, console, diagnostics and the main loop.
 *        PL: Część systemowa silnika: pliki, czas, błędy, konsola, diagnostyka i pętla główna.
 */

#include "quakedef.h"

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "board.h"
#include "config.h"
#include "quake_main.h"

/** EN: Largest size of the memory for the game data (hunk), in bytes.
 *  PL: Największy rozmiar pamięci na dane gry (hunk), w bajtach. */
#define MAX_HUNK		(7*1024*1024)
/** EN: PSRAM left for the surface cache, z-buffer, sound and file buffers, in bytes.
 *  PL: PSRAM zostawiany na bufor powierzchni, z-bufor, dźwięk i bufory plików, w bajtach. */
#define PSRAM_RESERVE	(1060*1024)

/** EN: true would mean a server without a picture. Always false here.
 *  PL: true oznaczałoby serwer bez obrazu. Tutaj zawsze false. */
qboolean	isDedicated = false;

/*
===============================================================================

FILES / PLIKI

EN: Data is read through a buffer in internal memory. Reading straight to PSRAM
    makes the card driver fetch one sector at a time.
PL: Dane czytamy przez bufor w pamięci wewnętrznej. Bezpośredni odczyt do PSRAM
    zmusza sterownik karty do pobierania po jednym sektorze.

===============================================================================
*/

/** EN: Size of the table of open files. Number 0 is not used.
 *  PL: Rozmiar tablicy otwartych plików. Numer 0 nie jest używany. */
#define MAX_HANDLES		10
/** EN: Sector size of the card in bytes.
 *  PL: Rozmiar sektora karty w bajtach. */
#define SECTOR			512
/** EN: Size of the read buffer in bytes (16 KB).
 *  PL: Rozmiar bufora odczytu w bajtach (16 KB). */
#define BOUNCE_SIZE		(32*SECTOR)

/** EN: System descriptor of each open file increased by 1, 0 = free.
 *  PL: Deskryptor systemowy każdego otwartego pliku powiększony o 1, 0 = wolny. */
static int	sys_fds[MAX_HANDLES];
/** EN: Read buffer in internal memory available to DMA.
 *  PL: Bufor odczytu w pamięci wewnętrznej dostępnej dla DMA. */
static byte	*bounce;

/**
 * @brief EN: Puts an open file in the table. Stops the program when the table is full.
 *        PL: Wpisuje otwarty plik do tablicy. Zatrzymuje program, gdy tablica jest pełna.
 *
 * @param fd EN: System descriptor.
 *           PL: Deskryptor systemowy.
 * @return EN: File number for the engine.
 *         PL: Numer pliku dla silnika.
 */
static int AddHandle (int fd)
{
	int		i;

	for (i=1 ; i<MAX_HANDLES ; i++)
		if (!sys_fds[i])
		{
			sys_fds[i] = fd + 1;
			return i;
		}
	Sys_Error ("out of handles");
	return -1;
}

/**
 * @brief EN: Opens a file for reading.
 *        PL: Otwiera plik do odczytu.
 *
 * @param path EN: File path.
 *             PL: Ścieżka pliku.
 * @param[out] hndl EN: File number, -1 when it cannot be opened.
 *                  PL: Numer pliku, -1, gdy nie da się go otworzyć.
 * @return EN: File size in bytes, -1 when it cannot be opened.
 *         PL: Rozmiar pliku w bajtach, -1, gdy nie da się go otworzyć.
 */
int Sys_FileOpenRead (char *path, int *hndl)
{
	int		fd, size;

	*hndl = -1;
	fd = open (path, O_RDONLY);
	if (fd < 0)
		return -1;

	size = lseek (fd, 0, SEEK_END);
	lseek (fd, 0, SEEK_SET);
	*hndl = AddHandle (fd);
	return size;
}

/**
 * @brief EN: Creates a file or clears an existing one. Stops the program when this fails.
 *        PL: Tworzy plik albo czyści istniejący. Zatrzymuje program, gdy się nie uda.
 *
 * @param path EN: File path.
 *             PL: Ścieżka pliku.
 * @return EN: File number.
 *         PL: Numer pliku.
 */
int Sys_FileOpenWrite (char *path)
{
	int		fd;

	fd = open (path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (fd < 0)
		Sys_Error ("Error opening %s: %s", path, strerror(errno));
	return AddHandle (fd);
}

/**
 * @brief EN: Closes a file.
 *        PL: Zamyka plik.
 *
 * @param handle EN: File number from Sys_FileOpenRead() or Sys_FileOpenWrite().
 *               PL: Numer pliku z Sys_FileOpenRead() albo Sys_FileOpenWrite().
 */
void Sys_FileClose (int handle)
{
	if (handle < 1)
		return;
	close (sys_fds[handle] - 1);
	sys_fds[handle] = 0;
}

/**
 * @brief EN: Moves to a place in a file.
 *        PL: Przechodzi do miejsca w pliku.
 *
 * @param handle   EN: File number from Sys_FileOpenRead() or Sys_FileOpenWrite().
 *                 PL: Numer pliku z Sys_FileOpenRead() albo Sys_FileOpenWrite().
 * @param position EN: Place in bytes from the start of the file.
 *                 PL: Miejsce w bajtach od początku pliku.
 */
void Sys_FileSeek (int handle, int position)
{
	lseek (sys_fds[handle] - 1, position, SEEK_SET);
}

/**
 * @brief EN: Reads data from a file.
 *        PL: Czyta dane z pliku.
 *
 * @param handle EN: File number from Sys_FileOpenRead() or Sys_FileOpenWrite().
 *               PL: Numer pliku z Sys_FileOpenRead() albo Sys_FileOpenWrite().
 * @param[out] dest   EN: Place for the data.
 *                    PL: Miejsce na dane.
 * @param count  EN: Number of bytes.
 *               PL: Liczba bajtów.
 * @return EN: Number of bytes read, less than count at the end of the file or after an error.
 *         PL: Liczba odczytanych bajtów, mniejsza niż count na końcu pliku albo po błędzie.
 */
int Sys_FileRead (int handle, void *dest, int count)
{
	int		fd, total, skew, want, got;

	fd = sys_fds[handle] - 1;
	total = 0;

	while (total < count)
	{
		// EN: The same offset in the buffer as in the sector: full sectors get aligned addresses and go in one
		//     DMA transfer.
		// PL: Przesunięcie w buforze takie samo jak w sektorze: pełne sektory trafiają pod wyrównane adresy i idą
		//     jednym transferem DMA.
		skew = lseek (fd, 0, SEEK_CUR) & (SECTOR-1);
		want = count - total;
		if (want > BOUNCE_SIZE - skew)
			want = BOUNCE_SIZE - skew;

		got = read (fd, bounce + skew, want);
		if (got <= 0)
			break;
		memcpy ((byte *)dest + total, bounce + skew, got);
		total += got;
		if (got < want)
			break;
	}
	return total;
}

/**
 * @brief EN: Writes data to a file.
 *        PL: Zapisuje dane do pliku.
 *
 * @param handle EN: File number from Sys_FileOpenRead() or Sys_FileOpenWrite().
 *               PL: Numer pliku z Sys_FileOpenRead() albo Sys_FileOpenWrite().
 * @param data   EN: Data to write.
 *               PL: Zapisywane dane.
 * @param count  EN: Number of bytes.
 *               PL: Liczba bajtów.
 * @return EN: Number of bytes written, -1 on error.
 *         PL: Liczba zapisanych bajtów, -1 przy błędzie.
 */
int Sys_FileWrite (int handle, void *data, int count)
{
	return write (sys_fds[handle] - 1, data, count);
}

/**
 * @brief EN: Checks whether a file exists. The engine does not need the real time.
 *        PL: Sprawdza, czy plik istnieje. Prawdziwego czasu silnik nie potrzebuje.
 *
 * @param path EN: File path.
 *             PL: Ścieżka pliku.
 * @return EN: 1 = exists, -1 = does not exist.
 *         PL: 1 = istnieje, -1 = nie istnieje.
 */
int Sys_FileTime (char *path)
{
	struct stat	st;

	return stat (path, &st) == 0 ? 1 : -1;
}

/**
 * @brief EN: Creates a directory. Does nothing when it already exists.
 *        PL: Tworzy katalog. Nic nie robi, gdy już istnieje.
 *
 * @param path EN: Directory path.
 *             PL: Ścieżka katalogu.
 */
void Sys_mkdir (char *path)
{
	mkdir (path, 0777);
}

/**
 * @brief EN: Creates the SAVE_DIR and CONFIG_DIR subdirectories on the card if they are missing.
 *        PL: Tworzy na karcie podkatalogi SAVE_DIR i CONFIG_DIR, jeśli ich nie ma.
 *
 * @param dir EN: Game directory.
 *            PL: Katalog gry.
 */
void Sys_PrepareGameDir (char *dir)
{
	char	path[MAX_OSPATH*2];

	snprintf (path, sizeof(path), "%s/%s", dir, SAVE_DIR);
	Sys_mkdir (path);
	snprintf (path, sizeof(path), "%s/%s", dir, CONFIG_DIR);
	Sys_mkdir (path);
}

/*
===============================================================================

SYSTEM

===============================================================================
*/

// EN: Required by the engine, needed only on a PC processor.
// PL: Wymagane przez silnik, potrzebne tylko na procesorze PC.
void Sys_MakeCodeWriteable (unsigned long startaddr, unsigned long length)
{
}

void Sys_HighFPPrecision (void)
{
}

void Sys_LowFPPrecision (void)
{
}

/**
 * @brief EN: Prints text to the serial console.
 *        PL: Wypisuje tekst na konsoli szeregowej.
 *
 * @param fmt EN: Format as in printf(), then the values.
 *            PL: Format jak w printf(), dalej wartości.
 */
void Sys_Printf (char *fmt, ...)
{
	va_list		argptr;

	va_start (argptr, fmt);
	vprintf (fmt, argptr);
	va_end (argptr);
}

/**
 * @brief EN: Stops the program after an error it cannot recover from. Does not return.
 *        PL: Zatrzymuje program po błędzie, z którego nie da się wyjść. Nie wraca.
 *
 * EN: The message repeats every 5 seconds, so it can also be read when the console is connected later.
 * PL: Komunikat powtarza się co 5 sekund, więc da się go odczytać także po późniejszym podłączeniu
 *     konsoli.
 *
 * @param error EN: Format as in printf(), then the values.
 *              PL: Format jak w printf(), dalej wartości.
 */
void Sys_Error (char *error, ...)
{
	static char	text[512];
	va_list		argptr;

	va_start (argptr, error);
	vsnprintf (text, sizeof(text), error, argptr);
	va_end (argptr);

	while (1)
	{
		printf ("\n*** Sys_Error: %s\n", text);
		board_delay_ms (5000);
	}
}

/**
 * @brief EN: Closes the game and restarts the device. Does not return.
 *        PL: Zamyka grę i restartuje urządzenie. Nie wraca.
 */
void Sys_Quit (void)
{
	Host_Shutdown ();
	board_restart ();
}

/**
 * @brief EN: Returns the time since startup.
 *        PL: Zwraca czas od startu.
 *
 * @return EN: Time in seconds.
 *         PL: Czas w sekundach.
 */
double Sys_FloatTime (void)
{
	return (double)board_time_us () / (double)1000000;
}

/**
 * @brief EN: Lets other tasks run for 1 ms.
 *        PL: Oddaje procesor innym zadaniom na 1 ms.
 */
void Sys_Sleep (void)
{
	board_delay_ms (1);
}

/**
 * @brief EN: Collects a Quake command typed in the serial monitor, for example "map e1m1". Does not wait.
 *        PL: Zbiera komendę Quake'a wpisaną w monitorze szeregowym, np. "map e1m1". Nie czeka.
 *
 * @return EN: Whole line or NULL when Enter has not been pressed yet.
 *         PL: Cała linia albo NULL, gdy nie wciśnięto jeszcze Enter.
 */
char *Sys_ConsoleInput (void)
{
	static char	line[256];	// EN: line being typed PL: wpisywana linia
	static int	len;		// EN: its length PL: jej długość
	char		c;

	while (board_console_read (&c, 1) == 1)
	{
		if (c == '\r' || c == '\n')
		{
			if (!len)
				continue;
			line[len] = '\n';
			line[len+1] = 0;
			len = 0;
			return line;
		}
		if (len < (int)sizeof(line) - 2)
			line[len++] = c;
	}
	return NULL;
}

/*
===============================================================================

DIAGNOSTICS AND MAIN LOOP / DIAGNOSTYKA I PĘTLA GŁÓWNA

===============================================================================
*/

// EN: Counters kept in the engine files named on the right, the times only grow.
// PL: Liczniki prowadzone w plikach silnika podanych z prawej, czasy tylko rosną.
extern int		hunk_size, hunk_low_used, hunk_high_used;				// zone.c
extern unsigned	diag_logic_us, diag_video_us, diag_sound_us;			// host.c
extern unsigned	diag_edge_us, diag_walls_us, diag_models_us, diag_weapon_us, diag_particles_us;	// r_main.c
extern unsigned long long	diag_qc_cycles;							// pr_exec.c
extern int		diag_sound_peak;									// snd_mix.c

/**
 * @brief EN: Computes the average time per frame since the previous call.
 *        PL: Liczy średni czas na klatkę od poprzedniego wywołania.
 *
 * @param now    EN: Current value of the counter, in microseconds.
 *               PL: Bieżąca wartość licznika, w mikrosekundach.
 * @param[in,out] last   EN: Value from the previous call, replaced with now.
 *                       PL: Wartość z poprzedniego wywołania, zastępowana przez now.
 * @param frames EN: Number of frames.
 *               PL: Liczba klatek.
 * @return EN: Milliseconds per frame.
 *         PL: Milisekundy na klatkę.
 */
static float PerFrame (unsigned now, unsigned *last, int frames)
{
	float	ms = (now - *last) / 1000.0f / frames;

	*last = now;
	return ms;
}

/**
 * @brief EN: Prints the parts that make up the drawing time.
 *        PL: Wypisuje, z czego składa się czas rysowania.
 *
 * @param drawing EN: Whole drawing time per frame, in milliseconds.
 *                PL: Cały czas rysowania na klatkę, w milisekundach.
 * @param frames  EN: Number of frames.
 *                PL: Liczba klatek.
 */
static void PrintDrawing (float drawing, int frames)
{
	static unsigned	l_edge, l_walls, l_models, l_weapon, l_particles, l_core1, l_core0, l_wait;
	float			edge, walls, models, weapon, particles;
	uint32_t		core1, core0, wait;

	edge = PerFrame (diag_edge_us, &l_edge, frames);
	walls = PerFrame (diag_walls_us, &l_walls, frames);
	models = PerFrame (diag_models_us, &l_models, frames);
	weapon = PerFrame (diag_weapon_us, &l_weapon, frames);
	particles = PerFrame (diag_particles_us, &l_particles, frames);

	printf ("[diag] rysowanie, ms: krawedzie %.1f, sciany %.1f, postacie %.1f, bron %.1f, czasteczki %.1f, reszta %.1f\n",
			edge - walls, walls, models, weapon, particles,
			drawing - edge - models - weapon - particles);
#if OPT_DUAL_CORE
	board_parallel_times (&core1, &core0, &wait);
	printf ("[diag] w tym sciany dzielone, ms: rdzen 1 %.1f, rdzen 0 %.1f, czekanie na rdzen 0 %.1f\n",
			PerFrame (core1, &l_core1, frames), PerFrame (core0, &l_core0, frames),
			PerFrame (wait, &l_wait, frames));
#endif
}

/**
 * @brief EN: Prints the [diag] lines selected with LOG_... in include/config.h.
 *        PL: Wypisuje linie [diag] wybrane przez LOG_... w include/config.h.
 *
 * EN: The switches are true and false, so they do not work in #if.
 * PL: Włączniki to true i false, więc nie działają w #if.
 *
 * @param seconds EN: Time since the previous lines.
 *                PL: Czas od poprzednich linii.
 * @param frames  EN: Number of frames in this time.
 *                PL: Liczba klatek w tym czasie.
 * @param worst   EN: Longest frame in seconds.
 *                PL: Najdłuższa klatka w sekundach.
 */
static void PrintDiag (float seconds, int frames, float worst)
{
	static unsigned	l_logic, l_video, l_sound, l_wait, l_send, l_lines, l_qc;
	float			logic, video, sound, wait, sent, qc;
	unsigned		lines;

	if (LOG_CPU && frames > 0)
	{
		logic = PerFrame (diag_logic_us, &l_logic, frames);
		video = PerFrame (diag_video_us, &l_video, frames);
		sound = PerFrame (diag_sound_us, &l_sound, frames);
		wait = PerFrame (board_lcd_wait_us (), &l_wait, frames);
		sent = PerFrame (board_lcd_send_us (), &l_send, frames);
		qc = PerFrame ((unsigned)(diag_qc_cycles / BOARD_CYCLES_PER_US), &l_qc, frames);
		lines = board_lcd_lines ();

		printf ("[diag] %.1f fps, najdluzsza klatka %.0f ms\n", frames / seconds, worst * 1000);
		printf ("[diag] ms na klatke: logika %.1f (w tym QuakeC %.1f), rysowanie %.1f, czekanie na ekran %.1f, dzwiek %.1f; wysylanie obrazu %.1f (linii %u)\n",
				logic, qc, video - wait, wait, sound, sent, (lines - l_lines) / frames);
		l_lines = lines;
		PrintDrawing (video - wait, frames);
		printf ("[diag] dzwiek: suwak %.1f z 1.0, SOUND_VOLUME %d, najglosniej %d%% pelnej skali\n",
				volume.value, SOUND_VOLUME, diag_sound_peak * 100 / 32767);
		diag_sound_peak = 0;
		board_diag_cpu ();
	}
	if (LOG_MEMORY)
	{
		board_diag_memory ();
		printf ("[diag] pamiec gry KB: %d, zajete %d, na cache %d\n", hunk_size / 1024,
				(hunk_low_used + hunk_high_used) / 1024, (hunk_size - hunk_low_used - hunk_high_used) / 1024);
	}
	if (WIFI_ENABLED && (LOG_CPU || LOG_MEMORY))
		board_diag_wifi ();
}

// EN: Allocates the memory, starts the engine and draws frames without end.
// PL: Przydziela pamięć, uruchamia silnik i bez końca rysuje klatki.
void quake_main (void)
{
	static char			*argv[] = {"quake", NULL};
	static quakeparms_t	parms;
	size_t				hunksize;
	double				now, oldtime;
	double				fpstime, worst = 0;
	int					fpsframe;

	bounce = board_alloc_dma (BOUNCE_SIZE, "bufor SD");
	if (!bounce)
		Sys_Error ("brak pamieci na bufor SD");

	COM_InitArgv (1, argv);
	parms.argc = com_argc;
	parms.argv = com_argv;
	parms.basedir = BOARD_SD_MOUNT;
	parms.membase = board_alloc_hunk (MAX_HUNK, PSRAM_RESERVE, &hunksize);
	parms.memsize = hunksize;
	if (!parms.membase)
		Sys_Error ("brak PSRAM na dane gry");

	Host_Init (&parms);

	oldtime = Sys_FloatTime ();
	fpstime = oldtime;
	fpsframe = host_framecount;

	while (1)
	{
		now = Sys_FloatTime ();
		Host_Frame (now - oldtime);
		oldtime = now;

		if (Sys_FloatTime () - now > worst)
			worst = Sys_FloatTime () - now;
		if (now - fpstime >= LOG_PERIOD_S)
		{
			PrintDiag (now - fpstime, host_framecount - fpsframe, worst);
			fpstime = now;
			fpsframe = host_framecount;
			worst = 0;
		}
	}
}
