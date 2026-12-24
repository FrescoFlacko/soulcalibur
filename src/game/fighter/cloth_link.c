/* @unit 8c049350-8c049cc0 -round=zero -speed */
/* Cloth simulation: moves one free link and turns its bone to follow. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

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
    Vec3 wind;
    char unk_0420[0x5C0C - 0x420];
    int side;
    char unk_5C10[0x5DAC - 0x5C10];
    Mat *pose_matrices;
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

#define FORCE_KINDS    6
#define LINK_COLLIDERS 4

/* Moves one free link: turns it around its base by force and wind, keeps the tip within reach of the link it is tied
 * to, pushes it out of the collision shapes and the ground, and limits the bend to a cone around the rest direction.
 * The step it took becomes its speed for the next frame, and its bone matrix is turned to follow. */
void cloth_update_link(Body *body, Rope *link)
{
    Vec4 acc, dir, prev, base;
    Mat rest_mat, rot;
    Vec4 next, vec, axis;
    Mat turn;
    float target_y, target_z, reach_sq, target_x;
    int stop, i, kind;
    float base_y, base_x, base_z;
    float z, y, speed, x;
    float len, gap;
    Mat *parent = &body->pose_matrices[link->parent];
    Mat *bone = &body->pose_matrices[link->bone];
    Hit **hit, *shape;

    ld_ext(parent);
    ftrv(&link->at, &base);
    base_x = base.x;
    base_y = base.y;
    base_z = base.z;
    link->base.x = base_x;
    link->base.y = base_y;
    link->base.z = base_z;
    sub4((Vec4 *)&link->tip, &base, &prev);
    math_vec3_normalize(&prev);
    acc.x = acc.y = acc.z = 0.0f;
    kind = link->force_kind;
    if (kind < FORCE_KINDS) stop = (*g_cloth_force_table[kind])(&next, (Joint *)&link->rest_length,
        link->rest_length, parent);
    else {
        next.x = 0.0f;
        next.y = 0.0f;
        next.z = 0.0f;
        stop = 1;
    }
    if (link->wind != 0 && g_cloth_wind_strength > 0.0f) {
        prev.w = 0.0f;
        len = 1.0f - fabsf(fipr(&g_cloth_state.wind, &prev));
        next.x += g_cloth_state.wind_dir.x * len;
        next.y += g_cloth_state.wind_dir.y * len;
        next.z += g_cloth_state.wind_dir.z * len;
        if (next.x == 0.0f && next.y == 0.0f && next.z == 0.0f) stop = 1;
    }
    if (stop == 0) {
        math_vec3_cross(&vec, &prev, &next);
        len = sqrtf(dot3(&vec));
        math_vec3_cross(&next, &vec, &prev);
        math_vec3_normalize(&next);
        acc.x = next.x * len;
        acc.y = next.y * len;
        acc.z = next.z * len;
    }
    ld_ext_axes(&link->speed, &acc, &link->tip, &next, link->turn_y, link->turn_x);
    { float z, y, x;
        x = next.x - base_x;
        y = next.y - base_y;
        z = next.z - base_z;
        if (0) z++; /* SHC regalloc barrier */
        dir.x = x;
        dir.y = y;
        dir.z = z;
    }
    math_vec3_normalize(&dir);
    len = link->len;
    x = dir.x * len + base_x;
    y = dir.y * len + base_y;
    z = dir.z * len + base_z;
    if (0) len = 0; /* SHC regalloc barrier */
    if (link->target != 0) {
        Target *target = link->target;
        { float body, cosine, offset_x;
            offset_x = x - (target_x = target->tip.x);
            body = y - (target_y = target->tip.y);
            cosine = z - (target_z = target->tip.z);
            reach_sq = link->target_reach;
            reach_sq *= reach_sq;
            gap = normalize3(&next, offset_x, body, cosine);
        }
        if (gap > reach_sq) {

            { float z, y, x;
                gap = link->target_reach;
                x = next.x * gap + target_x; x -= base_x;
                y = next.y * gap + target_y; y -= base_y;
                z = next.z * gap + target_z; z -= base_z;
                dir.x = x;
                dir.y = y;
                dir.z = z;
            }
            math_vec3_normalize(&dir);
            x = dir.x * len + base_x;
            y = dir.y * len + base_y;
            z = dir.z * len + base_z;
        }
    }
    hit = link->hits;
    speed = link->len * link->len;
    next.x = x;
    next.y = y;
    next.z = z;
    next.w = 0.0f;
    vec.x = link->tip.x;
    vec.y = link->tip.y;
    vec.z = link->tip.z;
    vec.w = 0.0f;
    for (i = LINK_COLLIDERS; i > 0; i--, hit++) {
        if ((shape = *hit) != 0) (*shape->hit)(*hit, &next, &base, &vec, speed);
        else break;
    }
    {
        float x, z, y;
        x = next.x;
        y = next.y;
        z = next.z;
        if (g_cloth_state.ground_height > y) {
            vec.x = x;
            vec.y = g_cloth_state.ground_height;
            vec.z = z;
            vec.w = 1.0f;
            next.x = x - base_x;
            next.y = 0.0f;
            next.z = z - base_z;
            if (math_vec3_normalize(&next) > 0.0f) {
                next.w = 0.0f;
                cloth_fit_length_along_dir(&vec, &base, &next, (len = link->len) * len);
                x = vec.x;
                y = vec.y;
                z = vec.z;
            } else y = g_cloth_state.ground_height;
        }
        dir.x = x - base_x;
        dir.y = y - base_y;
        dir.z = z - base_z;
        math_vec3_normalize(&dir);
    }
    if (link->cone > -1.0f) {
        ld_ext(parent);
        ftrv(&link->rest, &vec);
        dir.w = 0.0f;
        vec.w = 0.0f;
        x = fipr(&vec, &dir);
        if (link->cone > x) {
            math_vec3_cross(&axis, &vec, &dir);
            if (math_vec3_normalize(&axis) != 0.0f) {
                { float cosine = link->cone, sine = sqrtf(1.0f - cosine * cosine);
                    math_mtx_rot_axis_sincos(&turn, &axis, sine, cosine); }
                turn.at.x = turn.at.y = turn.at.z = 0.0f;
                ld_ext(&turn);
                ftrv(&vec, &dir);
            } else dir = vec;
        }
    }
    { float z, y, x;
        if (0) parent++; /* SHC regalloc barrier */
        x = dir.x * link->len + base_x;
        y = dir.y * link->len + base_y;
        z = dir.z * link->len + base_z;
        if (math_float_is_nan_payload(link->speed.x = x - link->tip.x)) link->speed.x = 0.0f;
        if (math_float_is_nan_payload(link->speed.y = y - link->tip.y)) link->speed.y = 0.0f;
        if (math_float_is_nan_payload(link->speed.z = z - link->tip.z)) link->speed.z = 0.0f;
    }
    math_mtx_mul_rot(&rest_mat, parent, &link->rest);
    rest_mat.x.w = rest_mat.y.w = rest_mat.z.w = rest_mat.at.x = rest_mat.at.y = rest_mat.at.z = 0.0f;
    rest_mat.at.w = 1.0f;
    ld_ext_turned(&rest_mat);
    dir.w = 0.0f;
    ftrv(&dir, &prev);
    math_vec3_to_angles(&dir, prev.x, prev.y, prev.z);
    turn_matrix(&rot, (int)(dir.y * SC_ANGLE_UNITS), (int)(dir.z * SC_ANGLE_UNITS));
    math_mtx_mul_rot(bone, &rest_mat, &rot);
    if (link->twist != 0) cloth_align_link_twist(parent, (float *)bone, (Joint *)&link->rest_length);
    bone->at.x = base_x;
    bone->at.y = base_y;
    bone->at.z = base_z;
    bone->x.w = bone->y.w = bone->z.w = 0.0f;
    bone->at.w = 1.0f;
    link->tip.x = bone->x.x * link->len + base_x;
    link->tip.y = bone->x.y * link->len + base_y;
    link->tip.z = bone->x.z * link->len + base_z;
}
