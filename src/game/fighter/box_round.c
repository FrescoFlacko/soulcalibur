/* @unit 8c048aa0-8c049220 -round=zero -speed */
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
int math_segment_circle_intersect(float *a, float *b, float radius, float *out)
{
    float s, dy, q, t, dz, len, ay, rr, az, cross, one;
    dy = b[1] - (ay = a[1]);
    dz = b[2] - (az = a[2]);
    one = 1.0f;
    rr = q = radius * radius;
    if (dy == 0.0f && dz == 0.0f) {
        len = ay * ay + az * az;
        *out = one;
        return len == q;
    }
    len = dy * dy + dz * dz;
    cross = az * dy - ay * dz;
    cross = len * rr - cross * cross;
    if (cross < 0.0f) return 0;
    len = one / len;
    t = (-(ay * dy) - dz * az) * len;
    if (cross == 0.0f) {
        *out = t;
        return 1;
    }
    cross = _builtin_sqrtf(cross); s = cross;
    s *= len;
    *out++ = t - s;
    *out = t + s;
    return 2;
}

/* Pushes two points out of the round side of a box that lies along x. */
int cloth_push_out_capsule_x(float scale, Probe *p, Vec4 *a, Vec4 *b)
{
    Vec4 from, to;
    float rest[8];
    float hits[2];
    Vec4 d, at;
    float low, high, len, t, x;
    int n;
    Box *box = g_cloth_own_colliders[p->bone - 2];

    a->w = 1.0f;
    b->w = 1.0f;
    ld_ext(box->m);
    ftrv(a, &from);
    ftrv(b, &to);
    low = box->high - p->half;
    high = box->low + p->half;
    len = sqrtf(from.y * from.y + from.z * from.z);
    if (low > from.x || from.x > high || !(box->radius + p->radius > len)) {
        n = math_segment_circle_intersect((float *)&to, (float *)&from, box->radius + p->radius, hits);
        if (n <= 0) return 0;
        t = hits[0];
        if (!(t > 0.0f) || t > 1.0f) return 0;
        x = to.x + t * (from.x - to.x);
        if (low > x || x > high) return 0;
    }
    at.x = from.x;
    at.y = from.y / len * (box->radius + p->radius);
    at.z = from.z / len * (box->radius + p->radius);
    at.w = 0.0f;
    sub4(&at, &to, &d);
    math_vec3_normalize(&d);
    d.w = 0.0f;
    cloth_fit_length_along_dir(&at, &to, &d, scale);
    at.w = 1.0f;
    ld_ext(box->view);
    ftrv(&at, a);
    return 1;
}

/* Pushes two points out of the round side of a box that lies along z. */
int cloth_push_out_capsule_z(float scale, Probe *p, Vec4 *a, Vec4 *b)
{
    Vec4 from, to;
    float rest[4];
    float hits[2];
    Vec4 d, at;
    Vec3 ra, rb;
    float low, high, len, t, z;
    int n;
    Box *box = g_cloth_own_colliders[p->bone - 2];

    a->w = 1.0f;
    b->w = 1.0f;
    ld_ext(box->m);
    ftrv(a, &from);
    ftrv(b, &to);
    low = box->x0 - p->half;
    high = box->y1 + p->half;
    len = sqrtf(from.x * from.x + from.y * from.y);
    if (low > from.z || from.z > high || !(len > 0.0f) || !(box->radius + p->radius > len)) {
        ra.x = to.z;
        ra.y = to.y;
        ra.z = to.x;
        rb.x = from.z;
        rb.y = from.y;
        rb.z = from.x;
        n = math_segment_circle_intersect((float *)&ra, (float *)&rb, box->radius + p->radius, hits);
        if (n == 0) return 0;
        t = hits[0];
        if (!(t > 0.0f) || t > 1.0f) return 0;
        z = to.z + t * (from.z - to.z);
        if (low > z || z > high) return 0;
    }
    at.x = from.x / len * (box->radius + p->radius);
    at.y = from.y / len * (box->radius + p->radius);
    at.z = from.z;
    at.w = 0.0f;
    d.x = at.x - to.x;
    d.y = at.y - to.y;
    d.z = at.z - to.z;
    math_vec3_normalize(&d);
    d.w = 0.0f;
    cloth_fit_length_along_dir(&at, &to, &d, scale);
    at.w = 1.0f;
    ld_ext(box->view);
    ftrv(&at, a);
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

void cloth_align_link_twist(float *m, float *out, Joint *j)
{
    Mat turn;
    Vec4 v, r;
    float c, s;

    ld_ext_turned(m);
    ftrv(out, &v);
    c = fipr(&j->axis, &v);
    s = sqrtf(1.0f - c * c);
    math_mtx_mul(&turn, m, &j->dir);
    ld_ext(&turn);
    v.x = s;
    v.y = 0.0f;
    v.z = c;
    v.w = 0.0f;
    ftrv(&v, &r);
    v.x = -c;
    v.y = 0.0f;
    v.z = s;
    v.w = 0.0f;
    out[0] = r.x;
    out[1] = r.y;
    out[2] = r.z;
    ftrv(&v, &r);
    out[4] = turn.y.x;
    out[5] = turn.y.y;
    out[6] = turn.y.z;
    out[8] = r.x;
    out[9] = r.y;
    out[10] = r.z;
}

int cloth_force_gravity(float *v, float len)
{
    v[0] = 0.0f;
    v[1] = -len;
    v[2] = 0.0f;
    return 0;
}

int cloth_force_lift(float *v, float len)
{
    v[0] = 0.0f;
    v[1] = len;
    v[2] = 0.0f;
    return 0;
}

int cloth_force_along_vector(float *v, int unused, float *a, float k)
{
    v[0] = a[0] * k;
    v[1] = a[1] * k;
    v[2] = a[2] * k;
    return 0;
}

int cloth_force_along_rest(Vec4 *v, Joint *j, float *m, float k)
{
    v->x = j->dir.x;
    v->y = j->dir.y;
    v->z = j->dir.z;
    v->w = 0.0f;
    ld_ext(m);
    ftrv(v, v);
    v->x *= k;
    v->y *= k;
    v->z *= k;
    return 0;
}
