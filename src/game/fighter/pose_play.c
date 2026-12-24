/* @unit 8c0454c0-8c046e20 -round=zero -speed */
/* Poses a fighter from a motion at a given time, alone or blended with a second motion. */
#include "game/sc_gameplay_defs.h"

typedef struct {
    float x, y, z, w;
} Point;
typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct {
    short pitch, yaw, roll, x, y, z;
} Grip;
typedef struct {
    signed char x, y, z, w;
} Offset;
typedef struct {
    float small, large, weapon_scale;
} Scales;
typedef struct {
    float x, y, z, w;
} Vec4;
/* What the pose code shares */
typedef struct {
    float small, large, weapon_scale;
    float turn; /* 0x0C */
    int heading; /* 0x10 */
    int looking; /* 0x14 */
    signed char *hands; /* 0x18 */
    Matrix *root; /* 0x1C */
    Vec4 *goals; /* 0x20 */
    Vec4 goal; /* 0x24 */
    Vec4 place[2][18]; /* 0x34 */
} Rig;
typedef struct {
    char pad_0000[0x2F0];
    float world_angle, motion_turn; /* 0x2F0 */
    float motion_hip_x, motion_hip_y, motion_hip_z;
    char pad_0304[4];
    Vec4 limb_goals[4]; /* 0x308 */
    float far, farther; /* 0x348 */
    Matrix *tumble_matrix; /* 0x350 */
    char pad_0354[0x5C0C - 0x354];
    int side; /* 0x5C0C */
    char pad_5C10[0x20];
    int character; /* 0x5C30 */
    char pad_5C34[0xF4];
    int style; /* 0x5D28 */
    char pad_5D2C[0x10];
    int body_parts_kind; /* 0x5D3C */
    int body_parts_character;
    char pad_5D44[0x68];
    Matrix *pose_matrices; /* 0x5DAC */
    Matrix *root_matrix; /* 0x5DB0 */
    Matrix *last_pose_matrices; /* 0x5DB4 */
    char pad_5DB8[0x78BC - 0x5DB8];
    float pos_x, pos_y, pos_z;
    char pad_78C8[0x14];
    float height_offset;
    char pad_78E0[0x14];
    float pitch, angle, roll;
    char pad_7900[4];
    float waist_turn;
    char pad_7908[0x79EC - 0x7908];
    float turn_offset;
} Fighter;
typedef struct {
    unsigned short frames, size, extra, hand;
    unsigned short unk_08, unk_0A;
    signed char kinds[2];
    short data[1];
} Part;
typedef struct {
    int unk_00, unk_04, unk_08;
    Part *parts[1];
} Motion;
typedef struct {
    Matrix body[96];
    Matrix parts[32];
} Joints;
typedef struct {
    signed char slot[4];
    signed char face;
} Hands;
typedef struct {
    int bit;
    unsigned char *at;
} Bits;
#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define ftrv(s, d) _builtin_ftrv(s, d)
#define ld_ext(m) _builtin_ld_ext(m)

extern Offset k_weapon_grip_shift_offsets[];
extern Grip k_weapon_grip_table[][2];
extern signed char *g_character_weapon_joint_lists[];
extern Rig g_pose_rig;
extern Scales g_character_size_table[];
extern float g_borrowed_style_size_table[][2];
extern Matrix g_pose_frame_bones[], g_pose_next_frame_bones[];
extern int g_pose_waist_attach;
extern signed char g_pose_joint_parents[];
extern unsigned char k_low_bit_masks[];
extern short *g_render_scratch;
typedef int F_42e66(Motion *motion, int id);
extern volatile F_42e66 motion_get_flags;
typedef float F_42ec0(Motion *motion, int id);
extern volatile F_42ec0 motion_get_base_turn;
extern void math_mtx_rot_zyx(Matrix *m, float x, float y, float z);
extern void math_mtx_rot_y(Matrix *m, float turn);
extern void math_mtx_mul_rot(Matrix *to, Matrix *a, Matrix *b);
typedef void F_43004(Matrix *to, Matrix *a, Matrix *b, float t);
extern volatile F_43004 math_mtx_blend;
typedef void F_43050(Matrix *m, float scale);
extern volatile F_43050 math_mtx_scale_axes;
typedef void F_43098(Matrix *m, signed char *hands);
extern volatile F_43098 pose_apply_hierarchy;
typedef short *F_43200(Motion *motion, int id, float time, short *to, int count);
extern volatile F_43200 motion_eval_curves;
typedef short *F_43400(short *from, Matrix *body, Vec4 *place, int flags, int side);
extern volatile F_43400 pose_unpack_rotations;
typedef short *F_44920(short *from, Matrix *body, Vec4 *place, int flags, int side);
extern volatile F_44920 pose_unpack_limb_goals;
extern float modff(float x, float *whole);
extern void math_vec3_normalize(Point *p);
extern void math_mtx_set_scale(Matrix *m, float scale);
extern void math_mtx_rot_zyx_bams(Matrix *m, int x, int y, int z);

typedef struct {
    Matrix head[3];
    Matrix rest[128];
} Buffers;

/* Bits of the flags that come with a motion. */
#define MOTION_HAS_LIMB_GOALS 4
#define MOTION_CURVES 16
#define MOTION_HALF_RATE 32
#define MOTION_QUARTER_RATE 64
#define MOTION_EXTRA_FRAME 0x80
#define MOTION_PACKED 0x400
#define MOTION_SHIFTED_GRIP 0x800
#define HAND_COUNT_MASK 15
#define QUARTER_RATE 4.0f
#define QUARTER_ROUNDING 3
#define QUARTER_ROUNDING_F 3.0f

/* Bones: 32 in a pose, 20 of the body. The weapon parts of a fighter start at node 96. */
#define POSE_BONES 32
#define LAST_BODY_BONE 19
#define FIRST_HAND_BONE 20
#define FIRST_PART_NODE 96
#define FIRST_LARGE_JOINT 13
#define SHIFTED_JOINT_1 8
#define SHIFTED_JOINT_2 12
#define SCALE_LIMIT 19.0f

/* What a hand's joint number means when it is negative. */
#define HAND_HELD_OR_NONE (-3)
#define HAND_HELD_TWICE (-4)
#define HAND_TWO_PARTS (-5)
#define AXES 3
#define IVY_WHIP_PARTS 7
#define WHIP_PART_LENGTH 0.085f
#define WAIST_BONE 4
#define WAIST_PARENT 3
#define FACE_PARENT 3
#define LEAST_BLEND 1e-6f
#define HIP_CURVES 3
#define HALF_TURN_16 0x8000
#define FULL_TURN_16 0x10000

/* Unpacks a pose, and places what each hand holds. */
void pose_unpack_weapon(short *from, Matrix *to, signed char *hand, int count, signed char *kind,
                        Fighter *f, int flags)
{
    Matrix joint[10];
    int character, shift, parts;
    Grip *grip;
    signed char *held, *start;
    Matrix *next_joint, *part;
    Scales *scales;
    Matrix *out;
    Offset *offset;
    float scale, x, y, z;
    float grip_x, grip_y, grip_z;
    int i, left, name;
    signed char *last;

    character = f->style;
    shift = flags & MOTION_SHIFTED_GRIP;
    grip = k_weapon_grip_table[character];
    held = g_character_weapon_joint_lists[character];
    if (0)
        ; /* SHC regalloc barrier */
    start = kind;
    parts = f->body_parts_kind;
    part = joint;

    while (count-- > 0) {
        int turn_x, turn_y, turn_z;
        int raw_x, raw_y, raw_z;

        raw_x = *from++;
        raw_y = *from++;
        raw_z = *from++;
        if (0) {
            *from = raw_x;
            *from = raw_x;
        } /* SHC regalloc barrier */
        if (0)
            *from = raw_y; /* SHC regalloc barrier */
        turn_x = *from++;
        turn_y = *from++;
        turn_z = *from++;
        math_mtx_rot_zyx_bams(part, turn_x, turn_y, turn_z);
        part->x = raw_x / SC_MILLI;
        part->y = raw_y / SC_MILLI;
        part->z = raw_z / SC_MILLI;
        part++;
    }
    out = to + FIRST_HAND_BONE;
    i = 0;
    next_joint = joint;
    kind += FIRST_HAND_BONE;
    offset = (Offset *)0 + character;
    (int)offset += (int)k_weapon_grip_shift_offsets;
    offset--;
    scales = (Scales *)&g_pose_rig;
    for (; i < 2; i++, kind++, out++, hand++, held++, grip++) {
        if (0)
            out->x = 1.0f; /* SHC regalloc barrier */
        if (0) {
            *(int *)out = (int)grip;
            *(int *)out = (int)grip;
            *(int *)out = (int)grip;
            *(float *)out = scales->small;
            *(float *)out = scales->small;
            *(float *)out = scales->small;
            *(float *)out = scales->small;
            *(int *)out = (int)kind;
        } /* SHC regalloc barrier */
        switch (*hand) {
        case -1: {
            Point *row, *p;
            Matrix *src;

            *kind = -1;
            row = (Point *)out;
            src = &f->last_pose_matrices[FIRST_PART_NODE + i];
            p = (Point *)src;
            for (left = AXES; left > 0; left--) {
                *row = *p++;
                math_vec3_normalize(row);
                row++;
            }
            out->x = src->x;
            out->y = src->y;
            out->z = src->z;
            out->w0 = out->w1 = out->w2 = 0.0f;
            out->w = 1.0f;
            break;
        }
        case HAND_HELD_OR_NONE:
            if (*held < 0)
                break;
        case -2:
            name = *held;
            *kind = name;
            if (name < FIRST_LARGE_JOINT)
                scale = scales->small;
            else
                scale = scales->large;
            math_mtx_rot_zyx_bams(out, grip->pitch, grip->yaw, grip->roll);
            grip_x = scale * grip->x;
            grip_y = scale * grip->y;
            grip_z = scale * grip->z;
            if (shift && (name == SHIFTED_JOINT_1 || name == SHIFTED_JOINT_2)) {
                grip_x += offset->x;
                grip_y += offset->y;
                grip_z += offset->z;
            }
            if (0) {
                out->x = grip_y;
                out->x = grip_y;
                out->x = grip_z;
            } /* SHC regalloc barrier */
            out->x = grip_x / SC_MILLI;
            out->y = grip_y / SC_MILLI;
            out->z = grip_z / SC_MILLI;
            break;
        default:
            name = *hand;
            *kind = name;
            if (name < FIRST_LARGE_JOINT)
                scale = scales->small;
            else if (scale <= SCALE_LIMIT)
                scale = scales->large;
            else
                scale = 1.0f;
            x = next_joint->x;
            y = next_joint->y;
            z = next_joint->z;
            if (shift && (name == SHIFTED_JOINT_1 || name == SHIFTED_JOINT_2)) {
                x += offset->x / SC_MILLI;
                y += offset->y / SC_MILLI;
                z += offset->z / SC_MILLI;
            }
            if (0) {
                out->x = z;
                out->x = z;
                out->x = x;
            } /* SHC regalloc barrier */
            next_joint->x = x * scale;
            next_joint->y = y * scale;
            next_joint->z = z * scale;
            *out = *next_joint++;
            break;
        case HAND_HELD_TWICE:
            name = *held;
            *kind++ = name;
            *kind = name;
            if (0) {
                *(int *)out = name;
                *(int *)out = name;
                *(int *)out = name;
                *(int *)out = name;
                *(int *)out = name;
                *(int *)out = name;
                *(int *)out = name;
                *(int *)out = name;
            } /* SHC regalloc barrier */
            if (name < FIRST_LARGE_JOINT)
                scale = scales->small;
            else
                scale = scales->large;
            math_mtx_rot_zyx_bams(out, grip->pitch, grip->yaw, grip->roll);
            grip_x = scale * grip->x;
            grip_y = scale * grip->y;
            grip_z = scale * grip->z;
            if (shift && (name == SHIFTED_JOINT_1 || name == SHIFTED_JOINT_2)) {
                grip_x += offset->x;
                grip_y += offset->y;
                grip_z += offset->z;
            }
            if (0) {
                out->x = grip_y;
                out->x = grip_y;
                out->x = grip_z;
            } /* SHC regalloc barrier */
            out->x = grip_x / SC_MILLI;
            out->y = grip_y / SC_MILLI;
            out->z = grip_z / SC_MILLI;
            out[1] = *out;
            out++;
            break;
        case HAND_TWO_PARTS:
            *kind++ = 1;
            *kind = 1;
            *out++ = *next_joint++;
            *out = *next_joint++;
            break;
        }
    }
    last = hand - 1;
    if (*last == 20) {
        left = parts - 2;
        while (left-- > 0) {
            *kind = kind - start - 1;
            kind++;
            *out++ = *next_joint++;
        }
    } else if (*last <= -2 && f->body_parts_character == SC_CHAR_IVY) {
        left = IVY_WHIP_PARTS;
        while (left-- > 0) {
            *kind = kind - start - 1;
            kind++;
            if (0)
                *kind = left; /* SHC regalloc barrier */
            math_mtx_set_scale(out, 1.0f);
            out->x = WHIP_PART_LENGTH;
            out->y = 0.0f;
            out->z = 0.0f;
            out++;
        }
    }
    *kind = -2;
}

#pragma inline(hand_count, frame_count, place_joints)
static int hand_count(Motion *motion, int id)
{
    return motion->parts[id]->hand & HAND_COUNT_MASK;
}
static int frame_count(Motion *motion, int id)
{
    return motion->parts[id]->frames;
}
static short *place_joints(short *from, Matrix *body, Vec4 *place, int flags, int side)
{
    if (0)
        body++; /* SHC regalloc barrier */
    if (flags & MOTION_HAS_LIMB_GOALS)
        from = pose_unpack_limb_goals(from, body, place, flags, side);
    else
        from = pose_unpack_rotations(from, body, place, flags, side);
    return from;
}
extern int motion_read_signed_bits(Bits *b, int width);
extern short *motion_unpack_frame(Motion *motion, int id, float time, short *to);

/* Poses a fighter at a moment of a motion. */
void pose_evaluate(Motion *motion, int id, float time, Fighter *f)
{
    Matrix spin;
    float whole;
    int flags, frames, hand, frame, i, after;
    Rig *rig;
    Matrix *body, *bone, *to, *joint;
    Vec4 *place;
    short *from, *next;
    float part, last, turn;
    signed char *kinds;

    if (0)
        id++; /* SHC regalloc barrier */
    rig = &g_pose_rig;
    joint = f->pose_matrices;
    if (0)
        f->side = f->character; /* SHC regalloc barrier */
    if (0) {
        f->side = frames;
    } /* SHC regalloc barrier */
    place = &rig->place[f->side][0];
    {
        float *size = &g_character_size_table[f->character].small;
        rig->small = *size++;
        rig->large = *size++;
        rig->weapon_scale = *size;
    }
    if (f->character == SC_CHAR_EDGE_MASTER || f->character == SC_CHAR_INFERNO)
        rig->weapon_scale = g_borrowed_style_size_table[f->style][f->character == SC_CHAR_INFERNO];
    rig->goals = f->limb_goals;
    rig->root = f->tumble_matrix;
    rig->heading = f->turn_offset * SC_ANGLE_UNITS;
    flags = motion_get_flags(motion, id);
    frames = frame_count(motion, id);
    hand = motion->parts[id]->hand & HAND_COUNT_MASK;
    if (0)
        id++; /* SHC regalloc barrier */
    hand = hand_count(motion, id);
    kinds = motion->parts[id]->kinds;
    if (flags & MOTION_EXTRA_FRAME)
        frames++;
    if (flags & MOTION_HALF_RATE) {
        frames = (frames + 1) >> 1;
        time /= 2.0f;
    } else if (flags & MOTION_QUARTER_RATE) {
        frames = (frames + QUARTER_ROUNDING) >> 2;
        time /= QUARTER_RATE;
    }
    if (0) {
        f->side = frame;
        f->side = frame;
        f->side = frame;
    } /* SHC regalloc barrier */
    last = frames - 1;
    if (0) {
        f->side = frame;
    } /* SHC regalloc barrier */
    if (time > last)
        time = last;
    else if (time < 0.0f)
        time = 0.0f;
    f->world_angle = f->angle + motion_get_base_turn(motion, id);
    body = g_pose_frame_bones;
    math_mtx_rot_zyx(body, f->pitch, f->world_angle, f->roll);
    if (0) {
        kinds++;
    } /* SHC regalloc barrier */
    body->x = f->pos_x;
    body->y = f->pos_y + f->height_offset;
    body->z = f->pos_z;
    if (flags & MOTION_CURVES) {
        from = motion_eval_curves(motion, id, time, 0, 0);
        from = place_joints(from, body, place, flags, f->side);
        pose_unpack_weapon(from, body, kinds, hand, rig->hands, f, flags);
    } else {
        frame = time;
        if (!(flags & MOTION_PACKED)) {
            from = motion->parts[id]->data;
            (char *)from += motion->parts[id]->size * frame;
        } else
            from = motion_unpack_frame(motion, id, time, 0);
        from = place_joints(from, body, place, flags, f->side);
        pose_unpack_weapon(from, body, kinds, hand, rig->hands, f, flags);
        if ((part = modff(time, &whole)) != 0.0f) {
            g_pose_next_frame_bones[0] = *body;
            after = frame + 1;
            if (after < frames) {
                if (!(flags & MOTION_PACKED)) {
                    if (0)
                        after++;
                    from = motion->parts[id]->data;
                    (char *)from += motion->parts[id]->size * after;
                } else
                    from =
                        motion_unpack_frame(motion, id, time + 1.0f, 0); /* SHC regalloc barrier */
                from = place_joints(from, g_pose_next_frame_bones, place, flags, f->side);
                pose_unpack_weapon(from, g_pose_next_frame_bones, kinds, hand, rig->hands, f,
                                   flags);
                to = g_pose_next_frame_bones;
                bone = body;
                for (i = 0; i < POSE_BONES; i++, bone++, to++)
                    math_mtx_blend(bone, bone, to, part);
            }
        }
    }
    {
        Hands *hands = (Hands *)rig->hands;
        if (rig->looking > 0)
            hands->face = -1;
        else if (hands == (Hands *)g_pose_joint_parents)
            hands->face = FACE_PARENT;
        else
            hands->face = 1;
    }
    turn = f->waist_turn;
    if (turn != 0.0f) {
        math_mtx_rot_y(&spin, turn);
        spin.x = spin.y = spin.z = 0.0f;
        math_mtx_mul_rot(body + 1, &spin, body + 1);
    }
    pose_apply_hierarchy(body, rig->hands);
    to = joint;
    bone = body;
    for (i = 0; i <= LAST_BODY_BONE; i++, to++, bone++) {
        if (i == WAIST_BONE && g_pose_waist_attach > 0) {
            spin.x = bone->x;
            spin.y = bone->y;
            spin.z = bone->z;
            spin.w = 1.0f;
            ld_ext(body + WAIST_PARENT);
            ftrv((Vec4 *)&spin.x, (Vec4 *)&spin.x);
            bone->x = spin.x;
            bone->y = spin.y;
            bone->z = spin.z;
        }
        *to = *bone;
    }
    to = joint + FIRST_PART_NODE;
    i = 0;
    while (i < f->body_parts_kind) {
        *to++ = *bone++;
        i++;
    }
}

/* Poses a fighter between two motions. */
void pose_evaluate_blend(Motion *pack_a, int motion_a, float time, Motion *pack_b, int motion_b,
                         float other, float blend, Fighter *f, float extra, Matrix *over)
{
    int i, left;
    Matrix *spare, *to, *from;
    Rig *rig;
    float turn;
    float x, y, z, scale;

    spare = ((Buffers *)g_render_scratch)->rest;
    if (rig = &g_pose_rig, !(blend < 0.0f)) {
        if (!(blend > LEAST_BLEND)) {
            pose_evaluate(pack_a, motion_a, time, f);
        } else if (blend >= 1.0f) {
            pose_evaluate(pack_b, motion_b, other, f);
        } else {
            pose_evaluate(pack_a, motion_a, time, f);
            turn = rig->turn;
            to = f->pose_matrices;
            f->pose_matrices = from = spare;
            pose_evaluate(pack_b, motion_b, other, f);
            rig->turn = turn + (rig->turn - turn) * blend;
            f->pose_matrices = to;
            for (motion_b = 0; motion_b <= LAST_BODY_BONE; motion_b++, to++, from++)
                math_mtx_blend(to, to, from, blend);
            if (0)
                f->body_parts_kind = 0x1800; /* SHC regalloc barrier */
            to = f->pose_matrices + FIRST_PART_NODE;
            from = ((Joints *)spare)->parts;
            for (left = f->body_parts_kind; left > 0; left--, to++, from++)
                math_mtx_blend(to, to, from, blend);
        }
        f->motion_turn = rig->turn;
        f->motion_hip_x = f->root_matrix->x;
        f->motion_hip_y = f->root_matrix->y;
        f->motion_hip_z = f->root_matrix->z;
        if (0)
            over++; /* SHC regalloc barrier */
    } else {
        blend = (float)(int)time;
        pose_evaluate(pack_a, motion_a, blend, f);
        f->motion_turn = rig->turn;
        f->motion_hip_x = f->root_matrix->x;
        f->motion_hip_y = f->root_matrix->y;

        f->motion_hip_z = f->root_matrix->z;
        to = f->pose_matrices;
        x = f->pos_x;
        other = f->pos_y + f->height_offset;
        z = f->pos_z;
        if (0)
            time = other; /* SHC regalloc barrier */
        f->pos_x = f->root_matrix->x;
        f->pos_y = 0.0f;
        f->pos_z = f->root_matrix->z;
        f->pose_matrices = spare;
        pose_evaluate(pack_b, motion_b, 0.0f, f);
        from = spare;
        f->pose_matrices = to;
        f->pos_x = x;
        if (0)
            time = other; /* SHC regalloc barrier */
        f->pos_y = other;
        if (0)
            time = other; /* SHC regalloc barrier */
        f->pos_z = z;
        blend = time - blend;
        for (motion_b = 0; motion_b <= LAST_BODY_BONE; motion_b++, to++, from++)
            math_mtx_blend(to, to, from, blend);
        to = f->pose_matrices + FIRST_PART_NODE;
        from = ((Joints *)spare)->parts;
        for (left = f->body_parts_kind; left > 0; left--, to++, from++)
            math_mtx_blend(to, to, from, blend);
    }
    if (extra > 0.0f && over) {
        to = f->pose_matrices;
        x = to[1].x;
        z = to[1].z;
        from = over;
        for (i = 0; i < POSE_BONES; i++, to++, from++)
            math_mtx_blend(to, to, from, extra);
        to = f->pose_matrices + FIRST_PART_NODE;
        from = ((Joints *)over)->parts;
        for (left = f->body_parts_kind; left > 0; left--, to++, from++)
            math_mtx_blend(to, to, from, extra);
        to = f->pose_matrices;
        x -= to[1].x;
        z -= to[1].z;
        for (i = 0; i < POSE_BONES; i++, to++) {
            to->x += x;
            to->z += z;
        }
        to = f->pose_matrices + FIRST_PART_NODE;
        for (left = f->body_parts_kind; left > 0; left--, to++) {
            to->x += x;
            to->z += z;
        }
    }
    if (0)
        to = f->pose_matrices + 96; /* SHC regalloc barrier */
    scale = rig->weapon_scale;
    if (scale != 1.0f) {
        to = f->pose_matrices + FIRST_PART_NODE;
        for (left = f->body_parts_kind; left > 0; left--)
            math_mtx_scale_axes(to++, scale);
    }
    {
        float old;
        float len;
        float delta_x, delta_z, *p;
        Matrix *body, *hip;

        p = &f->far;
        hip = f->root_matrix;
        body = f->pose_matrices;
        delta_x = hip->x - body->x;
        delta_z = hip->z - body->z;
        old = *p;
        p[0] = _builtin_sqrtf(delta_x * delta_x + delta_z * delta_z);
        p[1] = p[0] - old;
    }
}

/* Where a motion puts the hip at a moment. */
void motion_get_hip_offset(Motion *motion, int id, float time, Vec4 *out, Fighter *f)
{
    short at[3], next[3];
    int spare[1];
    float sine, cosine;
    int flags, frame, turn_change, packed, count;
    register float step;
    short *from, *p, *unused_q;
    float frames, last, frac, scale, len;
    Part *part;

    flags = motion_get_flags(motion, id);
    if (0) {
        motion_get_flags(motion, id);
        f->side = flags;
    } /* SHC regalloc barrier */
    if (flags & MOTION_CURVES) {
        motion_eval_curves(motion, id, time, &at[0], HIP_CURVES);
        at[0] += (int)(f->turn_offset * SC_ANGLE_UNITS);
    } else {
        part = motion->parts[id];
        frames = frame_count(motion, id);
        if (flags & MOTION_EXTRA_FRAME)
            frames++;
        if (flags & MOTION_HALF_RATE) {
            frames = (int)((frames + 1.0f) / 2.0f);
            time /= 2.0f;
        } else if (flags & MOTION_QUARTER_RATE) {
            time /= QUARTER_RATE;
            frames = (int)((frames + QUARTER_ROUNDING_F) / QUARTER_RATE);
            if (0) {
                part++;
                part++;
            } /* SHC regalloc barrier */
        }
        last = frames - 1.0f;
        if (time > last)
            time = last;
        else if (time < 0.0f)
            time = 0.0f;
        if (0)
            motion_unpack_frame(motion, id, time, from); /* SHC regalloc barrier */
        frame = time;
        frac = time;
        frac -= (float)frame;
        if (0)
            frame = 0;
        flags &= MOTION_PACKED;
        packed = flags;
        if (packed) {
            from = g_render_scratch;
            motion_unpack_frame(motion, id, (float)frame, from);
        } else {
            {
                from = part->data;
                (char *)from += part->size * frame;
            }
            if (0) {
                packed++;
            } /* SHC regalloc barrier */
        }
        at[0] = *from++ + (int)(f->turn_offset * SC_ANGLE_UNITS);
        at[1] = *from++;
        at[2] = *from;
        if (0)
            out->x = time; /* SHC regalloc barrier */
        if (frac != 0.0f) {
            frame++;
            if (frame >= (int)frames)
                frame = (int)frames;
            if (packed) {
                from = g_render_scratch;
                motion_unpack_frame(motion, id, frame, from);
            } else {
                {
                    from = part->data;
                    (char *)from += part->size * frame;
                }
            }
            next[0] = *from++ + (int)(f->turn_offset * SC_ANGLE_UNITS);
            next[1] = *from++;
            next[2] = *from;
            {
                unsigned short next_turn = next[0], this_turn = at[0];
                turn_change = next_turn - this_turn;
            }
            if (turn_change >= HALF_TURN_16)
                turn_change += -FULL_TURN_16;
            else if (turn_change < -HALF_TURN_16)
                turn_change += FULL_TURN_16;
            if (0) {
                *p = turn_change;
            } /* SHC regalloc barrier */
            at[0] += turn_change * frac;
            p = at + 1;
            *p += (next[1] - *p) * frac;
            p = at + 2;
            *p += (next[2] - *p) * frac;
        }
    }
    scale = g_character_size_table[f->character].large / SC_MILLI;
    out->y = at[1] * scale;
    fsca(at[0], &sine, &cosine);
    len = at[2] * scale;
    out->x = sine * len;
    out->z = cosine * len;
}

/* Poses a fighter into other matrices, and leaves the fighter as it was. */
Matrix *pose_evaluate_to_buffer(Motion *pack_a, int motion_a, float time, Motion *pack_b,
                                int motion_b, float other, float blend, Fighter *f, Matrix *out)
{
    int left;
    float scale, farther, far, turn;
    Matrix *part, *saved;

    saved = f->pose_matrices;
    f->pose_matrices = out;
    turn = f->motion_turn;
    far = f->far;
    farther = f->farther;
    pose_evaluate_blend(pack_a, motion_a, time, pack_b, motion_b, other, blend, f, 0.0f, 0);
    if (0)
        f->farther = farther; /* SHC regalloc barrier */
    scale = g_character_size_table[f->character].weapon_scale;
    if (scale != 1.0f) {
        part = ((Joints *)out)->parts;
        scale = 1.0f / scale;
        for (left = f->body_parts_kind; left > 0; left--, part++)
            math_mtx_scale_axes(part, scale);
    }
    f->pose_matrices = saved;
    f->motion_turn = turn;
    f->far = far;
    f->farther = farther;
    return out;
}

/* Packed motions: a whole frame, then seven frames of differences. Each difference has its width in front, 2 bits. */
#define BYTE_BITS 8
#define WORD_BITS 32
#define FRAMES_PER_KEY 8
#define WIDTH_MASK 3
#define WIDTH_UNIT 4

/* Reads the next signed number of the given width, low bits first. */
int motion_read_signed_bits(Bits *bits, int width)
{
    register unsigned char byte;
    register int value = 0;
    register int shift = 0;
    int bit;
    int left;
    register int unused_bits;
    byte = *bits->at;
    bit = bits->bit;
    while (width > 0) {
        if (BYTE_BITS - bit >= width) {
            value |= ((byte >> bit) & k_low_bit_masks[width]) << shift;
            shift += width;
            if (0) {
                *bits->at = byte;
                *bits->at = byte;
            } /* SHC regalloc barrier */
            bit += width;
            if (bit >= BYTE_BITS) {
                bits->at++;
                bit = 0;
            }
            width = 0;
        } else {
            value |= (byte >> bit) << shift;
            left = BYTE_BITS - bit;
            bit = 0;
            byte = *++bits->at;
            shift += left;
            width -= left;
        }
    }
    bits->bit = bit;
    unused_bits = WORD_BITS - shift;
    value <<= unused_bits;
    unused_bits = value >> unused_bits;
    return unused_bits;
}

/* Unpacks one frame of a packed motion part. */
short *motion_unpack_frame(Motion *motion, int id, float time, short *to)
{
    Bits *reader;
    Part *part;
    short *from;
    short *out, *p;
    unsigned short count;
    unsigned int size;
    unsigned short whole;
    Bits bits;
    int frame, i, width;
    unsigned int words;

    frame = time;

    out = to;
    if (to == 0) {
        if (0)
            ;
        to = g_render_scratch;
        out = to;
    } /* SHC regalloc barrier */
    part = *(motion->parts + id);
    from = part->data;
    count = part->size;
    if (0)
        *to = part->size; /* SHC regalloc barrier */
    words = count;
    words /= 2;

    size = count + part->extra;
    if (0)
        *to = count; /* SHC regalloc barrier */
    words = count / 2u;
    (char *)from += size * (frame / FRAMES_PER_KEY);
    if (0) {
        *out = 0;
    } /* SHC regalloc barrier */
    frame = frame % FRAMES_PER_KEY;

    for (i = words; i > 0; i--)
        *to++ = *from++;
    if (0) {
        *to = count;
    } /* SHC regalloc barrier */

    reader = &bits;
    reader->bit = 0;
    reader->at = (unsigned char *)from;

    while (frame-- > 0) {
        if (0) {
            *out = width;
        } /* SHC regalloc barrier */
        p = out;
        for (i = words; i > 0; i--) {
            width = motion_read_signed_bits(&bits, 2) & WIDTH_MASK;
            *p++ += motion_read_signed_bits(&bits, (width + 1) * WIDTH_UNIT);
        }
    }
    return out;
}
