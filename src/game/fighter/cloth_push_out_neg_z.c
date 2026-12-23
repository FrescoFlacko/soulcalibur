/* @unit 8c0487a0-8c048920 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[6]; short bone; float radius; } Probe;
typedef struct { char unk_00[12]; float x1, y0, y1, x0; char unk_1C[36]; float m[16]; float *view; } Box;
extern Box **g_cloth_own_colliders;
extern float math_vec3_normalize(Vec4 *);
extern void cloth_fit_length_along_dir(Vec4 *, Vec4 *, Vec4 *, float);

int cloth_push_out_neg_z(float scale, Probe *p, Vec4 *a, Vec4 *b)
{
    Vec4 from, to, d;
    int hit;
    Box *box = g_cloth_own_colliders[p->bone - 2];
    a->w = 1.0f;
    b->w = 1.0f;
    ld_ext(box->m);
    ftrv(a, &from);
    hit = box->x0 - p->radius < from.z;
    if (hit) {
        from.z = box->x0 - p->radius + -0.0f;
        from.w = 1.0f;
        ftrv(b, &to);
        d.x = from.x - to.x;
        d.y = from.y - to.y;
        d.z = 0.0f;
        d.w = 0.0f;
        ld_ext(box->view);
        ftrv(&from, a);
        ftrv(&d, &d);
        if (math_vec3_normalize(&d) > 0.0f) cloth_fit_length_along_dir(a, b, &d, scale);
    }
    return hit;
}
