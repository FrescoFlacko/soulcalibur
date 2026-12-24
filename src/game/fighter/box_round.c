/* @unit 8c048aa0-8c049220 -round=zero -speed */
/* Cloth simulation: capsule colliders and the forces of gravity, lift and stiffness on a cloth link. */
#include "game/sh4_math.h"
#define sub4(a, b, c) _builtin_sub4(a, b, c)

typedef struct { char unk_00[6]; short bone; float radius, half; } Probe;
typedef struct { float radius, low, high, x1, y0, y1, x0; char unk_1C[36]; float m[16]; float *view; } Box;
typedef struct { char unk_00[0x54]; Vec4 dir; char unk_64[0x10]; Vec4 axis; } Joint;
typedef struct { Vec4 x, y, z, w; } Mat;
extern Box **g_cloth_own_colliders;
extern float math_vec3_normalize(Vec4 *);
extern void cloth_fit_length_along_dir(Vec4 *, Vec4 *, Vec4 *, float);
extern void math_mtx_mul(Mat *, float *, Vec4 *);
/* Where the line from a to b meets a circle around the origin; returns the number of points. */
int math_segment_circle_intersect(float *start, float *end, float radius, float *out)
{
    float root, delta_y, radius_sq, nearest, delta_z, len, ay, rr, az, cross, one;
    delta_y = end[1] - (ay = start[1]);
    delta_z = end[2] - (az = start[2]);
    one = 1.0f;
    rr = radius_sq = radius * radius;
    if (delta_y == 0.0f && delta_z == 0.0f) {
        len = ay * ay + az * az;
        *out = one;
        return len == radius_sq;
    }
    len = delta_y * delta_y + delta_z * delta_z;
    cross = az * delta_y - ay * delta_z;
    cross = len * rr - cross * cross;
    if (cross < 0.0f) return 0;
    len = one / len;
    nearest = (-(ay * delta_y) - delta_z * az) * len;
    if (cross == 0.0f) {
        *out = nearest;
        return 1;
    }
    cross = _builtin_sqrtf(cross); root = cross;
    root *= len;
    *out++ = nearest - root;
    *out = nearest + root;
    return 2;
}

/* Pushes two points out of the round side of a box that lies along x. */
int cloth_push_out_capsule_x(float scale, Probe *p, Vec4 *tip, Vec4 *base)
{
    Vec4 from, to;
    float rest[8];
    float hits[2];
    Vec4 along, at;
    float low, high, len, share, x;
    int hit_count;
    Box *box = g_cloth_own_colliders[p->bone - 2];

    tip->w = 1.0f;
    base->w = 1.0f;
    ld_ext(box->m);
    ftrv(tip, &from);
    ftrv(base, &to);
    low = box->high - p->half;
    high = box->low + p->half;
    len = sqrtf(from.y * from.y + from.z * from.z);
    if (low > from.x || from.x > high || !(box->radius + p->radius > len)) {
        hit_count = math_segment_circle_intersect((float *)&to, (float *)&from, box->radius + p->radius, hits);
        if (hit_count <= 0) return 0;
        share = hits[0];
        if (!(share > 0.0f) || share > 1.0f) return 0;
        x = to.x + share * (from.x - to.x);
        if (low > x || x > high) return 0;
    }
    at.x = from.x;
    at.y = from.y / len * (box->radius + p->radius);
    at.z = from.z / len * (box->radius + p->radius);
    at.w = 0.0f;
    sub4(&at, &to, &along);
    math_vec3_normalize(&along);
    along.w = 0.0f;
    cloth_fit_length_along_dir(&at, &to, &along, scale);
    at.w = 1.0f;
    ld_ext(box->view);
    ftrv(&at, tip);
    return 1;
}

/* Pushes two points out of the round side of a box that lies along z. */
int cloth_push_out_capsule_z(float scale, Probe *p, Vec4 *tip, Vec4 *base)
{
    Vec4 from, to;
    float rest[4];
    float hits[2];
    Vec4 along, at;
    Vec3 from_xz, to_xz;
    float low, high, len, share, z;
    int hit_count;
    Box *box = g_cloth_own_colliders[p->bone - 2];

    tip->w = 1.0f;
    base->w = 1.0f;
    ld_ext(box->m);
    ftrv(tip, &from);
    ftrv(base, &to);
    low = box->x0 - p->half;
    high = box->y1 + p->half;
    len = sqrtf(from.x * from.x + from.y * from.y);
    if (low > from.z || from.z > high || !(len > 0.0f) || !(box->radius + p->radius > len)) {
        from_xz.x = to.z;
        from_xz.y = to.y;
        from_xz.z = to.x;
        to_xz.x = from.z;
        to_xz.y = from.y;
        to_xz.z = from.x;
        hit_count = math_segment_circle_intersect((float *)&from_xz, (float *)&to_xz, box->radius + p->radius, hits);
        if (hit_count == 0) return 0;
        share = hits[0];
        if (!(share > 0.0f) || share > 1.0f) return 0;
        z = to.z + share * (from.z - to.z);
        if (low > z || z > high) return 0;
    }
    at.x = from.x / len * (box->radius + p->radius);
    at.y = from.y / len * (box->radius + p->radius);
    at.z = from.z;
    at.w = 0.0f;
    along.x = at.x - to.x;
    along.y = at.y - to.y;
    along.z = at.z - to.z;
    math_vec3_normalize(&along);
    along.w = 0.0f;
    cloth_fit_length_along_dir(&at, &to, &along, scale);
    at.w = 1.0f;
    ld_ext(box->view);
    ftrv(&at, tip);
    return 1;
}

#pragma inline_asm(ld_ext_turned)
static void ld_ext_turned(float *m)
{
        FRCHG
        FMOV.S  @R4+,FR0
        FMOV.S  @R4+,FR4
        FMOV.S  @R4+,FR8
        FMOV.S  @R4+,FR12
        FMOV.S  @R4+,FR1
        FMOV.S  @R4+,FR5
        FMOV.S  @R4+,FR9
        FMOV.S  @R4+,FR13
        FMOV.S  @R4+,FR2
        FMOV.S  @R4+,FR6
        FMOV.S  @R4+,FR10
        FMOV.S  @R4+,FR14
        FMOV.S  @R4+,FR3
        FMOV.S  @R4+,FR7
        FMOV.S  @R4+,FR11
        FMOV.S  @R4+,FR15
        FRCHG
}

void cloth_align_link_twist(float *matrix, float *out, Joint *j)
{
    Mat turn;
    Vec4 turned, result;
    float cosine, sine;

    ld_ext_turned(matrix);
    ftrv(out, &turned);
    cosine = fipr(&j->axis, &turned);
    sine = sqrtf(1.0f - cosine * cosine);
    math_mtx_mul(&turn, matrix, &j->dir);
    ld_ext(&turn);
    turned.x = sine;
    turned.y = 0.0f;
    turned.z = cosine;
    turned.w = 0.0f;
    ftrv(&turned, &result);
    turned.x = -cosine;
    turned.y = 0.0f;
    turned.z = sine;
    turned.w = 0.0f;
    out[0] = result.x;
    out[1] = result.y;
    out[2] = result.z;
    ftrv(&turned, &result);
    out[4] = turn.y.x;
    out[5] = turn.y.y;
    out[6] = turn.y.z;
    out[8] = result.x;
    out[9] = result.y;
    out[10] = result.z;
}

int cloth_force_gravity(float *force, float len)
{
    force[0] = 0.0f;
    force[1] = -len;
    force[2] = 0.0f;
    return 0;
}

int cloth_force_lift(float *force, float len)
{
    force[0] = 0.0f;
    force[1] = len;
    force[2] = 0.0f;
    return 0;
}

int cloth_force_along_vector(float *force, int unused, float *direction, float strength)
{
    force[0] = direction[0] * strength;
    force[1] = direction[1] * strength;
    force[2] = direction[2] * strength;
    return 0;
}

int cloth_force_along_rest(Vec4 *force, Joint *j, float *matrix, float strength)
{
    force->x = j->dir.x;
    force->y = j->dir.y;
    force->z = j->dir.z;
    force->w = 0.0f;
    ld_ext(matrix);
    ftrv(force, force);
    force->x *= strength;
    force->y *= strength;
    force->z *= strength;
    return 0;
}
