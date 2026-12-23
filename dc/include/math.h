/* dc/include/math.h - freestanding <math.h> for SH4ZAM (sh-elf has no libm here).
   Declarations only: SH4ZAM's SH4 back-end uses FSCA/FSRRA/FIPR inline asm; the C fallbacks
   that call these are never pulled into the Dreamcast link (dc_gcc_link.py rejects undefined symbols). */
#ifndef DC_MATH_H
#define DC_MATH_H
#define INFINITY (__builtin_inff())
#define NAN (__builtin_nanf(""))
#define HUGE_VALF (__builtin_huge_valf())
#define M_PI 3.14159265358979323846
#define isinf(x) __builtin_isinf(x)
#define isnan(x) __builtin_isnan(x)
#define isfinite(x) __builtin_isfinite(x)
#define signbit(x) __builtin_signbit(x)
#define fabsf(x) __builtin_fabsf(x)
#define copysignf(x, y) __builtin_copysignf(x, y)
#define fminf(x, y) __builtin_fminf(x, y)
#define fmaxf(x, y) __builtin_fmaxf(x, y)
float sqrtf(float), sinf(float), cosf(float), tanf(float), asinf(float), acosf(float), atanf(float);
float atan2f(float, float), powf(float, float), hypotf(float, float), fmodf(float, float);
float floorf(float), ceilf(float), truncf(float), roundf(float), logf(float), expf(float);
float ldexpf(float, int), fmaf(float, float, float);
double sqrt(double), sin(double), cos(double);
#endif
