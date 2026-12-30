// Dolaczany automatycznie do kazdego pliku silnika (opcja -include).
//
// FPU w ESP32-S3 obsluguje tylko float. Oryginal wola funkcje double, ktore
// liczylyby sie programowo, wiec podmieniamy je na wersje float.
// floor() zostaje: FloorDivMod() w mathlib.c potrzebuje precyzji double.

#ifndef QUAKE_COMPAT_H
#define QUAKE_COMPAT_H

#include <math.h>

#include "quake_opt.h"

#define sqrt(x)     sqrtf(x)
#define sin(x)      sinf(x)
#define cos(x)      cosf(x)
#define tan(x)      tanf(x)
#define atan(x)     atanf(x)
#define atan2(y, x) atan2f(y, x)
#define ceil(x)     ceilf(x)
#define fabs(x)     fabsf(x)

#endif
