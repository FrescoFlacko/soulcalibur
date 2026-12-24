/* @unit 8c0487a0-8c048920 -round=zero -speed */
/* Cloth collider: pushes two points out of a box through its -z side. */
#include "game/sh4_math.h"

typedef struct {
    char unk_00[6];
    short bone;
    float radius;
} Probe;
typedef struct {
    char unk_00[12];
    float x1, y0, y1, x0;
    char unk_1C[36];
    float m[16];
    float *view;
} Box;
extern Box **g_cloth_own_colliders;
extern float math_vec3_normalize(Vec4 *);
extern void cloth_fit_length_along_dir(Vec4 *, Vec4 *, Vec4 *, float);

int cloth_push_out_neg_z(float scale, Probe *p, Vec4 *tip, Vec4 *base)
{
    Vec4 from, to, along;
    int hit;
    Box *box = g_cloth_own_colliders[p->bone - 2];
    tip->w = 1.0f;
    base->w = 1.0f;
    ld_ext(box->m);
    ftrv(tip, &from);
    hit = box->x0 - p->radius < from.z;
    if (hit) {
        from.z = box->x0 - p->radius + -0.0f;
        from.w = 1.0f;
        ftrv(base, &to);
        along.x = from.x - to.x;
        along.y = from.y - to.y;
        along.z = 0.0f;
        along.w = 0.0f;
        ld_ext(box->view);
        ftrv(&from, tip);
        ftrv(&along, &along);
        if (math_vec3_normalize(&along) > 0.0f)
            cloth_fit_length_along_dir(tip, base, &along, scale);
    }
    return hit;
}
