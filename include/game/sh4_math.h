#ifndef GAME_MATCHED_BAND2_H
#define GAME_MATCHED_BAND2_H

/* Shared declarations for the units between 8C048060 and 8C07FF40. */

/* SHC's SH-4 intrinsics; the build has no <machine.h> on its include path. */
#define ld_ext(m)           _builtin_ld_ext(m)
#define st_ext(m)           _builtin_st_ext(m)
#define ftrv(src, dst)      _builtin_ftrv(src, dst)
#define fipr(a, b)          _builtin_fipr(a, b)
#define fsca(angle, s, c)   _builtin_fsca(angle, s, c)
#define fsrra(x)            _builtin_fsrra(x)
#define prefetch(p)         _builtin_prefetch(p)
#define sqrtf(x)            _builtin_sqrtf(x)
#define fabsf(x)            _builtin_fabsf(x)

typedef struct { float x, y, z; } Vec3;
typedef struct { float x, y, z, w; } Vec4;

#endif
