/* Shared by the units at 8c0b7be0-8c0fdf40: SHC 5.1 intrinsics and raw field access for objects not typed yet. */
#ifndef BAND4_H
#define BAND4_H

#define ftrv(src, dst)      _builtin_ftrv(src, dst)
#define ld_ext(m)           _builtin_ld_ext(m)
#define st_ext(m)           _builtin_st_ext(m)
#define mtrx4mul(a, b)      _builtin_mtrx4mul(a, b)
#define fipr(a, b)          _builtin_fipr(a, b)
#define fsca(ang, s, c)     _builtin_fsca(ang, s, c)
#define fsrra(x)            _builtin_fsrra(x)
#define prefetch(p)         _builtin_prefetch(p)
#define fabs(x)             _builtin_fabsf(x)
#define sqrt(x)             _builtin_sqrtf(x)

#define S8(p, o)   (*(signed char *)((char *)(p) + (o)))
#define U8(p, o)   (*(unsigned char *)((char *)(p) + (o)))
#define S16(p, o)  (*(short *)((char *)(p) + (o)))
#define U16(p, o)  (*(unsigned short *)((char *)(p) + (o)))
#define S32(p, o)  (*(int *)((char *)(p) + (o)))
#define U32(p, o)  (*(unsigned int *)((char *)(p) + (o)))
#define F32(p, o)  (*(float *)((char *)(p) + (o)))
#define PTR(p, o)  (*(char **)((char *)(p) + (o)))

typedef struct { float x, y, z; } Vec3;
typedef struct { float x, y, z, w; } Vec4;
typedef struct {
    float m00, m01, m02, m03;
    float m10, m11, m12, m13;
    float m20, m21, m22, m23;
    float m30, m31, m32, m33;
} Mtx;

#endif
