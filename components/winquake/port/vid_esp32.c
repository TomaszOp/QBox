/**
 * @file vid_esp32.c
 * @brief EN: Picture: the engine draws in 8 bits, components/board/lcd.c sends it to the display.
 *        PL: Obraz: silnik rysuje w 8 bitach, a components/board/lcd.c wysyła go do ekranu.
 */

#include "quakedef.h"
#include "d_local.h"

#include "board.h"
#include "config.h"

/** EN: Size of the game picture in pixels.
 *  PL: Rozmiar obrazu gry w pikselach. */
#define BASEWIDTH	320
#define BASEHEIGHT	QUAKE_HEIGHT

/** EN: Description of the screen for the engine.
 *  PL: Opis ekranu dla silnika. */
viddef_t		vid;
/** EN: Palettes for 16-bit and 24-bit modes. Required by the engine, not used here.
 *  PL: Palety dla trybów 16- i 24-bitowych. Wymagane przez silnik, tutaj nieużywane. */
unsigned short	d_8to16table[256];
unsigned		d_8to24table[256];

/** EN: Functions of the video mode menu. NULL = there is no such menu.
 *  PL: Funkcje menu trybów graficznych. NULL = nie ma takiego menu. */
void (*vid_menudrawfn)(void) = NULL;
void (*vid_menukeyfn)(int key) = NULL;

#if OPT_FAST_EDGES
/** EN: Lists of edges, walls and spans used by r_main.c and r_edge.c. In the original they are on the
 *      stack.
 *  PL: Listy krawędzi, ścian i odcinków używane przez r_main.c i r_edge.c. W oryginale leżą na stosie. */
edge_t	*opt_edges;
surf_t	*opt_surfs;
byte	*opt_spans;
#endif

/** EN: RGB565 colour of each palette index, high byte first, as the display wants it.
 *  PL: Kolor RGB565 dla każdego indeksu palety, starszy bajt pierwszy, tak jak chce ekran. */
static uint16_t	palette565[256];

/**
 * @brief EN: Converts the palette of the game to RGB565.
 *        PL: Zamienia paletę gry na RGB565.
 *
 * @param palette EN: 256 colours, 3 bytes each: red, green, blue.
 *                PL: 256 kolorów po 3 bajty: czerwony, zielony, niebieski.
 */
void VID_SetPalette (unsigned char *palette)
{
	int			i;
	unsigned	r, g, b, c;

	for (i=0 ; i<256 ; i++, palette+=3)
	{
		r = palette[0];
		g = palette[1];
		b = palette[2];
		c = ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3);
		palette565[i] = (c >> 8) | (c << 8);
	}
}

/**
 * @brief EN: Changes the palette during the game, for example when the player is hit.
 *        PL: Zmienia paletę w trakcie gry, np. po trafieniu gracza.
 *
 * @param palette EN: As in VID_SetPalette().
 *                PL: Jak w VID_SetPalette().
 */
void VID_ShiftPalette (unsigned char *palette)
{
	VID_SetPalette (palette);
}

/**
 * @brief EN: Allocates the drawing buffers and describes the screen to the engine. Stops the program when
 *            there is too little memory.
 *        PL: Przydziela bufory rysowania i opisuje silnikowi ekran. Zatrzymuje program, gdy brakuje
 *            pamięci.
 *
 * @param palette EN: As in VID_SetPalette().
 *                PL: Jak w VID_SetPalette().
 */
void VID_Init (unsigned char *palette)
{
	byte	*frame, *cache;
	int		cachesize;

	// EN: The most used buffers first, so that they get internal memory.
	// PL: Najczęściej używane bufory najpierw, żeby trafiły do pamięci wewnętrznej.
	frame = board_alloc_fast (BASEWIDTH*BASEHEIGHT, "obraz");
#if OPT_FAST_COLORMAP
	{
		byte *map = board_alloc_fast (256*VID_GRADES, "colormap");
		if (map)
		{
			memcpy (map, host_colormap, 256*VID_GRADES);
			host_colormap = map;
		}
	}
#endif
#if OPT_FAST_EDGES
	opt_edges = board_alloc_fast ((NUMSTACKEDGES+2)*sizeof(edge_t), "krawedzie");
	opt_surfs = board_alloc_fast ((NUMSTACKSURFACES+2)*sizeof(surf_t), "sciany");
	opt_spans = board_alloc_fast (MAXSPANS*sizeof(espan_t)+CACHE_SIZE, "odcinki");
	if (!opt_edges || !opt_surfs || !opt_spans)
		Sys_Error ("VID_Init: brak pamieci na listy krawedzi");
#endif
#if OPT_DUAL_CORE
	board_parallel_init ();
#endif
	d_pzbuffer = board_alloc_fast (BASEWIDTH*BASEHEIGHT*sizeof(short), "z-bufor");
	cachesize = D_SurfaceCacheForRes (BASEWIDTH, BASEHEIGHT);
	cache = board_alloc_psram (cachesize, "surfcache");
	if (!frame || !d_pzbuffer || !cache)
		Sys_Error ("VID_Init: brak pamieci");

	vid.width = vid.conwidth = BASEWIDTH;
	vid.height = vid.conheight = BASEHEIGHT;
	vid.maxwarpwidth = WARP_WIDTH;
	vid.maxwarpheight = WARP_HEIGHT;
#if LCD_SCALING
	// EN: A game pixel is not square after scaling. This is its width divided by its height.
	// PL: Piksel gry po przeskalowaniu nie jest kwadratowy. To jego szerokość podzielona przez wysokość.
	vid.aspect = ((float)LCD_PICTURE_WIDTH / BASEWIDTH) / ((float)LCD_PICTURE_HEIGHT / BASEHEIGHT);
#else
	vid.aspect = 1.0;				// EN: the pixels of the display are square PL: piksele ekranu są kwadratowe
#endif
	vid.numpages = 1;
	vid.colormap = host_colormap;
	vid.fullbright = 256 - LittleLong (*((int *)vid.colormap + 2048));
	vid.buffer = vid.conbuffer = frame;
	vid.rowbytes = vid.conrowbytes = BASEWIDTH;

	D_InitCaches (cache, cachesize);
	VID_SetPalette (palette);
}

// EN: Required by the engine, nothing to do on this device.
// PL: Wymagana przez silnik, na tym urządzeniu nie ma nic do zrobienia.
void VID_Shutdown (void)
{
}

/**
 * @brief EN: Sends the finished frame to the display.
 *        PL: Wysyła gotową klatkę do ekranu.
 *
 * @param rects EN: Changed parts of the picture, not used.
 *              PL: Zmienione części obrazu, nieużywane.
 */
void VID_Update (vrect_t *rects)
{
	// EN: Always the whole frame. lcd.c finds the unchanged lines at the bottom itself.
	// PL: Zawsze cała klatka. Niezmienione linie na dole lcd.c znajduje sam.
	board_lcd_submit (vid.buffer, vid.width, vid.height, palette565);
}

/**
 * @brief EN: Changes the video mode. There is only one here.
 *        PL: Zmienia tryb graficzny. Tutaj jest tylko jeden.
 *
 * @param modenum EN: Not used.
 *                PL: Nieużywany.
 * @param palette EN: Not used.
 *                PL: Nieużywany.
 * @return EN: Always 1 = success.
 *         PL: Zawsze 1 = udało się.
 */
int VID_SetMode (int modenum, unsigned char *palette)
{
	return 1;
}

// EN: Required by the engine, nothing to do on this device.
// PL: Wymagana przez silnik, na tym urządzeniu nie ma nic do zrobienia.
void VID_HandlePause (qboolean pause)
{
}

// EN: Icon of a disk drawn straight on the screen while loading. Left out.
// PL: Ikona dyskietki rysowana wprost na ekranie podczas wczytywania. Pominięta.
void D_BeginDirectRect (int x, int y, byte *pbitmap, int width, int height)
{
}

void D_EndDirectRect (int x, int y, int width, int height)
{
}
