#ifndef GAME_W3_B2_DRAW_H
#define GAME_W3_B2_DRAW_H

/* Layouts used by the drawing units of 8C03B700-8C041740. */

/* SHC 5.1 built-in functions */
#define ftrv(s, d) _builtin_ftrv(s, d)
#define ld_ext(m) _builtin_ld_ext(m)
#define prefetch(p) _builtin_prefetch(p)

#define QACR0 (*(int *)0xff000038)
#define QACR1 (*(int *)0xff00003c)

typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct { float x, y, z, w; } Point;
typedef struct { Matrix place, turn; } Placed;
typedef struct { float u, v, w; int pad_0C; } Light;

typedef struct {
    signed char flags, unk_01, pad_02, count;
} Strip;

/* A group of points and the strips that use them */
typedef struct {
    Strip *strips;                      /* 0x00 */
    Point *points;                      /* 0x04 */
    unsigned short first, count;        /* 0x08 */
    int pad_0C[5];
} Group;

typedef struct {
    char pad_00[40];
    int word[4];                        /* 0x28 */
    int pad_38[2];
} Texture;

typedef struct {
    char pad_00[12];
    Matrix *joints;                     /* 0x0C */
    Texture *textures;                  /* 0x10 */
    char pad_14[4];
    Strip *strips;                      /* 0x18 */
    short groups, version;              /* 0x1C */
    Group group[1];                     /* 0x20 */
} Shape;

typedef struct {
    int pad_00[19];
    int scale;                          /* 0x4C */
    Light *lit;                         /* 0x50 */
    Matrix view;                        /* 0x54 */
    Matrix pad_0094[2];
    Matrix eye;                         /* 0x114 */
    char pad_0154[212];
    int unk_0228;
    char pad_022C[1224];
    int *lists;                         /* 0x6F4 */
} Drawing;

typedef struct {
    char pad_00[130];
    unsigned char shade, alpha;         /* 0x82 */
} Skin;

extern Drawing g_render_state;
#endif
