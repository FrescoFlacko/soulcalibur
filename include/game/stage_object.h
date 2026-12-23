#ifndef GAME_MATCHED_BAND2_LEAF_H
#define GAME_MATCHED_BAND2_LEAF_H

/* The tasks that sway a model around the place it was put at. */
#include "game/sh4_math.h"

typedef struct { Vec3 x; float xw; Vec3 y; float yw; Vec3 z; float zw; Vec3 t; float tw; } Matrix;
typedef struct { char pad_00[14]; short rx, ry, rz; Vec3 pos; } Place;
typedef struct {
    int index;
    float unk_04;
    Matrix m;
    Place *place;
    Matrix *parent;
    short pad_50, flip;
    Vec3 rot;
    Vec3 speed;                 /* phases of the three rotations, 0 to 1 */
    int pad_6C;
    float stretch_phase;
    float phase, pulse, scale_phase;
    Vec3 rot0;                  /* some keep more phases here instead */
    float unk_8C;
} Leaf;
typedef struct {
    int pad_00, pad_04;
    char *owner;
    int pad_0C, pad_10, pad_14;
    void (*update)(void);
    int pad_1C;
    Vec4 pos;
    char pad_30[16];
    Leaf leaf;
} LeafTask;

extern LeafTask *g_task_current;     /* the running task */
extern Leaf *g_task_current_work;         /* and its data */

extern int rand(void);
extern float rand_lfsr_unit(void);                                /* random, 0 to 1 */
extern float math_sin_turns(float), math_floor(float);          /* sine of a turn, floor */
extern void math_mtx_rot_zyx(Matrix *, float, float, float);        /* rotation, in turns */
extern void math_mtx_rot_zyx_inverse(Matrix *, float, float, float);
extern float math_cos_turns(float);                               /* cosine */
extern void math_mtx_rot_yzx_inverse(Matrix *, float, float, float);
extern void math_mtx_mul(Matrix *, Matrix *, Matrix *);         /* product */

#endif
