/* @unit 8c043400-8c0447e0 -round=zero -speed */
/* Unpacks poses, aims limbs at a goal and bends two-bone limbs. */
#include "game/sc_gameplay_defs.h"
#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define ftrv(s, d) _builtin_ftrv(s, d)
#define ld_ext(m) _builtin_ld_ext(m)
#define sqrtf(x) _builtin_sqrtf(x)
typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct { float x, y, z, w; } Vec4;
/* What the pose code shares */
typedef struct {
    float small, large, unk_08;
    float turn;                         /* 0x0C */
    int heading;                        /* 0x10 */
    int looking;                        /* 0x14 */
    signed char *hands;                 /* 0x18 */
    Matrix *root;                       /* 0x1C */
    Vec4 *goals;                        /* 0x20 */
    Vec4 goal;                          /* 0x24 */
} Rig;
typedef struct {
    char pad_0000[0x7904];
    float waist_turn;                      /* 0x7904 */
    char pad_7908[0xDD4];
} Fighter;
extern Rig g_pose_rig;
extern Fighter g_fighters[2];
extern signed char g_pose_link_parents[], k_limb_middle_joints[], g_pose_joint_parents_limb_goals[], g_pose_joint_parents[];
extern void math_mtx_rot_zyx_bams(Matrix *, int, int, int);
extern void math_mtx_mul(Matrix *, Matrix *, Matrix *);
extern void math_mtx_rot_y(Matrix *, float);
extern int pose_turn_neck(int, Matrix *, float *, int);
extern void math_mtx_transpose_rot(Matrix *);
extern float math_vec3_normalize(Vec4 *);
extern void math_vec3_cross(Vec4 *, Vec4 *, Vec4 *);
void pose_aim_limb(Matrix *to, Matrix *from, Vec4 *goal, Vec4 *at, float t, float dx, float dy, float dz);
void pose_solve_two_bone_ik(Matrix *to, Matrix *model, Matrix *from, Matrix *m, float a, float b, float x, float y, float z, int mode);

/* x*x + y*y + z*z in one fipr. SHC only emits fipr fv4,fv0, never fv4,fv4. */
#pragma inline_asm(length_sq)
static float length_sq(float x, float y, float z)
{
    FLDI0 FR7
    FIPR FV4,FV4
    FMOV FR7,FR0
}

#define BODY_NODES   20
#define WITH_LOOK    8
#define HEAD_PARENT  3
#define SHOULDER_1   7
#define SHOULDER_2   11
#define KNEE_1       15
#define KNEE_2       18
#define FOOT_NODE_1  16
#define FOOT_NODE_2  19
#define ELBOW_NODE_1 8
#define ELBOW_NODE_2 12
#define SHIN_NODE_1  15
#define SHIN_NODE_2  18
#define CHEST_NODE   4
#define LIMBS        4
#define LAST_LIMB    3

/* Unpacks a pose, then lets the hands and feet reach for their goals. */
short *pose_unpack_rotations(short *from, Matrix *body, Vec4 *place, int flags, int id)
{
    short kept[6];
    float look[4];
    Vec4 spare;
    Matrix flat, base, turn, part;
    Vec4 local, up, side;
    float sin_heading, cos_heading;
    Matrix *to = body;
    short *keep;
    Matrix *node, *root;
    Vec4 *p, *goal;
    signed char *list, *links;
    int i, number, active;
    float yaw;
    Matrix *pose;

    keep = kept;
    /* Unpack the angles into a matrix for each bone. */
    for (i = 0; i < BODY_NODES; i++, body++) {
        int turn_x, turn_y, turn_z;
        float x, y, scale;
        switch (i) {
        case 0:
            scale = g_pose_rig.large;
            fsca(g_pose_rig.heading + *from++, &sin_heading, &cos_heading);
            y = *from++ * scale;
            x = *from++ * scale;
            body[1].x = (sin_heading * x) / SC_MILLI;
            body[1].z = (cos_heading * x) / SC_MILLI;
            body[1].y = y / SC_MILLI;
            continue;
        case 1:
            g_pose_rig.turn = *from++ / SC_ANGLE_UNITS;
            continue;
        case SHOULDER_1:
        case SHOULDER_2:
        case KNEE_1:
        case KNEE_2:
            turn_x = 0;
            turn_y = 0;
            turn_z = *from++;
            break;
        case ELBOW_NODE_1:
        case ELBOW_NODE_2:
            *keep++ = turn_x = *from++;
            *keep++ = turn_y = *from++;
            *keep++ = turn_z = *from++;
            break;
        case CHEST_NODE:
        default:
            turn_x = *from++;
            turn_y = *from++;
            turn_z = *from++;
            break;
        }
        math_mtx_rot_zyx_bams(body, turn_x, turn_y, turn_z);
        p = &place[i - 2];
        body->x = p->x;
        body->y = p->y;
        body->z = p->z;
    }
    /* Turn the neck; with no limb aimed and no turn the rest is not needed. */
    g_pose_rig.looking = pose_turn_neck(id, to, look, flags & WITH_LOOK);
    if (g_pose_rig.looking == 0)
        look[0] = yaw = 0.0f;
    else
        yaw = look[0];
    math_mtx_rot_y(to + 1, yaw);
    goal = g_pose_rig.goals;
    active = 0;
    if (yaw == 0.0f) {
        i = 0;
        do {
            if (goal->w > 0.0f) goto on;
            if (0) active |= 1; /* SHC regalloc barrier */
            i++;
            goal++;
            if (0) active = i; /* SHC regalloc barrier */
        } while (i < LIMBS);
    } else {
    on:
        active = 1;
    }
    /* Bring the arms and legs into place to aim them at their goals. */
    if (active) {
        list = g_pose_link_parents;
        links = list;
        list[2] = g_pose_rig.looking > 0 ? -1 : HEAD_PARENT;
        while (0) ; /* SHC regalloc barrier */
        node = to + 2;
        while ((number = *links++) != -2) {
            if (number >= 0) math_mtx_mul(node, to + number, node);
            node++;
        }
        math_mtx_rot_y(&turn, yaw + g_fighters[id].waist_turn);
        turn.x = to[1].x;
        turn.y = to[1].y;
        turn.z = to[1].z;
        math_mtx_rot_y(&part, -yaw);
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
        node = g_pose_rig.root;
        if (node) {
            node->x = to[1].x;
            node->y = to[1].y;
            node->z = to[1].z;
            node->w0 = node->w1 = node->w2 = 0.0f;
            node->w = 1.0f;
            math_mtx_mul(&base, to, node);
            math_mtx_transpose_rot(&base);
            flat = base;
        } else {
            math_mtx_mul(&base, to, &turn);
            math_mtx_transpose_rot(&base);
            flat = base;
        }
        goal = g_pose_rig.goals;
        list = k_limb_middle_joints;
        for (i = LAST_LIMB; i >= 0; i--, goal++) {
            int left = i <= 1;
            float w = goal->w;
            Matrix *mid = to + *list;
            Matrix *next = mid + 1;
            Matrix *prev = mid - 1;
            float delta_x, delta_y, delta_z, x, y, z;

            x = mid->zx;
            y = mid->zy;
            z = mid->zz;
            if (left) {
                x = -x;
                y = -y;
                z = -z;
            }
            side.x = x;
            side.y = y;
            side.z = z;
            local.x = next->x - prev->x;
            local.y = next->y - prev->y;
            local.z = next->z - prev->z;
            math_vec3_normalize(&local);
            math_vec3_cross(&up, &side, &local);
            part.yx = up.x;
            part.yy = up.y;
            part.yz = up.z;
            if (w > 0.0f) {
                Matrix *k = left == 0 ? &flat : &base;
                g_pose_rig.goal.x = goal->x - k->x;
                g_pose_rig.goal.y = goal->y - k->y;
                g_pose_rig.goal.z = goal->z - k->z;
                g_pose_rig.goal.w = 0.0f;
                ld_ext(k);
                ftrv(&g_pose_rig.goal, &g_pose_rig.goal);
                g_pose_rig.goal.w = w;
                delta_x = next->x - prev->x;
                delta_y = next->y - prev->y;
                delta_z = next->z - prev->z;
                pose_aim_limb(&part, prev, &g_pose_rig.goal, &local, w, delta_x, delta_y, delta_z);
                x = local.x;
                y = local.y;
                z = local.z;
            } else {
                g_pose_rig.goal.x = next->x;
                g_pose_rig.goal.y = next->y;
                g_pose_rig.goal.z = next->z;
                g_pose_rig.goal.w = 0.0f;
                delta_x = next->x - prev->x;
                delta_y = next->y - prev->y;
                delta_z = next->z - prev->z;
                pose_aim_limb(&part, prev, &g_pose_rig.goal, &local, 0.0f, delta_x, delta_y, delta_z);
                x = next->x;
                y = next->y;
                z = next->z;
            }
            if (0) y = z; /* SHC regalloc barrier */
            part.w0 = part.w1 = part.w2 = 0.0f;
            part.x = part.y = part.z = 0.0f;
            part.w = 1.0f;
            pose_solve_two_bone_ik(next, mid, prev, &part, place[*list - 2].w, place[*list - 1].w, x, y, z, left);
            list++;
        }
        pose = to;
        keep = kept;
        {
            int turn_x, turn_y, turn_z;
            node = pose + ELBOW_NODE_1;
            turn_x = *keep++;
            turn_y = *keep++;
            turn_z = *keep++;
            math_mtx_rot_zyx_bams(node, turn_x, turn_y, turn_z);
            p = &place[6];
            node->x = p->x;
            node->y = p->y;
            node->z = p->z;
            turn_x = *keep++;
            turn_y = *keep++;
            turn_z = *keep++;
            node = pose + ELBOW_NODE_2;
            math_mtx_rot_zyx_bams(node, turn_x, turn_y, turn_z);
            p = &place[10];
            node->x = p->x;
            node->y = p->y;
            node->z = p->z;
        }
        p = &place[14];
        part.x = p->x;
        part.y = p->y;
        part.z = p->z;
        part.w = 1.0f;
        ld_ext(pose + SHIN_NODE_1);
        ftrv((Vec4 *)&part.x, (Vec4 *)&pose[16].x);
        p = &place[17];
        part.x = p->x;
        part.y = p->y;
        part.z = p->z;
        part.w = 1.0f;
        ld_ext(pose + SHIN_NODE_2);
        ftrv((Vec4 *)&part.x, (Vec4 *)&pose[19].x);
        g_pose_rig.hands = g_pose_joint_parents_limb_goals;
    } else
        g_pose_rig.hands = g_pose_joint_parents;
    return from;
}

/* Turns a matrix so that its x axis points at a goal, blended by t from the direction (now_x, now_y, now_z). */
void pose_aim_limb(Matrix *to, Matrix *from, Vec4 *goal, Vec4 *at, float share, float now_x, float now_y, float now_z)
{
    Vec4 v, w;
    float gx, gy, gz, x, y, z;

    x = (gx = goal->x) - from->x;
    y = (gy = goal->y) - from->y;
    z = (gz = goal->z) - from->z;
    if (share < 1.0f) {
        gx = now_x + share * (x - now_x);
        gy = now_y + share * (y - now_y);
        gz = now_z + share * (z - now_z);
        v.x = gx;
        v.y = gy;
        v.z = gz;
        gx += from->x;
        gy += from->y;
        gz += from->z;
    } else {
        v.x = x;
        v.y = y;
        v.z = z;
    }
    at->x = gx;
    at->y = gy;
    at->z = gz;
    math_vec3_normalize(&v);
    to->xx = v.x;
    to->xy = v.y;
    to->xz = v.z;
    w.x = to->yx;
    w.y = to->yy;
    w.z = to->yz;
    math_vec3_cross(&w, &v, &w);
    math_vec3_normalize(&w);
    to->zx = w.x;
    to->zy = w.y;
    to->zz = w.z;
    math_vec3_cross(&w, &w, &v);
    to->yx = w.x;
    to->yy = w.y;
    to->yz = w.z;
}

/* Bends a two-bone limb of lengths upper_len and lower_len so that its end reaches (x, y, z). */
void pose_solve_two_bone_ik(Matrix *goal, Matrix *model, Matrix *from, Matrix *frame, float upper_len, float lower_len, float x, float y, float z, int mode)
{
    Vec4 axis, normal;
    float dist_sq, dist, normal_x, normal_y, normal_z, upper_sq, lower_sq;

    dist = sqrtf(dist_sq = length_sq(x - from->x, y - from->y, z - from->z));
    if (dist > upper_len + lower_len) {
        dist_sq = dist = upper_len + lower_len;
        dist_sq *= dist;
    } else if (dist < upper_len - lower_len) {
        dist_sq = dist = upper_len - lower_len;
        dist_sq *= dist;
    }
    upper_sq = upper_len * upper_len;
    dist_sq += upper_sq;
    lower_sq = lower_len * lower_len;
    dist = (dist_sq - lower_sq) / (dist * 2.0f);
    dist_sq = sqrtf(upper_sq - dist * dist);
    axis.x = dist;
    axis.y = dist_sq;
    axis.z = 0.0f;
    axis.w = 0.0f;
    ld_ext(frame);
    ftrv(&axis, &axis);
    model->x = axis.x + from->x;
    model->y = axis.y + from->y;
    model->z = axis.z + from->z;
    normal_x = frame->zx;
    normal_y = frame->zy;
    normal_z = frame->zz;
    if (mode) {
        normal_x = -normal_x;
        normal_y = -normal_y;
        normal_z = -normal_z;
    }
    from->zx = normal.x = normal_x;
    from->zy = normal.y = normal_y;
    from->zz = normal.z = normal_z;
    math_vec3_normalize(&axis);
    from->xx = axis.x;
    from->xy = axis.y;
    from->xz = axis.z;
    math_vec3_cross(&axis, &normal, &axis);
    from->yx = axis.x;
    from->yy = axis.y;
    from->yz = axis.z;
    from->w0 = from->w1 = from->w2 = 0.0f;
    from->w = 1.0f;
    model->zx = normal.x;
    model->zy = normal.y;
    model->zz = normal.z;
    axis.x = x - model->x;
    axis.y = y - model->y;
    axis.z = z - model->z;
    math_vec3_normalize(&axis);
    model->xx = axis.x;
    model->xy = axis.y;
    model->xz = axis.z;
    math_vec3_cross(&axis, &normal, &axis);
    model->yx = axis.x;
    model->yy = axis.y;
    model->yz = axis.z;
    model->w0 = model->w1 = model->w2 = 0.0f;
    model->w = 1.0f;
}
