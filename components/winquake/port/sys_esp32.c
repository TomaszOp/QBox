// sys_esp32.c -- pliki, czas, bledy, konsola i petla glowna

#include "quakedef.h"

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "board.h"
#include "config.h"
#include "quake_main.h"

#define MAX_HUNK		(7*1024*1024)
#define PSRAM_RESERVE	(1060*1024)		// surfcache, z-bufor, dzwiek, bufory plikow

qboolean	isDedicated = false;

/*
===============================================================================

PLIKI

Dane czytamy przez bufor w pamieci wewnetrznej. Bezposredni odczyt do PSRAM
zmusza sterownik karty do pobierania po jednym sektorze.

===============================================================================
*/

#define MAX_HANDLES		10
#define SECTOR			512
#define BOUNCE_SIZE		(32*SECTOR)

static int	sys_fds[MAX_HANDLES];		// fd + 1, 0 = wolny
static byte	*bounce;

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

int Sys_FileOpenWrite (char *path)
{
	int		fd;

	fd = open (path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (fd < 0)
		Sys_Error ("Error opening %s: %s", path, strerror(errno));
	return AddHandle (fd);
}

void Sys_FileClose (int handle)
{
	if (handle < 1)
		return;
	close (sys_fds[handle] - 1);
	sys_fds[handle] = 0;
}

void Sys_FileSeek (int handle, int position)
{
	lseek (sys_fds[handle] - 1, position, SEEK_SET);
}

int Sys_FileRead (int handle, void *dest, int count)
{
	int		fd, total, skew, want, got;

	fd = sys_fds[handle] - 1;
	total = 0;

	while (total < count)
	{
		// Przesuniecie w buforze takie samo jak w sektorze: pelne sektory
		// trafiaja pod wyrownane adresy i ida jednym transferem DMA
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

int Sys_FileWrite (int handle, void *data, int count)
{
	return write (sys_fds[handle] - 1, data, count);
}

int Sys_FileTime (char *path)
{
	struct stat	st;

	return stat (path, &st) == 0 ? 1 : -1;
}

void Sys_mkdir (char *path)
{
	mkdir (path, 0777);
}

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

void Sys_MakeCodeWriteable (unsigned long startaddr, unsigned long length)
{
}

void Sys_HighFPPrecision (void)
{
}

void Sys_LowFPPrecision (void)
{
}

void Sys_Printf (char *fmt, ...)
{
	va_list		argptr;

	va_start (argptr, fmt);
	vprintf (fmt, argptr);
	va_end (argptr);
}

// Nie wolno wrocic z tej funkcji. Powtarzamy komunikat, zeby dalo sie go
// odczytac takze po pozniejszym podlaczeniu konsoli.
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

void Sys_Quit (void)
{
	Host_Shutdown ();
	board_restart ();
}

double Sys_FloatTime (void)
{
	return (double)board_time_us () / (double)1000000;
}

void Sys_Sleep (void)
{
	board_delay_ms (1);
}

// Komendy Quake'a wpisywane w monitorze szeregowym, np. "map e1m1"
char *Sys_ConsoleInput (void)
{
	static char	line[256];
	static int	len;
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

PETLA GLOWNA

===============================================================================
*/

extern int		hunk_size, hunk_low_used, hunk_high_used;				// zone.c
extern unsigned	diag_logic_us, diag_video_us, diag_sound_us;			// host.c
extern unsigned	diag_edge_us, diag_walls_us, diag_models_us, diag_weapon_us, diag_particles_us;	// r_main.c
extern unsigned long long	diag_qc_cycles;							// pr_exec.c
extern int		diag_sound_peak;									// snd_mix.c

// Srednia w ms na klatke od poprzedniego wywolania
static float PerFrame (unsigned now, unsigned *last, int frames)
{
	float	ms = (now - *last) / 1000.0f / frames;

	*last = now;
	return ms;
}

// Z czego sklada sie "rysowanie"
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

// Wlaczniki LOG_* sa w include/config.h. To true i false, wiec nie dzialaja w #if.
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
