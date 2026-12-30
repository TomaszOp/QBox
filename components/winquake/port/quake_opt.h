// quake_opt.h -- przelaczniki optymalizacji. Opis: SOURCE.md
//
// Po zmianie wystarczy ponowne "idf.py build".
// OPT_ALL 0 przywraca zachowanie oryginalnego WinQuake (do porownan).

#ifndef QUAKE_OPT_H
#define QUAKE_OPT_H

#define OPT_ALL					1

#if OPT_ALL

// --- z MG24Quake (Nicola Wrachien)
#define OPT_SPAN_SHIFT			5		// korekcja perspektywy co 2^n pikseli: 3 = oryginal, 4, 5 = MG24Quake
#define OPT_MAX_SOUNDS			8		// najwyzej tyle dzwiekow miksowanych naraz, 0 = bez limitu
#define OPT_MAX_PARTICLES		512		// oryginal: 2048
#define OPT_FAST_EDGES			1		// listy krawedzi i scian w pamieci wewnetrznej zamiast na stosie
#define OPT_NUM_EDGES			1600	// oryginal: 2400
#define OPT_NUM_SURFS			600		// oryginal: 800
#define OPT_FAST_COLORMAP		1		// tablica jasnosci (16 KB) w pamieci wewnetrznej

// --- z Quake-ESP32S3 (recrof)
#define OPT_FAST_RECIP			1		// 1/x instrukcja FPU zamiast programowego dzielenia
#define OPT_DUAL_CORE			1		// sciany na dwoch rdzeniach; 0, gdy gra sie zawiesza

#else

#define OPT_SPAN_SHIFT			3
#define OPT_MAX_SOUNDS			0
#define OPT_MAX_PARTICLES		2048
#define OPT_FAST_EDGES			0
#define OPT_NUM_EDGES			2400
#define OPT_NUM_SURFS			800
#define OPT_FAST_COLORMAP		0
#define OPT_FAST_RECIP			0
#define OPT_DUAL_CORE			0

#endif

#if OPT_FAST_RECIP && defined(__XTENSA__)
// Przyblizenie 1/x z FPU i dwa kroki Newtona.
//
// R_Recip() is copied from quake/mathlib.h of Quake-ESP32S3 by recrof
// (https://github.com/recrof/Quake-ESP32S3), a port of MG24Quake
// (https://github.com/next-hack/MG24Quake). Notices of that file:
// Copyright (C) 1996-1997 Id Software, Inc.
// Copyright (C) 2023-2024 Nicola Wrachien (next-hack in the comments)
//
// This program is free software; you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation; either version 2 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY. See the LICENSE file.
static __inline__ float R_Recip (float x)
{
	float	r, e, one;

	__asm__ ("recip0.s %0, %1" : "=f"(r) : "f"(x));
	__asm__ ("const.s %0, 1" : "=f"(one));
	e = one;
	__asm__ ("msub.s %0, %1, %2" : "+f"(e) : "f"(x), "f"(r));
	__asm__ ("maddn.s %0, %1, %2" : "+f"(r) : "f"(r), "f"(e));
	e = one;
	__asm__ ("msub.s %0, %1, %2" : "+f"(e) : "f"(x), "f"(r));
	__asm__ ("maddn.s %0, %1, %2" : "+f"(r) : "f"(r), "f"(e));
	return r;
}
#else
#define R_Recip(x)		(1.0f / (x))
#endif

#endif
