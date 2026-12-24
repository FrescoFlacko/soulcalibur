/* @unit 8c049220-8c049340 -round=zero -speed */
/* Cloth force that pulls a link back to where its anchor bone points. */
#include "game/sh4_math.h"

typedef struct {
    char unk_00[12];
    float len;
    char unk_10[0x2C];
    Vec4 base;
    char unk_4C[8];
    Vec4 dir;
    char unk_64[0x20];
    Vec4 pos;
} Bone;
extern float math_vec3_normalize(Vec4 *v);

int cloth_force_toward_anchor(Vec4 *force, Bone *bone, float *matrix, float limit)
{
    float length = bone->len, distance;
    force->x = length * bone->dir.x + bone->pos.x;
    force->y = length * bone->dir.y + bone->pos.y;
    force->z = length * bone->dir.z + bone->pos.z;
    force->w = 1.0f;
    ld_ext(matrix);
    ftrv((float *)force, (float *)force);
    force->x -= bone->base.x;
    force->y -= bone->base.y;
    force->z -= bone->base.z;
    if ((distance = math_vec3_normalize(force)) > 0.0f) {
        distance = sqrtf(distance);
        if (distance > limit)
            distance = limit;
        force->x *= distance;
        force->y *= distance;
        force->z *= distance;
    }
    if (force->x == 0.0f && force->y == 0.0f && force->z == 0.0f)
        return 1;
    return 0;
}
