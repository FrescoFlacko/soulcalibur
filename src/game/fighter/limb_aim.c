/* @unit 8c0447e0-8c0454c0 -round=zero -speed */
/* Solves arms and legs so that hands and feet reach their goals. */
#include "game/sc_gameplay_defs.h"
#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define ftrv(s, d) _builtin_ftrv(s, d)
#define ld_ext(m) _builtin_ld_ext(m)
typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct {
    float x, y, z, w;
} Vec4;
/* What the pose code shares */
typedef struct {
    float small, large, unk_08;
    float turn; /* 0x0C */
    int heading; /* 0x10 */
    int looking; /* 0x14 */
    signed char *hands; /* 0x18 */
    Matrix *root; /* 0x1C */
    Vec4 *goals; /* 0x20 */
    Vec4 goal; /* 0x24 */
} Rig;
typedef struct {
    char pad_0000[0x7904];
    float waist_turn; /* 0x7904 */
    char pad_7908[0xDD4];
} Fighter;
extern Rig g_pose_rig;
extern Fighter g_fighters[2];
extern signed char k_pose_packed_joint_order[], k_limb_root_joints[], g_limb_goal_link_parents[],
    g_pose_joint_parents_limb_goals[];
extern float g_limb_aim_pole[], g_limb_aim_weight;
extern void math_vec3_to_angles(Vec4 *, float, float, float);
extern void math_mtx_rot_zyx_bams(Matrix *, int, int, int);
extern void pose_aim_limb(Matrix *, Matrix *, float *, Vec4 *, float, float, float, float);
extern void pose_solve_two_bone_ik(Matrix *, Matrix *, Matrix *, Matrix *, float, float, float,
                                   float, float, int);
extern void math_mtx_mul(Matrix *, Matrix *, Matrix *);
extern void math_mtx_set_scale(Matrix *, float);
extern void math_mtx_rot_y(Matrix *, float);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);
extern int pose_turn_neck(int, Matrix *, float *, int);
extern void math_mtx_transpose_rot(Matrix *);
void pose_solve_limb(Matrix *to, Matrix *model, Matrix *from, int roll, float upper, float lower,
                     int mode)
{
    Vec4 angle, spare;
    Matrix middle;
    Vec4 at;
    float reach_x, reach_y, reach_z;
    float x, y, z;

    reach_x = (x = to->x) - from->x;
    reach_y = (y = to->y) - from->y;
    reach_z = (z = to->z) - from->z;
    math_vec3_to_angles(&angle, reach_x, reach_y, reach_z);
    math_mtx_rot_zyx_bams(&middle, roll, angle.y * SC_ANGLE_UNITS, angle.z * SC_ANGLE_UNITS);
    middle.x = middle.y = middle.z = 0.0f;
    if (g_limb_aim_weight > 0.0f) {
        pose_aim_limb(&middle, from, g_limb_aim_pole, &at, g_limb_aim_weight, reach_x, reach_y,
                      reach_z);
        x = at.x;
        if (0)
            lower = upper; /* SHC regalloc barrier */
        y = at.y;
        if (0)
            upper = lower; /* SHC regalloc barrier */
        z = at.z;
    }
    pose_solve_two_bone_ik(to, model, from, &middle, upper, lower, x, y, z, mode);
}

/* The joints in a packed pose: 12 with a turn of their own, then four limbs that may reach for a goal. */
#define LAST_PACKED_JOINT 11
#define GOAL_SCALE 16.0f
#define FOOT_NODE_1 16
#define FOOT_NODE_2 19
#define ELBOW_NODE_1 8
#define ELBOW_NODE_2 12
#define FIRST_LIMB 12
#define LAST_LIMB 15
#define LAST_ARM 13
#define SHIN_NODE_1 15
#define SHIN_NODE_2 18
#define WITH_LOOK 8

/* Unpacks a pose whose hands and feet are placed by goals. */
short *pose_unpack_limb_goals(short *from, Matrix *body, Vec4 *place, int flags, int id)
{
    Vec4 *p;
    Matrix flat, base, turn;
    float look[4];
    Matrix part;
    Vec4 local;
    Rig *rig;
    signed char *links;
    Matrix *to;
    Vec4 *goal;
    signed char *list;
    Matrix *node;
    Matrix *root;
    int i, number, turned;
    float yaw;

    if (0)
        body++; /* SHC regalloc barrier */
    to = body;
    rig = &g_pose_rig;
    if (0) {
        place++;
        place++;
    } /* SHC regalloc barrier */
    goal = rig->goals;
    for (i = 0; i <= LAST_PACKED_JOINT; i++) {
        float large, scale, x, y, z;
        int turn_x, turn_y;
        float sin_heading, cos_heading;

        node = to + 1;
        if (0) {
            large = (float)i;
            goto size;
        } /* SHC regalloc barrier */
        large = rig->large;
        switch (i) {
        case 0:
            fsca(rig->heading + *from++, &sin_heading, &cos_heading);
        size:
            scale = large / SC_MILLI;
            if (0)
                scale++; /* SHC regalloc barrier */
            if (0)
                scale++; /* SHC regalloc barrier */
            to[1].y = *from++ * scale;
            x = *from++ * scale;
            node->x = x * sin_heading;
            node->z = x * cos_heading;
            continue;
        case 1:
            rig->turn = *from++ / SC_ANGLE_UNITS;
            continue;
        case 8:
        case 9:
            scale = rig->small;
            goto put;
        case 10:
        case 11:
            scale = large;
        put:
            x = *from++ / GOAL_SCALE / SC_MILLI;
            if (0)
                x++; /* SHC regalloc barrier */
            y = *from++ / GOAL_SCALE / SC_MILLI;
            z = *from++ / GOAL_SCALE / SC_MILLI;
            node = to + k_pose_packed_joint_order[i];
            node->x = scale * x;
            node->y = scale * y;
            node->z = scale * z;
            break;
        case 4:
        default:
            number = k_pose_packed_joint_order[i];
            node = to + number;
            node->x = (p = &place[number - 2])->x;
            node->y = p->y;
            node->z = p->z;
            break;
        }
        turn_x = *from++;
        turn_y = *from++;
        math_mtx_rot_zyx_bams(node, turn_x, turn_y, *from++);
        if (0)
            math_mtx_rot_y(node, yaw); /* SHC regalloc barrier */
    }
    list = k_limb_root_joints;
    while ((number = *list++) >= 0) {
        math_mtx_set_scale(node = to + number, 1.0f);
        node->x = (p = &place[number - 2])->x;
        node->y = p->y;
        node->z = p->z;
    }
    rig->looking = pose_turn_neck(id, to, look, flags & WITH_LOOK);
    if (rig->looking == 0)
        look[0] = yaw = look[1] = 0.0f;
    else
        yaw = look[0];
    math_mtx_rot_y(to + 1, yaw);
    if (0)
        node++; /* SHC regalloc barrier */
    math_mtx_rot_y(&turn, yaw + g_fighters[id].waist_turn);
    turn.x = to[1].x;
    turn.y = to[1].y;
    turn.z = to[1].z;
    links = g_limb_goal_link_parents;
    list = links;
    if ((turned = rig->looking) > 0)
        links[4] = -1;
    node = to;
    while ((number = *list++) != -2) {
        if (number >= 0)
            math_mtx_mul(node, to + number, node);
        node++;
        if (0) {
            node++;
            node++;
            node++;
        } /* SHC regalloc barrier */
    }
    if (turned)
        g_limb_goal_link_parents[4] = 3;
    math_mtx_rot_y(&part, -look[0]);
    part.x = part.y = part.z = 0.0f;
    ld_ext(&part);
    node = to + FOOT_NODE_1;
    local.x = node->x;
    local.y = node->y;
    local.z = node->z;
    local.w = 0.0f;
    ftrv(&local, &local);
    node->x = local.x;
    node->y = local.y;
    node->z = local.z;
    node = to + FOOT_NODE_2;
    local.x = node->x;
    local.y = node->y;
    local.z = node->z;
    local.w = 0.0f;
    ftrv(&local, &local);
    node->x = local.x;
    node->y = local.y;
    node->z = local.z;
    math_mtx_rot_zyx(&part, -look[1], look[0], 0.0f);
    part.x = part.y = part.z = 0.0f;
    ld_ext(&part);
    node = to + ELBOW_NODE_1;
    local.x = node->x;
    local.y = node->y;
    local.z = node->z;
    local.w = 0.0f;
    ftrv(&local, &local);
    node->x = local.x;
    node->y = local.y;
    node->z = local.z;
    node = to + ELBOW_NODE_2;
    if (0)
        node++; /* SHC regalloc barrier */
    if (0)
        node++; /* SHC regalloc barrier */
    local.x = node->x;
    local.y = node->y;
    local.z = node->z;
    local.w = 0.0f;
    ftrv(&local, &local);
    node->x = local.x;
    node->y = local.y;
    node->z = local.z;
    if (0)
        place++; /* SHC regalloc barrier */
    root = rig->root;
    if (root) {
        root->x = to[1].x;
        root->y = to[1].y;
        root->z = to[1].z;
        root->w0 = root->w1 = root->w2 = 0.0f;
        root->w = 1.0f;
        math_mtx_mul(&base, to, root);
        math_mtx_transpose_rot(&base);
        flat = base;
    } else {
        math_mtx_mul(&base, to, &turn);
        math_mtx_transpose_rot(&base);
        flat = base;
    }
    for (i = FIRST_LIMB; i <= LAST_LIMB; i++, goal++) {
        int side;
        Matrix *k;

        side = i > LAST_ARM;
        node = to + (number = k_pose_packed_joint_order[i]);
        if (goal->w != 0.0f) {
            k = side == 0 ? &flat : &base;
            rig->goal.x = goal->x - k->x;
            rig->goal.y = goal->y - k->y;
            rig->goal.z = goal->z - k->z;
            rig->goal.w = 0.0f;
            ld_ext(k);
            ftrv(&rig->goal, &rig->goal);
            rig->goal.w = goal->w;
        } else {
            rig->goal.w = 0.0f;
        }
        pose_solve_limb(node + 1, node, node - 1, *from++, (place + (number - 2))->w,
                        (place + (number - 2))[1].w, side);
        node[1].x = (place + (number - 2))[1].x;
        node[1].y = (place + (number - 2))[1].y;
        node[1].z = (place + (number - 2))[1].z;
    }
    ld_ext(to + SHIN_NODE_1);
    ftrv((Vec4 *)&to[16].x, (Vec4 *)&to[16].x);
    ld_ext(to + SHIN_NODE_2);
    ftrv((Vec4 *)&to[19].x, (Vec4 *)&to[19].x);
    rig->hands = g_pose_joint_parents_limb_goals;
    return from;
}
