/* @unit 8c049220-8c049340 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[12]; float len; char unk_10[0x2C]; Vec4 base; char unk_4C[8]; Vec4 dir; char unk_64[0x20]; Vec4 pos; } Bone;
extern float math_vec3_normalize(Vec4 *v);

int cloth_force_toward_anchor(Vec4 *v, Bone *b, float *m, float limit)
{
    float l = b->len, d;
    v->x = l * b->dir.x + b->pos.x;
    v->y = l * b->dir.y + b->pos.y;
    v->z = l * b->dir.z + b->pos.z;
    v->w = 1.0f;
    ld_ext(m);
    ftrv((float *)v, (float *)v);
    v->x -= b->base.x;
    v->y -= b->base.y;
    v->z -= b->base.z;
    if ((d = math_vec3_normalize(v)) > 0.0f) {
        d = sqrtf(d);
        if (d > limit) d = limit;
        v->x *= d;
        v->y *= d;
        v->z *= d;
    }
    if (v->x == 0.0f && v->y == 0.0f && v->z == 0.0f) return 1;
    return 0;
}
