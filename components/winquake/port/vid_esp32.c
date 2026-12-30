// vid_esp32.c -- obraz: silnik rysuje w 8 bitach, board wysyla to na ILI9341

#include "quakedef.h"
#include "d_local.h"

#include "board.h"
#include "config.h"

#define BASEWIDTH	320
#define BASEHEIGHT	QUAKE_HEIGHT

viddef_t		vid;
unsigned short	d_8to16table[256];
unsigned		d_8to24table[256];

// brak menu trybow graficznych
void (*vid_menudrawfn)(void) = NULL;
void (*vid_menukeyfn)(int key) = NULL;

#if OPT_FAST_EDGES
edge_t	*opt_edges;
surf_t	*opt_surfs;
byte	*opt_spans;
#endif

static uint16_t	palette565[256];	// starszy bajt pierwszy, tak jak chce ILI9341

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

void VID_ShiftPalette (unsigned char *palette)
{
	VID_SetPalette (palette);
}

void VID_Init (unsigned char *palette)
{
	byte	*frame, *cache;
	int		cachesize;

	// Najczesciej uzywane bufory najpierw, zeby trafily do pamieci wewnetrznej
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
	// Piksel gry po przeskalowaniu nie jest kwadratowy, szerokosc / wysokosc:
	vid.aspect = ((float)LCD_PICTURE_WIDTH / BASEWIDTH) / ((float)LCD_PICTURE_HEIGHT / BASEHEIGHT);
#else
	vid.aspect = 1.0;				// piksele ekranu sa kwadratowe
#endif
	vid.numpages = 1;
	vid.colormap = host_colormap;
	vid.fullbright = 256 - LittleLong (*((int *)vid.colormap + 2048));
	vid.buffer = vid.conbuffer = frame;
	vid.rowbytes = vid.conrowbytes = BASEWIDTH;

	D_InitCaches (cache, cachesize);
	VID_SetPalette (palette);
}

void VID_Shutdown (void)
{
}

void VID_Update (vrect_t *rects)
{
	// Zawsze cala klatka: prosciej, a zmiana palety i tak dotyczy calego ekranu
	board_lcd_submit (vid.buffer, vid.width, vid.height, palette565);
}

int VID_SetMode (int modenum, unsigned char *palette)
{
	return 1;
}

void VID_HandlePause (qboolean pause)
{
}

// Ikona dyskietki rysowana wprost na ekranie podczas wczytywania -- pomijamy
void D_BeginDirectRect (int x, int y, byte *pbitmap, int width, int height)
{
}

void D_EndDirectRect (int x, int y, int width, int height)
{
}
