/* @unit 8c049cc0-8c04b080 -round=zero -speed */
#include "game/sh4_math.h"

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
extern int g_system_mode, g_match_frame, g_system_paused;
extern int g_match_scene;
extern float math_vec3_normalize(Vec4 *);
extern int cloth_place_link;
extern int cloth_reset_link;
extern void cloth_update_link(Body *, Link *);
extern int cloth_place_fixed_attachment;
extern int cloth_place_scaled_attachment;
typedef struct { char unk_00[0x54]; Vec4 dir; char unk_64[0x10]; Vec4 axis; } Joint;
typedef struct { char unk_00[0x44]; Vec3 tip; } Target;
typedef struct Joint_ {
    unsigned short kind;
    short bone, parent, wind;
    float rest_length, turn_y, turn_x, len, cone;
    short unk_1C, twist;
    Target *target;
    float target_reach;
    Box *boxes[4];
    Vec3 base, tip, speed;
    Vec4 rest;
    char unk_6C[0x20];
    Vec4 at;
} Rope;
void cloth_update_tied_link(Body *, Rope *);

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

void cloth_update(Body *b)
{
    LinkList **list = g_cloth_state.links[b->side];
    Box **box, *o;
    Mat *m;
    Vec4 v;
    int i, mode;

    if (list[0] == 0 && list[1] == 0) return;
    mode = g_system_mode;

if (0) mode = 0; /* SHC regalloc barrier */
if (mode != 71 && mode != 47) {
if (0) list[0]->count++; /* SHC regalloc barrier */
if (g_match_frame == 0) {
        if (0) ; /* SHC regalloc barrier */
        g_cloth_state.started[b->side][0] = 0;
        g_cloth_state.started[b->side][1] = 0;
    }}

    g_cloth_state.ground_height = b->ground_height;
    g_cloth_state.own = g_cloth_state.boxes[b->side];
    box = g_cloth_state.own;
    m = &b->bones[2];
    prefetch(box);
    for (i = 18; 0 < i; box++, i--, m++) {
        if ((o = *box) != 0) {
            
            float ax, x, ay, y, az, z, mid, low, high;
            ld_ext_turned(m);
            st_ext(&o->inverse);
            v.x = m->at.x;
            v.y = m->at.y;
            v.z = m->at.z;
            v.w = 0.0f;
            ftrv(&v, &v);
            o->inverse.at.x = -v.x;
            o->inverse.at.y = -v.y;
            o->inverse.at.z = -v.z;
            ax = m->x.x;
            ay = m->x.y;
            az = m->x.z;
            x = m->at.x;
            y = m->at.y;
            z = m->at.z;
            low = o->low;
            o->low_at.x = ax * low + x;
            o->low_at.y = ay * low + y;
            o->low_at.z = az * low + z;
            high = o->high;
            o->high_at.x = ax * high + x;
            o->high_at.y = ay * high + y;
            o->high_at.z = az * high + z;
o->bone = m;
mid = (low + high) / 2.0f;

            o->mid_at.x = x + ax * mid;
            o->mid_at.y = y + ay * mid;
            o->mid_at.z = z + az * mid;
        }
    }

    if (g_system_paused == 0) {
        if (0) ; /* SHC regalloc barrier */
        g_cloth_state.wind.x = g_cloth_state.wind_dir.x = b->push.x * 0.0026041667f;
        g_cloth_state.wind.y = g_cloth_state.wind_dir.y = b->push.y * 0.0026041667f;
        g_cloth_state.wind.z = g_cloth_state.wind_dir.z = b->push.z * 0.0026041667f;
        g_cloth_state.wind_dir.w = math_vec3_normalize(&g_cloth_state.wind);
        g_cloth_state.wind.w = 0.0f;
        g_cloth_state.root = *(Vec4 *)&b->bones[1].at.x;

        for (i = 0; i <= 1; i++, ++list) {
            LinkList *l = *list;
            if (l != 0) ; else continue;
            {
                Link **p;
                LinkFn f;
                int n;
                if (g_cloth_state.started[b->side][i] == 0) {
                    f = (LinkFn)&cloth_reset_link;
                    g_cloth_state.started[b->side][i] = 1;
                } else {
                    f = cloth_update_link;
                }

n = l->count, p = (Link **)l; while (++p, n-- > 0) {
 Link *k = p[0];
prefetch(k);

                    switch ((int)k->kind) {
                    case 5:
                        ((LinkFn)&cloth_place_link)(b, k);
                        break;
                    case 3:
                        if (f == (LinkFn)&cloth_reset_link) ((LinkFn)&cloth_reset_link)(b, k);
                        else cloth_update_tied_link(b, (Rope *)k);
                        break;
                    case 0:
                    case 4:
                        (*f)(b, k);
                        break;
                    case 2:
                        if (g_match_scene != 23) ((LinkFn)&cloth_place_scaled_attachment)(b, k);
                        break;
                    case 1:
                        ((LinkFn)&cloth_place_fixed_attachment)(b, k);
                    }
                }
            }
        }
    }
}

/* 8c04a640 */
extern void math_vec3_cross(void *out, void *a, void *b);
extern int cloth_force_gravity(Vec4 *, Joint *, Mat *, float);
extern int cloth_push_tied_link_out_of_tube(Box *, Vec4 *, Vec4 *, Vec4 *, float, float);
extern void cloth_fit_length_along_dir(Vec4 *, Vec4 *, Vec4 *, float);
extern void math_mtx_rot_axis_sincos(Mat *, Vec4 *, float, float);
extern void math_mtx_set_scale(Mat *, float);
extern int math_float_is_nan_payload(float);
extern void math_mtx_mul_rot(Mat *, Mat *, void *);
extern void math_vec3_to_angles(Vec4 *, float, float, float);
extern float g_cloth_wind_strength;
void cloth_align_tied_link_twist(Mat *, float *, Joint *);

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

void cloth_update_tied_link(Body *b, Rope *k)
{
    Vec4 acc, dir, prev, p;
    Mat m2, rot;
    Vec4 d, v, axis;
    Mat turn;
    int hit = 0, stop, i;
    float pz, py, px;
    float limit, speed, x, y, z;
    float len, t;
    float x2, y2, z2;
    Mat *parent = &b->bones[k->parent];
    Mat *m = &b->bones[k->bone];
    
    Box **box;

    ld_ext(parent);
    ftrv(&k->at, &p);
    px = p.x; k->base.x = px;
    py = p.y; k->base.y = py;
    pz = p.z; k->base.z = pz;
    prev.x = k->tip.x - px;
    prev.y = k->tip.y - py;
    prev.z = k->tip.z - pz;
    math_vec3_normalize(&prev);
    if (0) m++; /* SHC regalloc barrier */
    if (0) px++;
    acc.x = acc.y = acc.z = 0.0f;
    stop = cloth_force_gravity(&d, (Joint *)&k->rest_length, parent, k->rest_length);
    if (k->wind != 0 && g_cloth_wind_strength > 0.0f) {
        prev.w = 0.0f;
        len = (1.0f - fabsf(fipr(&g_cloth_state.wind, &prev))) / 2.0f;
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
        acc.x += d.x * len;
        acc.y += d.y * len;
        acc.z += d.z * len;
    }
    ld_ext_axes(&k->speed, &acc, &k->tip, &d, k->turn_y, k->turn_x);
    { float z, y, x;
    x = d.x - px;
    y = d.y - py;
    if (0) g_cloth_wind_strength++; /* SHC regalloc barrier */
    z = d.z - pz;

    dir.x = x;
    if (0) g_system_mode++; /* SHC regalloc barrier */
    dir.y = y;
    dir.z = z;
    }
    math_vec3_normalize(&dir);
    len = k->len;
    { float z, y, x;
    x = dir.x * len + px;
    y = dir.y * len + py;
    z = dir.z * k->len + pz;
    limit = len;
    speed = limit * limit;
    
    if (0) x++; /* SHC regalloc barrier */
    d.x = x;
    d.y = y;
    d.z = z;
    }
    d.w = 0.0f;
    box = k->boxes;
    if (0) box++; /* SHC regalloc barrier */
    if (k->target != 0) {
        v.x = k->target->tip.x;
        v.y = k->target->tip.y;
        v.z = k->target->tip.z;
        limit = k->target_reach;
    } else {
        v.x = k->tip.x;
        v.y = k->tip.y;
        v.z = k->tip.z;
    }

    v.w = 0.0f;

    for (i = 4; 0 < i; i--, box++) {
do ; while (0);
if (*box == (Box *)0) break;
if (0) i++; /* SHC regalloc barrier */
if (cloth_push_tied_link_out_of_tube(*box, &d, &p, &v, speed, limit) != 0) hit = 1;
    }
    {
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
                if (0) g_cloth_state.ground_height++; /* SHC regalloc barrier */
                y = v.y;
                z = v.z;
            } else y = g_cloth_state.ground_height;
        }
        dir.x = x - px;
        dir.y = y - py;
        dir.z = z - pz;
        math_vec3_normalize(&dir);
    }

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
        } else math_mtx_set_scale(&turn, 1.0f);
        ld_ext(&turn);
        ftrv(&v, &dir);
    }

    x = dir.x * k->len + px;
    y = dir.y * k->len + py;
    z = dir.z * k->len + pz;
    if (hit == 0) {
        if (math_float_is_nan_payload(k->speed.x = x - k->tip.x)) k->speed.x = 0.0f;
        if (0) z = 0.0f; /* SHC regalloc barrier */
        if (math_float_is_nan_payload(k->speed.y = y - k->tip.y)) k->speed.y = 0.0f;
        if (math_float_is_nan_payload(k->speed.z = z - k->tip.z)) k->speed.z = 0.0f;
    } else {
        k->speed.x = 0.0f;
        k->speed.y = 0.0f;
        k->speed.z = 0.0f;
    }

    if (0) px++; /* SHC regalloc barrier */
    if (0) py++;
    
    math_mtx_mul_rot(&m2, parent, &k->rest);
    m2.x.w = m2.y.w = m2.z.w = m2.at.x = m2.at.y = m2.at.z = 0.0f;
    m2.at.w = 1.0f;
    ld_ext_turned(&m2);
    dir.w = 0.0f;
    ftrv(&dir, &prev);
    math_vec3_to_angles(&dir, prev.x, prev.y, prev.z);
    turn_matrix(&rot, (int)(dir.y * 65536.0f), (int)(dir.z * 65536.0f));
    math_mtx_mul_rot(m, &m2, &rot);
    if (k->twist) cloth_align_tied_link_twist(parent, (float *)m, (Joint *)&k->rest_length);
    m->at.x = px;
    m->at.y = py;
    m->at.z = pz;
    m->x.w = m->y.w = m->z.w = 0.0f;
    m->at.w = 1.0f;
    k->tip.x = m->x.x * k->len + px;
    k->tip.y = m->x.y * k->len + py;
    k->tip.z = m->x.z * k->len + pz;
}

extern void math_mtx_mul(Mat *, Mat *, Vec4 *);

void cloth_align_tied_link_twist(Mat *m, float *out, Joint *j)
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
