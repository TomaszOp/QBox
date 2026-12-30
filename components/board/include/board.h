// Granica miedzy silnikiem a ESP-IDF.
// Tylko zwykle typy C: naglowki Quake'a (false/true, byte) kloca sie z IDF,
// wiec pliki silnika dolaczaja board.h, a nigdy naglowkow IDF.

#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>
#include <stddef.h>

#define BOARD_SD_MOUNT "/sdcard"

// Kolejnosc musi pasowac do numerow data-b w net/web/index.html
enum {
    BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT,
    BTN_FIRE, BTN_USE, BTN_JUMP, BTN_STRAFE, BTN_WEAPON,
    BTN_STRAFE_R, BTN_STRAFE_L, BTN_MENU,
    // tylko na stronie WWW (SWIM_DOWN takze jako STRAFE + JUMP)
    BTN_SWIM_DOWN, BTN_PREV_WEAPON, BTN_LOOK_UP, BTN_LOOK_DOWN,
    BTN_COUNT
};

void board_init(void);

// czas i system
int64_t board_time_us(void);
void board_delay_ms(int ms);

// Licznik cykli biezacego rdzenia: tanszy pomiar niz board_time_us(), do goracych petli.
// Przepelnia sie co ok. 18 s, wiec mierz tylko krotkie odcinki na jednym rdzeniu.
#define BOARD_CYCLES_PER_US 240
static __inline__ uint32_t board_cycles(void)
{
    uint32_t n;
    __asm__ __volatile__ ("rsr.ccount %0" : "=a"(n));
    return n;
}
void board_restart(void);

// pamiec
void *board_alloc_fast(size_t size, const char *name);   // wewnetrzna, w razie braku PSRAM
void *board_alloc_psram(size_t size, const char *name);
void *board_alloc_dma(size_t size, const char *name);
void *board_alloc_hunk(size_t max, size_t reserve, size_t *size);

// ekran: kopiuje klatke 8-bit i wysyla ja w tle z rdzenia 0, bez niezmienionych linii na dole
void board_lcd_submit(const uint8_t *fb, int width, int height, const uint16_t *pal565be);

// liczniki czasu w us, stale rosna: czekanie silnika na ekran i wysylanie klatek
uint32_t board_lcd_wait_us(void);
uint32_t board_lcd_send_us(void);
uint32_t board_lcd_lines(void);               // wyslane linie obrazu, tez stale rosnie

// logi diagnostyczne: obciazenie rdzeni od poprzedniego wywolania, pamiec, siec
void board_diag_cpu(void);
void board_diag_memory(void);
void board_diag_wifi(void);

// dzwiek: zadanie w tle odtwarza bufor pierscieniowy (stereo, 16 bit)
int board_audio_start(int16_t *ring, int frames, int rate);   // 0 = blad
int board_audio_pos(void);                                    // pozycja w ramkach

// podzial rysowania na dwa rdzenie (opis w parallel.c)
int board_parallel_init(void);
void board_parallel_begin(void);
void board_parallel_end(void);
int board_parallel_post(void (*fn)(void *), void *arg);       // 0 = wykonaj sam
void board_parallel_finish(void);

// liczniki czasu w us, stale rosna: praca rdzenia 1 i 0 nad wspolnymi scianami oraz czekanie na rdzen 0
void board_parallel_times(uint32_t *core1, uint32_t *core0, uint32_t *wait);

// wejscie
uint32_t board_buttons(void);                 // bit n = przycisk n wcisniety (GPIO albo strona WWW)
int board_turn(int *speed);                   // galka na stronie: 1 = uzywana, speed od -100 (lewo) do 100
int board_console_read(char *buf, int len);   // znaki z konsoli, nie blokuje

#endif
