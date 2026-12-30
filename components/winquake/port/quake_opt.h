/**
 * @file quake_opt.h
 * @brief EN: Switches of the speed optimizations. Build the program again after a change.
 *        PL: Przełączniki przyspieszeń. Po zmianie skompiluj program od nowa.
 *
 * EN: They are described in SOURCE.md.
 * PL: Opis jest w SOURCE.PL.md.
 */

#ifndef QUAKE_OPT_H
#define QUAKE_OPT_H

/** EN: 0 = all optimizations off, as in the original WinQuake, for comparisons.
 *  PL: 0 = wszystkie przyspieszenia wyłączone, jak w oryginalnym WinQuake, do porównań. */
#define OPT_ALL					1

#if OPT_ALL

// ---------- From MG24Quake / Z MG24Quake (Nicola Wrachien) ----------

/** EN: Perspective correction every 2^n pixels: 3 = original, 4, 5 = MG24Quake.
 *  PL: Korekcja perspektywy co 2^n pikseli: 3 = oryginał, 4, 5 = MG24Quake. */
#define OPT_SPAN_SHIFT			5
/** EN: Largest number of sounds mixed at a time, 0 = no limit.
 *  PL: Najwięcej dźwięków miksowanych naraz, 0 = bez limitu. */
#define OPT_MAX_SOUNDS			8
/** EN: Largest number of particles, 2048 in the original.
 *  PL: Największa liczba cząsteczek, w oryginale 2048. */
#define OPT_MAX_PARTICLES		512
/** EN: 1 = edge and wall lists outside the stack, in internal memory if there is space.
 *  PL: 1 = listy krawędzi i ścian poza stosem, w pamięci wewnętrznej, jeśli jest miejsce. */
#define OPT_FAST_EDGES			1
/** EN: Limit of edges in a frame, 2400 in the original.
 *  PL: Limit krawędzi w klatce, w oryginale 2400. */
#define OPT_NUM_EDGES			1600
/** EN: Limit of walls in a frame, 800 in the original.
 *  PL: Limit ścian w klatce, w oryginale 800. */
#define OPT_NUM_SURFS			600
/** EN: 1 = brightness table (16 KB) in internal memory if there is space.
 *  PL: 1 = tablica jasności (16 KB) w pamięci wewnętrznej, jeśli jest miejsce. */
#define OPT_FAST_COLORMAP		1

// ---------- From Quake-ESP32S3 / Z Quake-ESP32S3 (recrof) ----------

/** EN: 1 = 1/x computed with FPU instructions instead of division in software.
 *  PL: 1 = 1/x liczone instrukcjami FPU zamiast programowego dzielenia. */
#define OPT_FAST_RECIP			1
/** EN: 1 = walls drawn on two cores. Set 0 if the game hangs.
 *  PL: 1 = ściany rysowane na dwóch rdzeniach. Ustaw 0, gdy gra się zawiesza. */
#define OPT_DUAL_CORE			1

#else

// EN: Values of the original WinQuake.
// PL: Wartości oryginalnego WinQuake.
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
/**
 * @brief EN: Computes 1/x: an approximation from the FPU and two Newton steps.
 *        PL: Liczy 1/x: przybliżenie z FPU i dwa kroki Newtona.
 *
 * @param x EN: Number other than 0.
 *          PL: Liczba różna od 0.
 * @return EN: 1/x, it may differ from division in the last bit.
 *         PL: 1/x, może różnić się od dzielenia na ostatnim bicie.
 */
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
/** EN: Ordinary division, when OPT_FAST_RECIP is 0 or on another processor.
 *  PL: Zwykłe dzielenie, gdy OPT_FAST_RECIP to 0 albo na innym procesorze. */
#define R_Recip(x)		(1.0f / (x))
#endif

#endif
