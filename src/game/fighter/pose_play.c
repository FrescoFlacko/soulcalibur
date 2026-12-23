/* @unit 8c0454c0-8c046e20 -round=zero -speed */

typedef struct { float x, y, z, w; } Point;
typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct { short pitch, yaw, roll, x, y, z; } Grip;
typedef struct { signed char x, y, z, w; } Offset;
typedef struct { float small, large, weapon_scale; } Scales;
typedef struct { float x, y, z, w; } Vec4;
/* What the pose code shares */
typedef struct {
    float small, large, weapon_scale;
    float turn;                         /* 0x0C */
    int heading;                        /* 0x10 */
    int looking;                        /* 0x14 */
    signed char *hands;                 /* 0x18 */
    Matrix *root;                       /* 0x1C */
    Vec4 *goals;                        /* 0x20 */
    Vec4 goal;                          /* 0x24 */
    Vec4 place[2][18];                  /* 0x34 */
} Rig;
typedef struct {
    char pad_0000[0x2F0];
    float world_angle, motion_turn;           /* 0x2F0 */
    float motion_hip_x, motion_hip_y, motion_hip_z;
    char pad_0304[4];
    Vec4 goals[4];                      /* 0x308 */
    float far, farther;                 /* 0x348 */
    Matrix *root;                       /* 0x350 */
    char pad_0354[0x5C0C - 0x354];
    int side;                           /* 0x5C0C */
    char pad_5C10[0x20];
    int kind;                           /* 0x5C30 */
    char pad_5C34[0xF4];
    int character;                      /* 0x5D28 */
    char pad_5D2C[0x10];
    int parts;                          /* 0x5D3C */
    int style;
    char pad_5D44[0x68];
    Matrix *body;                       /* 0x5DAC */
    Matrix *hip;                        /* 0x5DB0 */
    Matrix *joints;                     /* 0x5DB4 */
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
typedef struct { int unk_00, unk_04, unk_08; Part *parts[1]; } Motion;
typedef struct { Matrix body[96]; Matrix parts[32]; } Joints;
typedef struct { signed char slot[4]; signed char face; } Hands;
typedef struct { int bit; unsigned char *at; } Bits;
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
typedef int F_42e66(Motion *motion, int id); extern volatile F_42e66 motion_get_flags;
typedef float F_42ec0(Motion *motion, int id); extern volatile F_42ec0 motion_get_base_turn;
extern void math_mtx_rot_zyx(Matrix *m, float x, float y, float z);
extern void math_mtx_rot_y(Matrix *m, float turn);
extern void math_mtx_mul_rot(Matrix *to, Matrix *a, Matrix *b);
typedef void F_43004(Matrix *to, Matrix *a, Matrix *b, float t); extern volatile F_43004 math_mtx_blend;
typedef void F_43050(Matrix *m, float scale); extern volatile F_43050 math_mtx_scale_axes;
typedef void F_43098(Matrix *m, signed char *hands); extern volatile F_43098 pose_apply_hierarchy;
typedef short *F_43200(Motion *motion, int id, float time, short *to, int count); extern volatile F_43200 motion_eval_curves;
typedef short *F_43400(short *from, Matrix *body, Vec4 *place, int flags, int side); extern volatile F_43400 pose_unpack_rotations;
typedef short *F_44920(short *from, Matrix *body, Vec4 *place, int flags, int side); extern volatile F_44920 pose_unpack_limb_goals;
extern float modff(float x, float *whole);
extern void math_vec3_normalize(Point *p);
extern void math_mtx_set_scale(Matrix *m, float scale);
extern void math_mtx_rot_zyx_bams(Matrix *m, int x, int y, int z);

typedef struct { Matrix head[3]; Matrix rest[128]; } Buffers;

/* Unpacks a pose, and places what each hand holds. */
void pose_unpack_weapon(short *from, Matrix *to, signed char *hand, int count, signed char *kind, Fighter *f, int flags)
{
    Matrix joint[10];
    int character, shift, parts;
    Grip *grip;
    signed char *held, *start;
    Matrix *m, *part;
    Scales *scales;
    Matrix *out;
    Offset *offset;
    float scale, x, y, z;
    float px, py, pz;
    int i, n, name;
    signed char *last;

    character = f->character;
    shift = flags & 0x800;
    grip = k_weapon_grip_table[character];
    held = g_character_weapon_joint_lists[character];
    if (0) ; /* SHC regalloc barrier */
    start = kind;
    parts = f->parts;
    part = joint;

    while (count-- > 0) {
        int tx, ty, tz;
        int a, b, c;

        a = *from++;
        b = *from++;
        c = *from++;
        if (0) { *from = a; *from = a; } /* SHC regalloc barrier */
        if (0) *from = b;
        tx = *from++;
        ty = *from++;
        tz = *from++;
        math_mtx_rot_zyx_bams(part, tx, ty, tz);
        part->x = a / 1000.0f;
        part->y = b / 1000.0f;
        part->z = c / 1000.0f;
        part++;
    }
    out = to + 20;
    i = 0;
    m = joint;
    kind += 20;
    offset = (Offset *)0 + character;
    (int)offset += (int)k_weapon_grip_shift_offsets; offset--;
    scales = (Scales *)&g_pose_rig;
    for (; i < 2; i++, kind++, out++, hand++, held++, grip++) {
        if (0) out->x = 1.0f; /* SHC regalloc barrier */
        if (0) { *(int *)out = (int)grip; *(int *)out = (int)grip; *(int *)out = (int)grip;   *(float *)out = scales->small; *(float *)out = scales->small; *(float *)out = scales->small; *(float *)out = scales->small;  *(int *)out = (int)kind; }
        switch (*hand) {
        case -1: {
            Point *row, *p;
            Matrix *src;

            *kind = -1;
            row = (Point *)out;
            src = &f->joints[96 + i];
            p = (Point *)src;
            for (n = 3; n > 0; n--) {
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
        case -3:
            if (*held < 0)
                break;
        case -2:
            name = *held;
            *kind = name;
            if (name < 13)
                scale = scales->small;
            else
                scale = scales->large;
            math_mtx_rot_zyx_bams(out, grip->pitch, grip->yaw, grip->roll);
            px = scale * grip->x;
            py = scale * grip->y;
            pz = scale * grip->z;
            if (shift && (name == 8 || name == 12)) {
                px += offset->x;
                py += offset->y;
                pz += offset->z;
            }
            if (0) { out->x = py; out->x = py; out->x = pz; } /* SHC regalloc barrier */
            out->x = px / 1000.0f;
            out->y = py / 1000.0f;
            out->z = pz / 1000.0f;
            break;
        default:
            name = *hand;
            *kind = name;
            if (name < 13)
                scale = scales->small;
            else if (scale <= 19.0f)
                scale = scales->large;
            else
                scale = 1.0f;
            x = m->x;
            y = m->y;
            z = m->z;
            if (shift && (name == 8 || name == 12)) {
                x += offset->x / 1000.0f;
                y += offset->y / 1000.0f;
                z += offset->z / 1000.0f;
            }
            if (0) { out->x = z; out->x = z; out->x = x; } /* SHC regalloc barrier */
            m->x = x * scale;
            m->y = y * scale;
            m->z = z * scale;
            *out = *m++;
            break;
        case -4:
            name = *held;
            *kind++ = name;
            *kind = name;
            if (0) { *(int *)out = name; *(int *)out = name; *(int *)out = name; *(int *)out = name; *(int *)out = name; *(int *)out = name; *(int *)out = name; *(int *)out = name; } /* SHC regalloc barrier */
            if (name < 13)
                scale = scales->small;
            else
                scale = scales->large;
            math_mtx_rot_zyx_bams(out, grip->pitch, grip->yaw, grip->roll);
            px = scale * grip->x;
            py = scale * grip->y;
            pz = scale * grip->z;
            if (shift && (name == 8 || name == 12)) {
                px += offset->x;
                py += offset->y;
                pz += offset->z;
            }
            if (0) { out->x = py; out->x = py; out->x = pz; } /* SHC regalloc barrier */
            out->x = px / 1000.0f;
            out->y = py / 1000.0f;
            out->z = pz / 1000.0f;
            out[1] = *out;
            out++;
            break;
        case -5:
            *kind++ = 1;
            *kind = 1;
            *out++ = *m++;
            *out = *m++;
            break;
        }
    }
    last = hand - 1;
    if (*last == 20) {
        n = parts - 2;
        while (n-- > 0) {
            *kind = kind - start - 1;
            kind++;
            *out++ = *m++;
        }
    } else if (*last <= -2 && f->style == 11) {
        n = 7;
        while (n-- > 0) {
            *kind = kind - start - 1;
            kind++;
            if (0) *kind = n; /* SHC regalloc barrier */
            math_mtx_set_scale(out, 1.0f);
            out->x = 0.085f;
            out->y = 0.0f;
            out->z = 0.0f;
            out++;
        }
    }
    *kind = -2;
}

#pragma inline(hand_count, frame_count, place_joints)
static int hand_count(Motion *motion, int id) { return motion->parts[id]->hand & 15; }
static int frame_count(Motion *motion, int id) { return motion->parts[id]->frames; }
static short *place_joints(short *from, Matrix *body, Vec4 *place, int flags, int side)
{
    if (0) body++; /* SHC regalloc barrier */
    if (flags & 4) from = pose_unpack_limb_goals(from, body, place, flags, side); else from = pose_unpack_rotations(from, body, place, flags, side); return from;
}
extern int motion_read_signed_bits(Bits *b, int width);
extern short *motion_unpack_frame(Motion *motion, int id, float time, short *to);

/* Poses a fighter at a moment of a motion. */
void pose_evaluate(Motion *motion, int id, float time, Fighter *f)
{
    Matrix spin; float whole;
    int flags, frames, hand, frame, i, after;
    Rig *rig;
    Matrix *body, *m, *to, *joint;
    Vec4 *place;
    short *from, *next;
    float part, last, turn;
    signed char *kinds;

    if (0) id++; /* SHC regalloc barrier */
    rig = &g_pose_rig;
    joint = f->body;
    if (0) f->side = f->kind; /* SHC regalloc barrier */
    if (0) { f->side = frames; }
    place = &rig->place[f->side][0];
    {
        float *s = &g_character_size_table[f->kind].small;
        rig->small = *s++;
        rig->large = *s++;
        rig->weapon_scale = *s;
    }
    if (f->kind == 16 || f->kind == 19)
        rig->weapon_scale = g_borrowed_style_size_table[f->character][f->kind == 19];
    rig->goals = f->goals;
    rig->root = f->root;
    rig->heading = f->turn_offset * 65536.0f;
    flags = motion_get_flags(motion, id);
    frames = frame_count(motion, id);
    hand = motion->parts[id]->hand & 15;
    if (0) id++; /* SHC regalloc barrier */
    hand = hand_count(motion, id);kinds = motion->parts[id]->kinds;
    if (flags & 0x80)
        frames++;
    if (flags & 32) {
        frames = (frames + 1) >> 1; time /= 2.0f;
    } else if (flags & 64) {
        frames = (frames + 3) >> 2; time /= 4.0f;
    }
    if (0) { f->side = frame; f->side = frame; f->side = frame; } /* SHC regalloc barrier */
    last = frames - 1;
    if (0) { f->side = frame; } /* SHC regalloc barrier */
    if (time > last)
        time = last;
    else if (time < 0.0f)
        time = 0.0f;
    f->world_angle = f->angle + motion_get_base_turn(motion, id);
    body = g_pose_frame_bones;
    math_mtx_rot_zyx(body, f->pitch, f->world_angle, f->roll);
    if (0) { kinds++; } /* SHC regalloc barrier */
    body->x = f->pos_x;
    body->y = f->pos_y + f->height_offset;
    body->z = f->pos_z;
    if (flags & 16) {
        from = motion_eval_curves(motion, id, time, 0, 0);
        from = place_joints(from, body, place, flags, f->side); pose_unpack_weapon(from, body, kinds, hand, rig->hands, f, flags);
    } else {
        frame = time;
        if (!(flags & 0x400)) { from = motion->parts[id]->data; (char *)from += motion->parts[id]->size * frame; } else from = motion_unpack_frame(motion, id, time, 0);
        from = place_joints(from, body, place, flags, f->side); pose_unpack_weapon(from, body, kinds, hand, rig->hands, f, flags);
        if ((part = modff(time, &whole)) != 0.0f) {
            g_pose_next_frame_bones[0] = *body;
            after = frame + 1; if (after < frames) {
    if (!(flags & 0x400)) { if (0) after++; from = motion->parts[id]->data; (char *)from += motion->parts[id]->size * after; } else from = motion_unpack_frame(motion, id, time + 1.0f, 0); /* SHC regalloc barrier */
                from = place_joints(from, g_pose_next_frame_bones, place, flags, f->side); pose_unpack_weapon(from, g_pose_next_frame_bones, kinds, hand, rig->hands, f, flags);
                to = g_pose_next_frame_bones;
                m = body;
                for (i = 0; i < 32; i++, m++, to++)
                    math_mtx_blend(m, m, to, part);
            }
        }
    }
    { Hands *hands = (Hands *)rig->hands; if (rig->looking > 0) hands->face = -1; else if (hands == (Hands *)g_pose_joint_parents) hands->face = 3; else hands->face = 1; }
    turn = f->waist_turn;
    if (turn != 0.0f) {
        math_mtx_rot_y(&spin, turn);
        spin.x = spin.y = spin.z = 0.0f;
        math_mtx_mul_rot(body + 1, &spin, body + 1);
    }
    pose_apply_hierarchy(body, rig->hands);
    to = joint;
    m = body;
    for (i = 0; i <= 19; i++, to++, m++) {
        if (i == 4 && g_pose_waist_attach > 0) {
            spin.x = m->x;
            spin.y = m->y;
            spin.z = m->z;
            spin.w = 1.0f;
            ld_ext(body + 3);
            ftrv((Vec4 *)&spin.x, (Vec4 *)&spin.x);
            m->x = spin.x;
            m->y = spin.y;
            m->z = spin.z;
        }
        *to = *m;
    }
    to = joint + 96;
    i = 0; while (i < f->parts) { *to++ = *m++; i++; }
}

/* Poses a fighter between two motions. */
void pose_evaluate_blend(Motion *a, int b, float time, Motion *c, int d, float other, float t, Fighter *f, float extra, Matrix *over)
{
    int i, n;
    Matrix *spare, *to, *from;
    Rig *rig;
    float turn; float x, y, z, scale;

    spare = ((Buffers *)g_render_scratch)->rest;
    if (rig = &g_pose_rig, !(t < 0.0f)) {
        if (!(t > 1e-6f)) {
            pose_evaluate(a, b, time, f);
        } else if (t >= 1.0f) {
            pose_evaluate(c, d, other, f);
        } else {
            pose_evaluate(a, b, time, f);
            turn = rig->turn;
            to = f->body;
            f->body = from = spare; pose_evaluate(c, d, other, f);
            rig->turn = turn + (rig->turn - turn) * t;
            f->body = to;
            for (d = 0; d <= 19; d++, to++, from++)
                math_mtx_blend(to, to, from, t);
    if (0) f->parts = 0x1800; /* SHC regalloc barrier */
    to = f->body + 96;
            from = ((Joints *)spare)->parts;
            for (n = f->parts; n > 0; n--, to++, from++)
                math_mtx_blend(to, to, from, t);
        }
        f->motion_turn = rig->turn;
        f->motion_hip_x = f->hip->x;
        f->motion_hip_y = f->hip->y;
        f->motion_hip_z = f->hip->z;
    if (0) over++; /* SHC regalloc barrier */
    } else {
        t = (float)(int)time;
        pose_evaluate(a, b, t, f);
        f->motion_turn = rig->turn;
        f->motion_hip_x = f->hip->x;
        f->motion_hip_y = f->hip->y;

        f->motion_hip_z = f->hip->z;
        to = f->body;
        x = f->pos_x; other = f->pos_y + f->height_offset; z = f->pos_z; if (0) time = other; /* SHC regalloc barrier */
        f->pos_x = f->hip->x;
        f->pos_y = 0.0f;
        f->pos_z = f->hip->z;
        f->body = spare;
        pose_evaluate(c, d, 0.0f, f);
        from = spare; f->body = to;
        f->pos_x = x;
    if (0) time = other; /* SHC regalloc barrier */
    f->pos_y = other;
    if (0) time = other; /* SHC regalloc barrier */
        f->pos_z = z;
        t = time - t;
        for (d = 0; d <= 19; d++, to++, from++)
            math_mtx_blend(to, to, from, t);
        to = f->body + 96;
        from = ((Joints *)spare)->parts;
        for (n = f->parts; n > 0; n--, to++, from++)
            math_mtx_blend(to, to, from, t);
    }
    if (extra > 0.0f && over) {
        to = f->body;
        x = to[1].x; z = to[1].z;
        from = over;
        for (i = 0; i < 32; i++, to++, from++)
            math_mtx_blend(to, to, from, extra);
        to = f->body + 96;
        from = ((Joints *)over)->parts;
        for (n = f->parts; n > 0; n--, to++, from++)
            math_mtx_blend(to, to, from, extra);
        to = f->body;
        x -= to[1].x;
        z -= to[1].z;
        for (i = 0; i < 32; i++, to++) {
            to->x += x;
            to->z += z;
        }
        to = f->body + 96;
        for (n = f->parts; n > 0; n--, to++) {
            to->x += x;
            to->z += z;
        }
    }
    if (0) to = f->body + 96; /* SHC regalloc barrier */
    scale = rig->weapon_scale; if (scale != 1.0f) {
        to = f->body + 96;
        for (n = f->parts; n > 0; n--)
            math_mtx_scale_axes(to++, scale);
    }
    {
        float old; float len; float dx, dz, *p; Matrix *body, *hip;

        p = &f->far; hip = f->hip; body = f->body; dx = hip->x - body->x; dz = hip->z - body->z; old = *p;
        p[0] = _builtin_sqrtf(dx * dx + dz * dz); p[1] = p[0] - old;
    }
}

/* Where a motion puts the hip at a moment. */
void motion_get_hip_offset(Motion *motion, int id, float time, Vec4 *out, Fighter *f)
{
    short at[3], next[3]; int spare[1]; float s, c;
    int flags, frame, d, packed, count;
    register float step;
    short *from, *p, *q;
    float frames, last, frac, scale, len;
    Part *part;

    flags = motion_get_flags(motion, id);
    if (0) { motion_get_flags(motion, id); f->side = flags; } /* SHC regalloc barrier */
    if (flags & 16) {
        motion_eval_curves(motion, id, time, &at[0], 3);
        at[0] += (int)(f->turn_offset * 65536.0f);
    } else {
        part = motion->parts[id];
        frames = frame_count(motion, id);
        if (flags & 0x80)
            frames++;
        if (flags & 32) {
            frames = (int)((frames + 1.0f) / 2.0f); time /= 2.0f;
        } else if (flags & 64) {
            time /= 4.0f; frames = (int)((frames + 3.0f) / 4.0f);
    if (0) { part++; part++; } /* SHC regalloc barrier */
        }
        last = frames - 1.0f;
        if (time > last)
            time = last;
        else if (time < 0.0f)
            time = 0.0f;
    if (0) motion_unpack_frame(motion, id, time, from); /* SHC regalloc barrier */
    frame = time; frac = time; frac -= (float)frame; if (0) frame = 0;
        flags &= 0x400; packed = flags; if (packed) {
            from = g_render_scratch;
            motion_unpack_frame(motion, id, (float)frame, from);
        } else {
            { from = part->data; (char *)from += part->size * frame; }
    if (0) { packed++; } /* SHC regalloc barrier */
        }
        at[0] = *from++ + (int)(f->turn_offset * 65536.0f); at[1] = *from++; at[2] = *from;
        if (0) out->x = time; /* SHC regalloc barrier */
        if (frac != 0.0f) {
            frame++; if (frame >= (int)frames) frame = (int)frames;
            if (packed) {
 from = g_render_scratch; motion_unpack_frame(motion, id, frame, from);
 } else { { from = part->data; (char *)from += part->size * frame; } }
            next[0] = *from++ + (int)(f->turn_offset * 65536.0f); next[1] = *from++; next[2] = *from;
            { unsigned short a1 = next[0], a2 = at[0]; d = a1 - a2; }
            if (d >= 0x8000)
                d += -0x10000;
            else if (d < -0x8000)
                d += 0x10000;
    if (0) { *p = d; } /* SHC regalloc barrier */
            at[0] += d * frac; p = at + 1;
            *p += (next[1] - *p) * frac;
            p = at + 2;
            *p += (next[2] - *p) * frac;
        }
    }
    scale = g_character_size_table[f->kind].large / 1000.0f;
    out->y = at[1] * scale; fsca(at[0], &s, &c);
    len = at[2] * scale; out->x = s * len; out->z = c * len;
}

/* Poses a fighter into other matrices, and leaves the fighter as it was. */
Matrix *pose_evaluate_to_buffer(Motion *a, int b, float time, Motion *c, int d, float other, float t, Fighter *f, Matrix *out)
{
int n; float scale, farther, far, turn; Matrix *m, *saved;

    saved = f->body;
    f->body = out;
    turn = f->motion_turn;
    far = f->far;
    farther = f->farther;
    pose_evaluate_blend(a, b, time, c, d, other, t, f, 0.0f, 0);
    if (0) f->farther = farther; /* SHC regalloc barrier */
    scale = g_character_size_table[f->kind].weapon_scale;
    if (scale != 1.0f) {
        m = ((Joints *)out)->parts; scale = 1.0f / scale;
        for (n = f->parts; n > 0; n--, m++) math_mtx_scale_axes(m, scale);
    }
    f->body = saved;
    f->motion_turn = turn;
    f->far = far;
    f->farther = farther;
    return out;
}

/* Reads the next signed number of the given width, low bits first. */
int motion_read_signed_bits(Bits *b, int width)
{
    register unsigned char byte;
    register int value = 0;
    register int shift = 0;
    int bit;
    int left;
    register int n;
    byte = *b->at;
    bit = b->bit;
    while (width > 0) {
        if (8 - bit >= width) {
            value |= ((byte >> bit) & k_low_bit_masks[width]) << shift;
            shift += width;
    if (0) { *b->at = byte; *b->at = byte; } /* SHC regalloc barrier */
            bit += width;
            if (bit >= 8) { b->at++; bit = 0; }
            width = 0;
        } else {
            value |= (byte >> bit) << shift;
            left = 8 - bit;
            bit = 0;
            byte = *++b->at;
            shift += left;
            width -= left;
        }
    }
    b->bit = bit;
    n = 32 - shift;
    value <<= n;
    n = value >> n;
    return n;
}

/* Unpacks one frame of a packed motion part. */
short *motion_unpack_frame(Motion *motion, int id, float time, short *to)
{
    Bits *b;
    Part *part; short *from; short *out, *p;
    unsigned short count; unsigned int size; unsigned short whole;
    Bits bits;
    int frame, i, width;
    unsigned int n;

    frame = time;

    out = to; if (to == 0) { if (0) ; to = g_render_scratch; out = to; } /* SHC regalloc barrier */
    part = *(motion->parts + id);
    from = part->data; count = part->size;
    if (0) *to = part->size; /* SHC regalloc barrier */
    n = count; n /= 2;

    size = count + part->extra;
    if (0) *to = count; /* SHC regalloc barrier */
    n = count / 2u;
    (char *)from += size * (frame / 8);
    if (0) { *out = 0; } /* SHC regalloc barrier */
    frame = frame % 8;

    for (i = n; i > 0; i--) *to++ = *from++;
    if (0) { *to = count; } /* SHC regalloc barrier */

    b = &bits; b->bit = 0; b->at = (unsigned char *)from;

    while (frame-- > 0) {
    if (0) { *out = width; } /* SHC regalloc barrier */
        p = out;
        for (i = n; i > 0; i--) {
            width = motion_read_signed_bits(&bits, 2) & 3;
            *p++ += motion_read_signed_bits(&bits, (width + 1) * 4);
        }
    }
    return out;
}
