/* @unit 8c049cc0-8c04b080 -round=zero -speed */
/* Cloth simulation: cloth_update() runs every cloth, hair and dangling weapon part of a fighter once a frame. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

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

#define COLLIDERS      18
#define WIND_SCALE     0.0026041667f  /* 1/384 */
#define LINK_KIND_K    3
#define LINK_KIND_P    4
#define LINK_KIND_M    5
#define LINK_COLLIDERS 4

/* Steps every cloth, hair and dangling part of one fighter. First it brings the 18 collision shapes along with the
 * bones they hang on, then it takes over the wind that blows on the fighter, and last it walks the two
 * link lists and moves each link with the routine for its kind. A list seen for the first time in a match is reset to
 * its rest pose instead. */
void cloth_update(Body *body)
{
    LinkList **list = g_cloth_state.links[body->side];
    Box **box, *shape;
    Mat *bone;
    Vec4 origin;
    int i, mode;

    if (list[0] == 0 && list[1] == 0) return;
    mode = g_system_mode;

        if (0) mode = 0; /* SHC regalloc barrier */
/* Start over on the first frame of a match; the openings keep their cloth running. */
if (mode != SC_MODE_OPENING && mode != SC_MODE_OPENING_THEATER) {
        if (0) list[0]->count++; /* SHC regalloc barrier */
if (g_match_frame == 0) {
        if (0) ; /* SHC regalloc barrier */
        g_cloth_state.started[body->side][0] = 0;
        g_cloth_state.started[body->side][1] = 0;
    }}

    /* Place the collision shapes: the inverse bone matrix, then the low, high and middle point along the bone. */
    g_cloth_state.ground_height = body->ground_height;
    g_cloth_state.own = g_cloth_state.boxes[body->side];
    box = g_cloth_state.own;
    bone = &body->pose_matrices[2];
    prefetch(box);
    for (i = COLLIDERS; 0 < i; box++, i--, bone++) {
        if ((shape = *box) != 0) {
            
            float axis_x, x, axis_y, y, axis_z, z, mid, low, high;
            ld_ext_turned(bone);
            st_ext(&shape->inverse);
            origin.x = bone->at.x;
            origin.y = bone->at.y;
            origin.z = bone->at.z;
            origin.w = 0.0f;
            ftrv(&origin, &origin);
            shape->inverse.at.x = -origin.x;
            shape->inverse.at.y = -origin.y;
            shape->inverse.at.z = -origin.z;
            axis_x = bone->x.x;
            axis_y = bone->x.y;
            axis_z = bone->x.z;
            x = bone->at.x;
            y = bone->at.y;
            z = bone->at.z;
            low = shape->low;
            shape->low_at.x = axis_x * low + x;
            shape->low_at.y = axis_y * low + y;
            shape->low_at.z = axis_z * low + z;
            high = shape->high;
            shape->high_at.x = axis_x * high + x;
            shape->high_at.y = axis_y * high + y;
            shape->high_at.z = axis_z * high + z;
shape->bone = bone;
mid = (low + high) / 2.0f;

            shape->mid_at.x = x + axis_x * mid;
            shape->mid_at.y = y + axis_y * mid;
            shape->mid_at.z = z + axis_z * mid;
        }
    }

    /* The wind on this fighter. Nothing moves while the game is paused. */
    if (g_system_paused == 0) {
        if (0) ; /* SHC regalloc barrier */
        g_cloth_state.wind.x = g_cloth_state.wind_dir.x = body->wind.x * WIND_SCALE;
        g_cloth_state.wind.y = g_cloth_state.wind_dir.y = body->wind.y * WIND_SCALE;
        g_cloth_state.wind.z = g_cloth_state.wind_dir.z = body->wind.z * WIND_SCALE;
        g_cloth_state.wind_dir.w = math_vec3_normalize(&g_cloth_state.wind);
        g_cloth_state.wind.w = 0.0f;
        g_cloth_state.root = *(Vec4 *)&body->pose_matrices[1].at.x;

        for (i = 0; i <= 1; i++, ++list) {
            LinkList *links = *list;
            if (links != 0) ; else continue;
            {
                Link **slot;
                LinkFn step;
                int left;
                if (g_cloth_state.started[body->side][i] == 0) {
                    step = (LinkFn)&cloth_reset_link;
                    g_cloth_state.started[body->side][i] = 1;
                } else {
                    step = cloth_update_link;
                }

left = links->count, slot = (Link **)links; while (++slot, left-- > 0) {
 Link *link = slot[0];
prefetch(link);

                    switch ((int)link->kind) {
                    case LINK_KIND_M:
                        ((LinkFn)&cloth_place_link)(body, link);
                        break;
                    case LINK_KIND_K:
                        if (step == (LinkFn)&cloth_reset_link) ((LinkFn)&cloth_reset_link)(body, link);
                        else cloth_update_tied_link(body, (Rope *)link);
                        break;
                    case 0:
                    case LINK_KIND_P:
                        (*step)(body, link);
                        break;
                    case 2:
                        if (g_match_scene != SC_SCENE_REPLAY) ((LinkFn)&cloth_place_scaled_attachment)(body, link);
                        break;
                    case 1:
                        ((LinkFn)&cloth_place_fixed_attachment)(body, link);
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

/* Moves one link whose tip is tied to another link. Gravity and wind turn the link around its base, collision shapes
 * and the ground push it out, and a cone around the rest direction limits how far it can bend. The step it took
 * becomes its speed for the next frame, and its bone matrix is turned to follow. */
void cloth_update_tied_link(Body *body, Rope *link)
{
    Vec4 acc, dir, prev, base;
    Mat rest_mat, rot;
    Vec4 next, vec, axis;
    Mat turn;
    int hit = 0, stop, i;
    float base_z, base_y, base_x;
    float limit, speed, x, y, z;
    float len, share;
    float end_x, end_y, end_z;
    Mat *parent = &body->pose_matrices[link->parent];
    Mat *bone = &body->pose_matrices[link->bone];
    
    Box **box;

    ld_ext(parent);
    ftrv(&link->at, &base);
    base_x = base.x; link->base.x = base_x;
    base_y = base.y; link->base.y = base_y;
    base_z = base.z; link->base.z = base_z;
    prev.x = link->tip.x - base_x;
    prev.y = link->tip.y - base_y;
    prev.z = link->tip.z - base_z;
    math_vec3_normalize(&prev);
    if (0) bone++; /* SHC regalloc barrier */
    if (0) base_x++; /* SHC regalloc barrier */
    acc.x = acc.y = acc.z = 0.0f;
    stop = cloth_force_gravity(&next, (Joint *)&link->rest_length, parent, link->rest_length);
    if (link->wind != 0 && g_cloth_wind_strength > 0.0f) {
        prev.w = 0.0f;
        len = (1.0f - fabsf(fipr(&g_cloth_state.wind, &prev))) / 2.0f;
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
        acc.x += next.x * len;
        acc.y += next.y * len;
        acc.z += next.z * len;
    }
    ld_ext_axes(&link->speed, &acc, &link->tip, &next, link->turn_y, link->turn_x);
    { float z, y, x;
    x = next.x - base_x;
    y = next.y - base_y;
    if (0) g_cloth_wind_strength++; /* SHC regalloc barrier */
    z = next.z - base_z;

    dir.x = x;
    if (0) g_system_mode++; /* SHC regalloc barrier */
    dir.y = y;
    dir.z = z;
    }
    math_vec3_normalize(&dir);
    len = link->len;
    { float z, y, x;
    x = dir.x * len + base_x;
    y = dir.y * len + base_y;
    z = dir.z * link->len + base_z;
    limit = len;
    speed = limit * limit;
    
    if (0) x++; /* SHC regalloc barrier */
    next.x = x;
    next.y = y;
    next.z = z;
    }
    next.w = 0.0f;
    box = link->boxes;
    if (0) box++; /* SHC regalloc barrier */
    if (link->target != 0) {
        vec.x = link->target->tip.x;
        vec.y = link->target->tip.y;
        vec.z = link->target->tip.z;
        limit = link->target_reach;
    } else {
        vec.x = link->tip.x;
        vec.y = link->tip.y;
        vec.z = link->tip.z;
    }

    vec.w = 0.0f;

    for (i = LINK_COLLIDERS; 0 < i; i--, box++) {
do ; while (0); /* SHC regalloc barrier */
if (*box == (Box *)0) break;
        if (0) i++; /* SHC regalloc barrier */
if (cloth_push_tied_link_out_of_tube(*box, &next, &base, &vec, speed, limit) != 0) hit = 1;
    }
    {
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
                if (0) g_cloth_state.ground_height++; /* SHC regalloc barrier */
                y = vec.y;
                z = vec.z;
            } else y = g_cloth_state.ground_height;
        }
        dir.x = x - base_x;
        dir.y = y - base_y;
        dir.z = z - base_z;
        math_vec3_normalize(&dir);
    }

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
        } else math_mtx_set_scale(&turn, 1.0f);
        ld_ext(&turn);
        ftrv(&vec, &dir);
    }

    x = dir.x * link->len + base_x;
    y = dir.y * link->len + base_y;
    z = dir.z * link->len + base_z;
    if (hit == 0) {
        if (math_float_is_nan_payload(link->speed.x = x - link->tip.x)) link->speed.x = 0.0f;
        if (0) z = 0.0f; /* SHC regalloc barrier */
        if (math_float_is_nan_payload(link->speed.y = y - link->tip.y)) link->speed.y = 0.0f;
        if (math_float_is_nan_payload(link->speed.z = z - link->tip.z)) link->speed.z = 0.0f;
    } else {
        link->speed.x = 0.0f;
        link->speed.y = 0.0f;
        link->speed.z = 0.0f;
    }

    if (0) base_x++; /* SHC regalloc barrier */
    if (0) base_y++; /* SHC regalloc barrier */
    
    math_mtx_mul_rot(&rest_mat, parent, &link->rest);
    rest_mat.x.w = rest_mat.y.w = rest_mat.z.w = rest_mat.at.x = rest_mat.at.y = rest_mat.at.z = 0.0f;
    rest_mat.at.w = 1.0f;
    ld_ext_turned(&rest_mat);
    dir.w = 0.0f;
    ftrv(&dir, &prev);
    math_vec3_to_angles(&dir, prev.x, prev.y, prev.z);
    turn_matrix(&rot, (int)(dir.y * SC_ANGLE_UNITS), (int)(dir.z * SC_ANGLE_UNITS));
    math_mtx_mul_rot(bone, &rest_mat, &rot);
    if (link->twist) cloth_align_tied_link_twist(parent, (float *)bone, (Joint *)&link->rest_length);
    bone->at.x = base_x;
    bone->at.y = base_y;
    bone->at.z = base_z;
    bone->x.w = bone->y.w = bone->z.w = 0.0f;
    bone->at.w = 1.0f;
    link->tip.x = bone->x.x * link->len + base_x;
    link->tip.y = bone->x.y * link->len + base_y;
    link->tip.z = bone->x.z * link->len + base_z;
}

extern void math_mtx_mul(Mat *, Mat *, Vec4 *);

void cloth_align_tied_link_twist(Mat *matrix, float *out, Joint *j)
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
