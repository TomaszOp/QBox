/**
 * @file board.h
 * @brief EN: Border between the engine and ESP-IDF: everything the engine needs from the hardware.
 *        PL: Granica między silnikiem a ESP-IDF: wszystko, czego silnik potrzebuje od sprzętu.
 *
 * EN: Only plain C types: the Quake headers (false/true, byte) conflict with ESP-IDF, so the engine files
 *     include board.h and never the ESP-IDF headers.
 * PL: Tylko zwykłe typy C: nagłówki Quake'a (false/true, byte) kłócą się z ESP-IDF, więc pliki silnika
 *     dołączają board.h, a nigdy nagłówków ESP-IDF.
 */

#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>
#include <stddef.h>

/** EN: Directory where the SD card is available to the program.
 *  PL: Katalog, w którym program widzi kartę SD. */
#define BOARD_SD_MOUNT "/sdcard"

/** EN: Button numbers. The order must match the data-b numbers in net/web/index.html.
 *  PL: Numery przycisków. Kolejność musi pasować do numerów data-b w net/web/index.html. */
enum {
    BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT,
    BTN_FIRE, BTN_USE, BTN_JUMP, BTN_STRAFE, BTN_WEAPON,
    BTN_STRAFE_R, BTN_STRAFE_L, BTN_MENU,
    // EN: Only on the web page (SWIM_DOWN also as STRAFE + JUMP).
    // PL: Tylko na stronie WWW (SWIM_DOWN także jako STRAFE + JUMP).
    BTN_SWIM_DOWN, BTN_PREV_WEAPON, BTN_LOOK_UP, BTN_LOOK_DOWN,
    BTN_COUNT       // EN: number of buttons PL: liczba przycisków
};

/**
 * @brief EN: Starts the hardware: console, buttons, display, SD card and network. Call it once, before
 *            the engine.
 *        PL: Uruchamia sprzęt: konsolę, przyciski, ekran, kartę SD i sieć. Wołać raz, przed silnikiem.
 */
void board_init(void);

// ---------- Time and system / Czas i system ----------

/**
 * @brief EN: Returns the time since startup.
 *        PL: Zwraca czas od startu.
 *
 * @return EN: Time in microseconds.
 *         PL: Czas w mikrosekundach.
 */
int64_t board_time_us(void);

/**
 * @brief EN: Stops the calling task and lets other tasks run.
 *        PL: Wstrzymuje wołające zadanie i oddaje procesor innym.
 *
 * @param ms EN: Time in milliseconds.
 *           PL: Czas w milisekundach.
 */
void board_delay_ms(int ms);

/** EN: Processor cycles in one microsecond (240 MHz).
 *  PL: Cykle procesora w jednej mikrosekundzie (240 MHz). */
#define BOARD_CYCLES_PER_US 240

/**
 * @brief EN: Reads the cycle counter of the current core.
 *        PL: Odczytuje licznik cykli bieżącego rdzenia.
 *
 * EN: Cheaper than board_time_us(), for the hottest loops. It wraps around about every 18 s, so measure
 *     only short periods on one core.
 * PL: Tańszy pomiar niż board_time_us(), do najgorętszych pętli. Przepełnia się co ok. 18 s, więc mierz
 *     tylko krótkie odcinki na jednym rdzeniu.
 *
 * @return EN: Number of cycles.
 *         PL: Liczba cykli.
 */
static __inline__ uint32_t board_cycles(void)
{
    uint32_t n;
    __asm__ __volatile__ ("rsr.ccount %0" : "=a"(n));
    return n;
}

/**
 * @brief EN: Restarts the device. Does not return.
 *        PL: Restartuje urządzenie. Nie wraca.
 */
void board_restart(void);

// ---------- Memory / Pamięć ----------

/**
 * @brief EN: Allocates fast internal memory, or PSRAM when there is too little of it.
 *        PL: Przydziela szybką pamięć wewnętrzną, a gdy jest jej za mało, PSRAM.
 *
 * @param size EN: Size in bytes.
 *             PL: Rozmiar w bajtach.
 * @param name EN: Name for the log.
 *             PL: Nazwa do logu.
 * @return EN: Memory filled with zeros or NULL when there is too little of it.
 *         PL: Pamięć wypełniona zerami albo NULL, gdy jest jej za mało.
 */
void *board_alloc_fast(size_t size, const char *name);

/**
 * @brief EN: Allocates PSRAM.
 *        PL: Przydziela PSRAM.
 *
 * @param size EN: Size in bytes.
 *             PL: Rozmiar w bajtach.
 * @param name EN: Name for the log.
 *             PL: Nazwa do logu.
 * @return EN: Memory filled with zeros or NULL when there is too little of it.
 *         PL: Pamięć wypełniona zerami albo NULL, gdy jest jej za mało.
 */
void *board_alloc_psram(size_t size, const char *name);

/**
 * @brief EN: Allocates internal memory available to DMA.
 *        PL: Przydziela pamięć wewnętrzną dostępną dla DMA.
 *
 * @param size EN: Size in bytes.
 *             PL: Rozmiar w bajtach.
 * @param name EN: Name for the log.
 *             PL: Nazwa do logu.
 * @return EN: Memory filled with zeros or NULL when there is too little of it.
 *         PL: Pamięć wypełniona zerami albo NULL, gdy jest jej za mało.
 */
void *board_alloc_dma(size_t size, const char *name);

/**
 * @brief EN: Allocates the largest possible block of PSRAM for the data of the game (the hunk).
 *        PL: Przydziela możliwie największy blok PSRAM na dane gry (hunk).
 *
 * @param max     EN: Largest size in bytes.
 *                PL: Największy rozmiar w bajtach.
 * @param reserve EN: Bytes to leave in the largest free block for other buffers.
 *                PL: Bajty, które mają zostać w największym wolnym bloku na inne bufory.
 * @param[out] size    EN: Size of the allocated block in bytes.
 *                     PL: Rozmiar przydzielonego bloku w bajtach.
 * @return EN: Memory filled with zeros or NULL when there is too little of it.
 *         PL: Pamięć wypełniona zerami albo NULL, gdy jest jej za mało.
 */
void *board_alloc_hunk(size_t max, size_t reserve, size_t *size);

// ---------- Display / Ekran ----------

/**
 * @brief EN: Hands over a frame, which is sent to the display in the background from core 0.
 *        PL: Oddaje klatkę, która jest wysyłana do ekranu w tle z rdzenia 0.
 *
 * EN: Waits until the previous frame has been sent, then copies the new one. Unchanged lines
 *     at the bottom are not sent.
 * PL: Czeka, aż poprzednia klatka zostanie wysłana, i kopiuje nową. Niezmienione linie na dole
 *     nie są wysyłane.
 *
 * @param fb       EN: 8-bit frame, one palette index per pixel, line after line.
 *                 PL: Klatka 8-bitowa, jeden indeks palety na piksel, linia po linii.
 * @param width    EN: Frame width, at most 320 pixels.
 *                 PL: Szerokość klatki, najwyżej 320 pikseli.
 * @param height   EN: Frame height, at most 240 lines.
 *                 PL: Wysokość klatki, najwyżej 240 linii.
 * @param pal565be EN: 256 colours in RGB565, high byte first.
 *                 PL: 256 kolorów w RGB565, starszy bajt pierwszy.
 */
void board_lcd_submit(const uint8_t *fb, int width, int height, const uint16_t *pal565be);

/**
 * @brief EN: Tells how long the engine has waited for the display.
 *        PL: Podaje, jak długo silnik czekał na ekran.
 * @return EN: Microseconds since the start. The counter only grows and wraps around after about 71 minutes of waiting.
 *         PL: Mikrosekundy od startu. Licznik tylko rośnie, a po ok. 71 minutach czekania liczy od zera.
 */
uint32_t board_lcd_wait_us(void);

/**
 * @brief EN: Tells how long sending the frames has taken.
 *        PL: Podaje, ile trwało wysyłanie klatek.
 * @return EN: Microseconds since the start. The counter only grows and wraps around after about 71 minutes of sending.
 *         PL: Mikrosekundy od startu. Licznik tylko rośnie, a po ok. 71 minutach wysyłania liczy od zera.
 */
uint32_t board_lcd_send_us(void);

/**
 * @brief EN: Tells how many frame lines have been sent.
 *        PL: Podaje, ile linii klatek wysłano.
 * @return EN: Number of lines since the start, before scaling. The counter only grows.
 *         PL: Liczba linii od startu, przed skalowaniem. Licznik tylko rośnie.
 */
uint32_t board_lcd_lines(void);

// ---------- Diagnostics / Diagnostyka ----------

/**
 * @brief EN: Prints the load of both cores since the previous call.
 *        PL: Wypisuje obciążenie obu rdzeni od poprzedniego wywołania.
 */
void board_diag_cpu(void);

/**
 * @brief EN: Prints the free memory and the placement of the engine buffers.
 *        PL: Wypisuje wolną pamięć i położenie buforów silnika.
 */
void board_diag_memory(void);

/**
 * @brief EN: Prints the Wi-Fi status and the address of the web page.
 *        PL: Wypisuje stan Wi-Fi i adres strony WWW.
 */
void board_diag_wifi(void);

// ---------- Sound / Dźwięk ----------

/**
 * @brief EN: Starts the task that plays a ring buffer in the background.
 *        PL: Uruchamia zadanie, które w tle odtwarza bufor pierścieniowy.
 *
 * @param ring   EN: Buffer: 16-bit stereo samples.
 *               PL: Bufor: próbki 16-bitowe stereo.
 * @param frames EN: Buffer length in frames, a multiple of 64.
 *               PL: Długość bufora w ramkach, wielokrotność 64.
 * @param rate   EN: Sampling rate in Hz, equal to AUDIO_MIX_RATE.
 *               PL: Częstotliwość próbkowania w Hz, równa AUDIO_MIX_RATE.
 * @return EN: 1 on success, 0 on error.
 *         PL: 1, gdy się udało, 0 przy błędzie.
 */
int board_audio_start(int16_t *ring, int frames, int rate);

/**
 * @brief EN: Tells which part of the ring buffer is being played.
 *        PL: Podaje, która część bufora jest odtwarzana.
 *
 * @return EN: Position in frames.
 *         PL: Pozycja w ramkach.
 */
int board_audio_pos(void);

// ---------- Drawing on two cores / Rysowanie na dwóch rdzeniach ----------

/**
 * @brief EN: Starts the task that helps with drawing on core 0.
 *        PL: Uruchamia zadanie, które pomaga w rysowaniu na rdzeniu 0.
 *
 * @return EN: 1 on success, 0 = too little memory, everything is drawn on one core.
 *         PL: 1, gdy się udało, 0 = za mało pamięci, wszystko rysuje jeden rdzeń.
 */
int board_parallel_init(void);

/**
 * @brief EN: Wakes the helper before a series of jobs. Until board_parallel_end() it actively waits for
 *            them.
 *        PL: Budzi pomocnika przed serią zleceń. Do board_parallel_end() czeka on na nie aktywnie.
 */
void board_parallel_begin(void);

/**
 * @brief EN: Lets the helper sleep after a series of jobs.
 *        PL: Pozwala pomocnikowi zasnąć po serii zleceń.
 */
void board_parallel_end(void);

/**
 * @brief EN: Gives the helper one job. Each accepted job must be followed by board_parallel_finish().
 *        PL: Zleca pomocnikowi jedno zadanie. Po każdym przyjętym zleceniu trzeba wywołać
 *            board_parallel_finish().
 *
 * @param fn  EN: Function to run on core 0.
 *            PL: Funkcja do wykonania na rdzeniu 0.
 * @param arg EN: Its argument.
 *            PL: Jej argument.
 * @return EN: 1 = accepted, 0 = the helper is not working, do the job yourself.
 *         PL: 1 = przyjęte, 0 = pomocnik nie działa, wykonaj zadanie sam.
 */
int board_parallel_post(void (*fn)(void *), void *arg);

/**
 * @brief EN: Waits until the job is done. Does it on the calling core if the helper has not started it
 *            yet.
 *        PL: Czeka na wykonanie zlecenia. Jeśli pomocnik jeszcze go nie zaczął, wykonuje je na wołającym
 *            rdzeniu.
 */
void board_parallel_finish(void);

/**
 * @brief EN: Reads the time counters of shared drawing. They are in microseconds and only grow.
 *        PL: Odczytuje liczniki czasu wspólnego rysowania. Są w mikrosekundach i tylko rosną.
 *
 * @param[out] core1 EN: Work of core 1.
 *                   PL: Praca rdzenia 1.
 * @param[out] core0 EN: Work of core 0.
 *                   PL: Praca rdzenia 0.
 * @param[out] wait  EN: Waiting of core 1 for core 0.
 *                   PL: Czekanie rdzenia 1 na rdzeń 0.
 */
void board_parallel_times(uint32_t *core1, uint32_t *core0, uint32_t *wait);

// ---------- Input / Wejście ----------

/**
 * @brief EN: Reads the buttons on GPIO and on the web page.
 *        PL: Odczytuje przyciski na GPIO i na stronie WWW.
 *
 * @return EN: Mask: bit n = button n (BTN_...) is pressed.
 *         PL: Maska: bit n = przycisk n (BTN_...) jest wciśnięty.
 */
uint32_t board_buttons(void);

/**
 * @brief EN: Reads the stick on the web page. Call it after board_buttons().
 *        PL: Odczytuje gałkę na stronie WWW. Wołać po board_buttons().
 *
 * @param[out] speed EN: Turning speed from -100 (left) to 100 (right), 0 when the stick is not used.
 *                   PL: Prędkość obrotu od -100 (w lewo) do 100 (w prawo), 0, gdy gałka nie jest używana.
 * @return EN: 1 = the stick is used, 0 = not used.
 *         PL: 1 = gałka jest używana, 0 = nieużywana.
 */
int board_turn(int *speed);

/**
 * @brief EN: Reads the characters typed in the console. Does not wait for them.
 *        PL: Odczytuje znaki wpisane w konsoli. Nie czeka na nie.
 *
 * @param[out] buf EN: Place for the characters, without a zero at the end.
 *                 PL: Miejsce na znaki, bez zera na końcu.
 * @param len EN: Size of the place in bytes.
 *            PL: Rozmiar miejsca w bajtach.
 * @return EN: Number of characters read, 0 = none.
 *         PL: Liczba odczytanych znaków, 0 = brak.
 */
int board_console_read(char *buf, int len);

#endif
