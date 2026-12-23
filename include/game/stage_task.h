#ifndef BAND3_H
#define BAND3_H

/* Shared declarations for the game code at 8C07FF40-8C0B7BE0. */

/* SHC 5.1 intrinsics, spelled as in Hitachi's machine.h and private.h: the canonical build does not
 * search the SDK's include folder. */
#define ld_ext(mx)          _builtin_ld_ext(mx)
#define st_ext(mx)          _builtin_st_ext(mx)
#define ftrv(vec1, vec2)    _builtin_ftrv(vec1, vec2)
#define fipr(vec1, vec2)    _builtin_fipr(vec1, vec2)
#define fsca(rad, s, c)     _builtin_fsca(rad, s, c)
#define fsrra(v)            _builtin_fsrra(v)
#define prefetch            _builtin_prefetch

typedef struct { float x, y, z; } Vec3;
typedef struct { float f[16]; } Mtx;

/* Task header. Per-task work data follows it, starting at offset 64. */
typedef struct Task {
    int next, prev;
    struct Task *parent;
    short children, depth, id, wait;
    int state;
    int callbacks[2];
    Vec3 pos;                       /* 0x20 */
    float pos_w;
    int pad_30[2];
    unsigned int param;
    int frames;
} Task;

/* Fields whose owner is not known yet are read by offset. */
#define S32(p, o) (*(int *)((char *)(p) + (o)))
#define U32(p, o) (*(unsigned int *)((char *)(p) + (o)))
#define S16(p, o) (*(short *)((char *)(p) + (o)))
#define U16(p, o) (*(unsigned short *)((char *)(p) + (o)))
#define S8(p, o)  (*(signed char *)((char *)(p) + (o)))
#define U8(p, o)  (*(unsigned char *)((char *)(p) + (o)))
#define F32(p, o) (*(float *)((char *)(p) + (o)))
#define PTR(p, o) (*(char **)((char *)(p) + (o)))

#endif
