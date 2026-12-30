/**
 * @file compat.h
 * @brief EN: Replaces the double functions with float ones. Included automatically in every engine file
 *            (the -include option).
 *        PL: Zamienia funkcje double na float. Dołączany automatycznie do każdego pliku silnika (opcja
 *            -include).
 *
 * EN: The FPU of the ESP32-S3 computes only float. The original calls double functions, which would be
 *     computed in software. floor() stays: FloorDivMod() in mathlib.c needs double precision.
 * PL: FPU w ESP32-S3 liczy tylko float. Oryginał woła funkcje double, które liczyłyby się programowo.
 *     floor() zostaje: FloorDivMod() w mathlib.c potrzebuje precyzji double.
 */

#ifndef QUAKE_COMPAT_H
#define QUAKE_COMPAT_H

#include <math.h>

#include "quake_opt.h"

/** EN: Mathematical functions of the engine in the float version.
 *  PL: Funkcje matematyczne silnika w wersji float. */
#define sqrt(x)     sqrtf(x)
#define sin(x)      sinf(x)
#define cos(x)      cosf(x)
#define tan(x)      tanf(x)
#define atan(x)     atanf(x)
#define atan2(y, x) atan2f(y, x)
#define ceil(x)     ceilf(x)
#define fabs(x)     fabsf(x)

#endif
