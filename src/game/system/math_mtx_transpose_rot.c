/* @unit 8c04c9e0-8c04cc28 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    float xx, xy, xz, xw;
    float yx, yy, yz, yw;
    float zx, zy, zz, zw;
    float tx, ty, tz, tw;
} Matrix;

extern float math_atan2_turns(float, float);

/* Transposes the 3x3 part of a matrix. */
void math_mtx_transpose_rot(Matrix *m)
{
    float t;
    t = m->yx; m->yx = m->xy; m->xy = t;
    t = m->zx; m->zx = m->xz; m->xz = t;
    t = m->zy; m->zy = m->yz; m->yz = t;
}

/* Copies a matrix with its 3x3 part transposed. */
void math_mtx_copy_transpose_rot(float *d, float *s)
{
    float z;
    d[0] = s[0]; d[4] = s[1]; d[8] = s[2];
    d[1] = s[4]; d[5] = s[5]; d[9] = s[6];
    d[2] = s[8]; d[6] = s[9]; d[10] = s[10];
    z = 0.0f;
    d[3] = z; d[7] = z; d[11] = z;
    d[15] = 1.0f;
    d[12] = s[12]; d[13] = s[13]; d[14] = s[14];
}

/* The angles that point along (x, y, z). */
void math_vec3_to_angles(Vec3 *out, float x, float y, float z)
{
    float a;
    if (x != 0.0f || y != 0.0f) {
        a = math_atan2_turns(y, x);
        out->z = a;
        out->x = -a;
        out->y = -math_atan2_turns(z, sqrtf(x * x + y * y));
    } else {
        out->z = 0.0f;
        out->x = 0.0f;
        if (z != 0.0f) out->y = -math_atan2_turns(z, 0.0f);
        else out->y = 0.0f;
    }
}

/* The squared distance from c to the line through a and b; *t is how far along it the nearest point lies. */
float math_point_line_dist_sq(Vec3 *a, Vec3 *b, Vec3 *c, float *t)
{
    Vec4 d, e, v;
    float len, s;
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    d.w = 0.0f;
    len = fipr(&d, &d);
    e.x = c->x - a->x;
    e.y = c->y - a->y;
    e.z = c->z - a->z;
    e.w = 0.0f;
    if (len == 0.0f) {
        *t = 0.0f;
        return fipr(&e, &e);
    }
    *t = s = fipr(&d, &e) / len;
    v.x = a->x + d.x * s - c->x;
    v.y = a->y + d.y * s - c->y;
    v.z = a->z + d.z * s - c->z;
    v.w = 0.0f;
    return fipr(&v, &v);
}
