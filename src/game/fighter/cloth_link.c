/* @unit 8c049350-8c049cc0 -round=zero -speed */
#include "game/sh4_math.h"

#define sub4(a, b, c) _builtin_sub4(a, b, c)

typedef struct { Vec4 x, y, z, at; } Mat;
typedef struct { unsigned short kind; short unk_02; } Link;
typedef struct { int count; Link *link[1]; } LinkList;
typedef struct {
    float radius, low, high, unk_0C, unk_10, unk_14, unk_18;
    Vec3 low_at, high_at, mid_at;
    Mat inverse;
    Mat *bone;
} Box;
typedef struct {
    LinkList *links[2][2];
    float ground_height;
    Box *boxes[2][18];
    Box **own;
    Vec4 wind, wind_dir;
    short started[2][2];
    Vec4 root;
} Cloth;
typedef struct {
    char unk_0000[0x414];
    Vec3 push;
    char unk_0420[0x5C0C - 0x420];
    int side;
    char unk_5C10[0x5DAC - 0x5C10];
    Mat *bones;
    char unk_5DB0[0x7EAC - 0x5DB0];
    float ground_height;
} Body;
typedef void (*LinkFn)(Body *, Link *);
extern Cloth g_cloth_state;
extern float math_vec3_normalize(Vec4 *);
typedef struct { char unk_00[0x54]; Vec4 dir; char unk_64[0x10]; Vec4 axis; } Joint;
typedef struct { char unk_00[0x44]; Vec3 tip; } Target;
struct Hit_;
typedef void (*HitFn)(struct Hit_ *, Vec4 *, Vec4 *, Vec4 *, float);
typedef struct Hit_ { HitFn hit; } Hit;
typedef struct Joint_ {
    unsigned short kind;
    short bone, parent, wind;
    float rest_length, turn_y, turn_x, len, cone;
    short force_kind, twist;
    Target *target;
    float target_reach;
    Hit *hits[4];
    Vec3 base, tip, speed;
    Vec4 rest;
    char unk_6C[0x20];
    Vec4 at;
} Rope;

#pragma inline_asm(ld_ext_turned)
static void ld_ext_turned(Mat *m)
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

/* 8c04a640 */
extern void math_vec3_cross(void *out, void *a, void *b);
extern void cloth_fit_length_along_dir(Vec4 *, Vec4 *, Vec4 *, float);
extern void math_mtx_rot_axis_sincos(Mat *, Vec4 *, float, float);
extern int math_float_is_nan_payload(float);
extern void math_mtx_mul_rot(Mat *, Mat *, void *);
extern void math_vec3_to_angles(Vec4 *, float, float, float);
extern float g_cloth_wind_strength;
extern void cloth_align_link_twist(Mat *, float *, Joint *);
typedef int (*PullFn)(Vec4 *, Joint *, float, Mat *);
extern PullFn g_cloth_force_table[];

#pragma inline_asm(dot3)
static float dot3(Vec4 *v)
{
        FMOV.S  @R4+,FR0
        FMOV.S  @R4+,FR1
        FMOV.S  @R4+,FR2
        FLDI0   FR3
        FIPR    FV0,FV0
        FMOV    FR3,FR0
}

#pragma inline_asm(ld_ext_axes)
static void ld_ext_axes(void *x, void *y, void *z, Vec4 *out, float a, float b)
{
        FRCHG
        FMOV.S  @R4+,FR0
        FMOV.S  @R4+,FR1
        FMOV.S  @R4,FR2
        FLDI0   FR3
        FMOV.S  @R5+,FR4
        FMOV.S  @R5+,FR5
        FMOV.S  @R5,FR6
        FLDI0   FR7
        FLDI0   FR8
        FLDI0   FR9
        FLDI0   FR10
        FLDI0   FR11
        FMOV.S  @R6+,FR12
        FMOV.S  @R6+,FR13
        FMOV.S  @R6,FR14
        FLDI1   FR15
        FRCHG
        FLDI0   FR6
        FLDI1   FR7
        FTRV    XMTRX,FV4
        ADD     #8,R7
        FMOV.S  FR6,@R7
        FMOV.S  FR5,@-R7
        FMOV.S  FR4,@-R7
}

#pragma inline_asm(turn_matrix)
static void turn_matrix(Mat *m, int y, int z)
{
        LDS     R5,FPUL
        .DATA.W H'F2FD
        ADD     #64,R4
        FLDI0   FR0
        FLDI1   FR1
        LDS     R6,FPUL
        .DATA.W H'F4FD
        FMOV.S  FR1,@-R4
        ADD     #-12,R4
        FMOV    FR2,FR6
        FMUL    FR4,FR6
        FMOV    FR2,FR7
        FMUL    FR5,FR7
        FMOV.S  FR0,@-R4
        FMOV.S  FR3,@-R4
        FMOV.S  FR6,@-R4
        FMOV.S  FR7,@-R4
        FMOV    FR4,FR6
        FNEG    FR6
        FMOV.S  FR0,@-R4
        FMOV.S  FR0,@-R4
        FMOV.S  FR5,@-R4
        FMOV.S  FR6,@-R4
        FMUL    FR3,FR4
        FNEG    FR2
        FMUL    FR3,FR5
        FMOV.S  FR0,@-R4
        FMOV.S  FR2,@-R4
        FMOV.S  FR4,@-R4
        FMOV.S  FR5,@-R4
}

#pragma inline_asm(normalize3)
static float normalize3(Vec4 *out, float x, float y, float z)
{
        FLDI0   FR7
        FIPR    FV4,FV4
        FLDI0   FR0
        FCMP/EQ FR7,FR0
        BT/S    L9901
        FMOV    FR7,FR0
        .DATA.W H'F77D
        ADD     #8,R4
        FMUL    FR7,FR6
        FMUL    FR7,FR5
        FMOV.S  FR6,@R4
        FMUL    FR7,FR4
        FMOV.S  FR5,@-R4
        FMOV.S  FR4,@-R4
L9901:
}

void cloth_update_link(Body *b, Rope *k)
{
    Vec4 acc, dir, prev, p;
    Mat m2, rot;
    Vec4 d, v, axis;
    Mat turn;
    float ty, tz, sq, tx;
    int stop, i, kind;
    float py, px, pz;
    float z, y, speed, x;
    float len, len2;
    Mat *parent = &b->bones[k->parent];
    Mat *m = &b->bones[k->bone];
    Hit **hit, *h;

    ld_ext(parent);
    ftrv(&k->at, &p);
    px = p.x;
    py = p.y;
    pz = p.z;
    k->base.x = px;
    k->base.y = py;
    k->base.z = pz;
    sub4((Vec4 *)&k->tip, &p, &prev);
    math_vec3_normalize(&prev);
    acc.x = acc.y = acc.z = 0.0f;
    kind = k->force_kind;
    if (kind < 6) stop = (*g_cloth_force_table[kind])(&d, (Joint *)&k->rest_length, k->rest_length, parent);
    else {
        d.x = 0.0f;
        d.y = 0.0f;
        d.z = 0.0f;
        stop = 1;
    }
    if (k->wind != 0 && g_cloth_wind_strength > 0.0f) {
        prev.w = 0.0f;
        len = 1.0f - fabsf(fipr(&g_cloth_state.wind, &prev));
        d.x += g_cloth_state.wind_dir.x * len;
        d.y += g_cloth_state.wind_dir.y * len;
        d.z += g_cloth_state.wind_dir.z * len;
        if (d.x == 0.0f && d.y == 0.0f && d.z == 0.0f) stop = 1;
    }
    if (stop == 0) {
        math_vec3_cross(&v, &prev, &d);
        len = sqrtf(dot3(&v));
        math_vec3_cross(&d, &v, &prev);
        math_vec3_normalize(&d);
        acc.x = d.x * len;
        acc.y = d.y * len;
        acc.z = d.z * len;
    }
    ld_ext_axes(&k->speed, &acc, &k->tip, &d, k->turn_y, k->turn_x);
    { float z, y, x;
        x = d.x - px;
        y = d.y - py;
        z = d.z - pz;
        if (0) z++; /* SHC regalloc barrier */
        dir.x = x;
        dir.y = y;
        dir.z = z;
    }
    math_vec3_normalize(&dir);
    len = k->len;
    x = dir.x * len + px;
    y = dir.y * len + py;
    z = dir.z * len + pz;
    if (0) len = 0; /* SHC regalloc barrier */
    if (k->target != 0) {
        Target *q = k->target;
        { float b, c, a;
            a = x - (tx = q->tip.x); b = y - (ty = q->tip.y); c = z - (tz = q->tip.z);
            sq = k->target_reach; sq *= sq; len2 = normalize3(&d, a, b, c); }
        if (len2 > sq) {

            { float z, y, x;
                len2 = k->target_reach;
                x = d.x * len2 + tx; x -= px;
                y = d.y * len2 + ty; y -= py;
                z = d.z * len2 + tz; z -= pz;
                dir.x = x;
                dir.y = y;
                dir.z = z;
            }
            math_vec3_normalize(&dir);
            x = dir.x * len + px;
            y = dir.y * len + py;
            z = dir.z * len + pz;
        }
    }
    hit = k->hits;
    speed = k->len * k->len;
    d.x = x;
    d.y = y;
    d.z = z;
    d.w = 0.0f;
    v.x = k->tip.x;
    v.y = k->tip.y;
    v.z = k->tip.z;
    v.w = 0.0f;
    for (i = 4; i > 0; i--, hit++) {
        if ((h = *hit) != 0) (*h->hit)(*hit, &d, &p, &v, speed);
        else break;
    }
    {
        float x, z, y;
        x = d.x;
        y = d.y;
        z = d.z;
        if (g_cloth_state.ground_height > y) {
            v.x = x;
            v.y = g_cloth_state.ground_height;
            v.z = z;
            v.w = 1.0f;
            d.x = x - px;
            d.y = 0.0f;
            d.z = z - pz;
            if (math_vec3_normalize(&d) > 0.0f) {
                d.w = 0.0f;
                cloth_fit_length_along_dir(&v, &p, &d, (len = k->len) * len);
                x = v.x;
                y = v.y;
                z = v.z;
            } else y = g_cloth_state.ground_height;
        }
        dir.x = x - px;
        dir.y = y - py;
        dir.z = z - pz;
        math_vec3_normalize(&dir);
    }
    if (k->cone > -1.0f) {
        ld_ext(parent);
        ftrv(&k->rest, &v);
        dir.w = 0.0f;
        v.w = 0.0f;
        x = fipr(&v, &dir);
        if (k->cone > x) {
            math_vec3_cross(&axis, &v, &dir);
            if (math_vec3_normalize(&axis) != 0.0f) {
                { float c = k->cone, s = sqrtf(1.0f - c * c);
                    math_mtx_rot_axis_sincos(&turn, &axis, s, c); }
                turn.at.x = turn.at.y = turn.at.z = 0.0f;
                ld_ext(&turn);
                ftrv(&v, &dir);
            } else dir = v;
        }
    }
    { float z, y, x;
        if (0) parent++; /* SHC regalloc barrier */
        x = dir.x * k->len + px;
        y = dir.y * k->len + py;
        z = dir.z * k->len + pz;
        if (math_float_is_nan_payload(k->speed.x = x - k->tip.x)) k->speed.x = 0.0f;
        if (math_float_is_nan_payload(k->speed.y = y - k->tip.y)) k->speed.y = 0.0f;
        if (math_float_is_nan_payload(k->speed.z = z - k->tip.z)) k->speed.z = 0.0f;
    }
    math_mtx_mul_rot(&m2, parent, &k->rest);
    m2.x.w = m2.y.w = m2.z.w = m2.at.x = m2.at.y = m2.at.z = 0.0f;
    m2.at.w = 1.0f;
    ld_ext_turned(&m2);
    dir.w = 0.0f;
    ftrv(&dir, &prev);
    math_vec3_to_angles(&dir, prev.x, prev.y, prev.z);
    turn_matrix(&rot, (int)(dir.y * 65536.0f), (int)(dir.z * 65536.0f));
    math_mtx_mul_rot(m, &m2, &rot);
    if (k->twist != 0) cloth_align_link_twist(parent, (float *)m, (Joint *)&k->rest_length);
    m->at.x = px;
    m->at.y = py;
    m->at.z = pz;
    m->x.w = m->y.w = m->z.w = 0.0f;
    m->at.w = 1.0f;
    k->tip.x = m->x.x * k->len + px;
    k->tip.y = m->x.y * k->len + py;
    k->tip.z = m->x.z * k->len + pz;
}
