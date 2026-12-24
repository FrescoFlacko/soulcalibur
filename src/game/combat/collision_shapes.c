/* @unit 8c04dc00-8c050840 @fill NOP:00 -round=zero -speed */
/* Hit detection: places the attack and body shapes on the bones and tests them. Also body push-out and the
   ring's edges. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float x, y, z;
} Vec;
typedef struct {
    float unk_00[12];
    Vec pos;
    float unk_3C;
} Matrix;
typedef struct {
    float unk_00[4];
    Vec pos;
    float unk_1C;
} Sphere;
typedef struct {
    float unk_00[6];
    Vec a, b, c, d;
} Quad;
typedef struct {
    signed char type;
    char unk_01;
    unsigned short count;
    int unk_04;
} Shapes;
typedef struct {
    int unk_00;
    Shapes *shapes;
} Node;
typedef struct {
    char unk_0000[12];
    Node nodes1[25];
    Node nodes2[23];
    char unk_018C[23584];
    Matrix *pose_matrices;
    char unk_5DB0[6924];
    Vec pos;
    float unk_78C8;
    Vec last_pos;
} Model;

#define SHIFT(v) \
    (v).x += x;  \
    (v).y += y;  \
    (v).z += z

#define SHIFT_NODES(list, total)               \
    {                                          \
        Node *node = list;                     \
        int i;                                 \
        for (i = 0; i < total; i++, node++) {  \
            Shapes *s = node->shapes;          \
            int n;                             \
            if (!s)                            \
                continue;                      \
            n = s->count;                      \
            switch (s->type) {                 \
            case 0: {                          \
                Sphere *p = (Sphere *)(s + 1); \
                for (; n > 0; n--, p++) {      \
                    SHIFT(p->pos);             \
                }                              \
                break;                         \
            }                                  \
            case 1: {                          \
                Quad *q = (Quad *)(s + 1);     \
                for (; n > 0; n--, q++) {      \
                    SHIFT(q->a);               \
                    SHIFT(q->b);               \
                    SHIFT(q->c);               \
                    SHIFT(q->d);               \
                }                              \
                break;                         \
            }                                  \
            }                                  \
        }                                      \
    }

/* The bones, and the extra points that move with them. */
#define MODEL_BONES 106
#define NODES_2 23
#define NODES_1 25

/* Moves a character, with its bone matrices and collision shapes, by x, y, z. */
void model_translate_all(Model *model, float x, float y, float z)
{
    Matrix *bone = model->pose_matrices;
    unsigned k;

    SHIFT(model->pos);
    SHIFT(model->last_pos);
    for (k = 0; k < MODEL_BONES; k++, bone++) {
        SHIFT(bone->pos);
    }
    SHIFT_NODES(model->nodes2, NODES_2)
    SHIFT_NODES(model->nodes1, NODES_1)
}

typedef struct {
    Vec4 x, y, z, t;
} Bone;
/* A hit ball and a hit quad: two triangles over four corners. */
typedef struct {
    Vec3 local;
    float r;
    Vec3 pos;
    float *power;
} Ball;
typedef Vec3 Edge[2];
typedef struct {
    Edge local, edge[2];
} Wall;
typedef struct {
    signed char type, bone;
    unsigned short count;
    Bone *move;
    union {
        char recs[4];
        Ball balls[1];
        Wall walls[1];
    } u;
} List;
typedef struct {
    int hits;
    List *list;
} Slot;
/* A bone against the ring's edge. */
typedef struct {
    int side;
    float angle, area, dist;
} Hit;
typedef struct Actor {
    float push_share;
    int ring_edge_mode, unk_0008;
    Slot attack[25];
    Slot body[50];
    int body_mask, attack_mask, target_mask, push_mode, node_flag_bits;
    float body_top, body_bottom;
    float edge_distance, edge_angle;
    float push_x, push_z;
    float recovery_ramp;
    Hit hits[1];
    char unk_02A4[0x5968];
    int side;
    char unk_5C10[0x118];
    int style;
    char unk_5D2C[0xc];
    struct Actor *opponent;
    char unk_5D3C[0x70];
    Bone *pose_matrices;
    Bone *root_matrix, *last_pose_matrices;
    char unk_5DB8[0x1ec4];
    int throw_role;
    char unk_7C80[0xa5c];
} Actor;
typedef struct {
    int seen[2];
    short count, touch;
    float turn, push_x, push_z;
    int wall;
    float x, z, top, bottom, radius, power;
} Reach;
/* One straight side of the ring: its ends, share of the turn, scale to a distance, outward normal. */
typedef struct {
    float x0, z0, x1, z1, span, half, scale, nx, nz, angle;
} Side;

extern Actor g_fighters[2];
typedef struct {
    Reach reach[2];
    int moved, unk_6C;
    float power;
    int hold[2];
    Side *sides;
    int count;
    float turn;
    float push[2][2];
} Work;
extern Work g_collision_work;
extern int g_system_game_frame;

#define COPY(d, s) \
    (d).x = (s).x; \
    (d).y = (s).y; \
    (d).z = (s).z
#define TIP(d, m)                                \
    (d).x = (m).t.x + (m).x.x * 85.0f / 1000.0f; \
    (d).y = (m).t.y + 85.0f * (m).x.y / 1000.0f; \
    (d).z = (m).t.z + 85.0f * (m).x.z / 1000.0f

/* Shapes. The first 16 are the balls of the body, 16 to 22 the walls of the weapon, 23 and 24 the clash walls. */
#define SHAPE_SLOTS 25
#define WHIP_FORM_SHIFT 28
#define WHIP_TIP_BONE 104
#define WHIP_TIP_WALL 21
#define WHIP_TIP_X 0.085f
#define WHIP_TIP_HALF_WIDTH 0.1f
#define LOWEST_START 32767.0f
#define SPAN_FLOOR_MARGIN (-0.01f)
#define FOOT_BONE_1 15
#define FOOT_BONE_2 18
#define UPPER_BODY_BONE 3
#define SWEEP_NUDGE 0.05f /* makes sure a swept face has some width */
#define BODY_SHAPES 16
#define BODY_SHAPE_BITS 0xffff
#define FIRST_WALL_BIT 0x10000
#define FIRST_CLASH_SHAPE 23
#define FIRST_CLASH_BIT 0x800000
#define FARTHEST 1.0e10f
#define SHAPES_BODY_2P 3 /* side 1, kind 1 */
#define PUSH_RECOVERY 0.125f

/* Places an actor's hit shapes on its bones, once a frame unless forced. */
void hitbox_update_world_shapes(int id, Bone *bones, Slot *slots, unsigned flags, int force)
{
    int side = id & 1;
    int frame = g_system_game_frame;
    int kind = id >> 1;
    int state = g_fighters[side].style;
    Slot *base = slots;
    int last = -1;
    int two = 2;
    Reach *reach;
    List *list;
    Ball *ball;
    Wall *wall;
    float highest, lowest, y;
    int i, n;
    Vec4 local_pos, second_corner;

    if (0 == force && frame == g_collision_work.reach[side].seen[kind])
        return;
    reach = &g_collision_work.reach[side];
    reach->seen[kind] = frame;
    frame = frame & 1;
    highest = -1.0f;
    lowest = LOWEST_START;
    if (!kind && state == SC_CHAR_IVY) {
        slots[19].list->count = 0;
        flags >>= WHIP_FORM_SHIFT;
        switch (flags) {
        case 0:
        case 1:
            slots[WHIP_TIP_WALL].list->bone = WHIP_TIP_BONE;
            slots[WHIP_TIP_WALL].list->count = two;
            slots[WHIP_TIP_WALL].list->u.walls[0].local[0].x = WHIP_TIP_X;
            slots[WHIP_TIP_WALL].list->u.walls[0].local[0].y = -WHIP_TIP_HALF_WIDTH;
            slots[WHIP_TIP_WALL].list->u.walls[0].local[0].z = -WHIP_TIP_HALF_WIDTH;
            slots[WHIP_TIP_WALL].list->u.walls[0].local[1].x = WHIP_TIP_X;
            slots[WHIP_TIP_WALL].list->u.walls[0].local[1].y = WHIP_TIP_HALF_WIDTH;
            slots[WHIP_TIP_WALL].list->u.walls[0].local[1].z = WHIP_TIP_HALF_WIDTH;
            slots[WHIP_TIP_WALL].list->u.walls[1].local[0].x = WHIP_TIP_X;
            slots[WHIP_TIP_WALL].list->u.walls[1].local[0].y = WHIP_TIP_HALF_WIDTH;
            slots[WHIP_TIP_WALL].list->u.walls[1].local[0].z = -WHIP_TIP_HALF_WIDTH;
            slots[WHIP_TIP_WALL].list->u.walls[1].local[1].x = WHIP_TIP_X;
            if (0)
                flags++; /* SHC regalloc barrier */
            slots[WHIP_TIP_WALL].list->u.walls[1].local[1].y = -WHIP_TIP_HALF_WIDTH;
            slots[WHIP_TIP_WALL].list->u.walls[1].local[1].z = WHIP_TIP_HALF_WIDTH;
            if (0)
                bones++; /* SHC regalloc barrier */
            break;
        default:
            slots[21].list->count = 0;
        }
    }
    for (i = SHAPE_SLOTS; i > 0; i--, slots++) {
        slots->hits = 0;
        if (!(list = slots->list))
            continue;
        if ((n = list->count) <= 0)
            continue;
        list->move = &bones[list->bone];
        if (last != list->bone) {
            last = list->bone;
            ld_ext((float(*)[4])list->move);
        }
        switch (list->type) {
        case 0:
            ball = (Ball *)list->u.recs;
            for (; n-- > 0; ball++) {
                local_pos.x = ball->local.x;
                local_pos.y = ball->local.y;
                if (0)
                    flags++; /* SHC regalloc barrier */
                local_pos.z = ball->local.z;
                local_pos.w = 1.0f;
                ftrv((float *)&local_pos, (float *)&local_pos);
                ball->pos.x = local_pos.x;
                ball->pos.y = y = local_pos.y;
                ball->pos.z = local_pos.z;
                if (y > highest)
                    highest = y;
                else if (lowest > y)
                    lowest = y;
            }
            break;
        case 1:
            wall = (Wall *)list->u.recs;
            if (0)
                bones++; /* SHC regalloc barrier */
            while (n--) {
                local_pos.x = wall->local[0].x;
                local_pos.y = wall->local[0].y;
                local_pos.z = wall->local[0].z;
                local_pos.w = 1.0f;
                ftrv((float *)&local_pos, (float *)&local_pos);
                second_corner.x = wall->local[1].x;
                second_corner.y = wall->local[1].y;
                second_corner.z = wall->local[1].z;
                second_corner.w = 1.0f;
                ftrv((float *)&second_corner, (float *)&second_corner);
                COPY(wall->edge[frame][0], local_pos);
                COPY(wall->edge[frame][1], second_corner);
                wall++;
            }
            break;
        }
    }
    reach->top = highest;
    reach->bottom = lowest;
    if (kind) {
        g_fighters[side].body_top = highest;
        g_fighters[side].body_bottom = lowest;
    }
    if (kind == 0 && state == SC_CHAR_IVY) {
        Bone *bone;

        bone = (&g_fighters[side])->pose_matrices;
        slots = &base[19];
        list = slots->list;
        switch (flags) {
        case 0:
            list->count = 1;
            COPY(list->u.walls[0].edge[frame][0], bones[96].t);
            TIP(list->u.walls[0].edge[frame][1], bones[104]);
            break;
        case 1:
            list->count = two;
            COPY(list->u.walls[0].edge[frame][0], bone[96].t);
            COPY(list->u.walls[0].edge[frame][1], bone[100].t);
            COPY(list->u.walls[1].edge[frame][0], bone[100].t);
            TIP(list->u.walls[1].edge[frame][1], bone[104]);
            break;
        case 2:
            list->count = two;
            COPY(list->u.walls[0].edge[frame][0], bone[96].t);
            COPY(list->u.walls[0].edge[frame][1], bone[98].t);
            COPY(list->u.walls[1].edge[frame][0], bone[98].t);
            COPY(list->u.walls[1].edge[frame][1], bone[100].t);
            list = slots[2].list;
            list->count = two;
            COPY(list->u.walls[0].edge[frame][0], bone[100].t);
            COPY(list->u.walls[0].edge[frame][1], bone[102].t);
            COPY(list->u.walls[1].edge[frame][0], bone[102].t);
            TIP(list->u.walls[1].edge[frame][1], bone[104]);
            if (0)
                g_system_game_frame++; /* SHC regalloc barrier */
            break;
        }
    }
}

#define sqrt(x) _builtin_sqrtf(x)
typedef struct {
    float m[4][4];
} Mat;
/* A triangle in its own plane: the world-to-plane matrix, the lengths of its
   two sides, its corners and what the inside test needs. */
typedef struct {
    float xx, yx, zx, xw;
    float xy, yy, zy, yw;
    float xz, yz, zz, zw;
    float x, y, z, w;
    float size[2];
    Vec3 p[2];
    float scale;
    float area;
} Face;
extern float g_hitbox_best_distance;
extern float math_point_line_dist_sq(Vec3 *a, Vec3 *b, Vec3 *p, float *t);
extern float math_vec3_normalize(Vec4 *v);
extern void math_vec3_cross(Vec4 *out, Vec4 *a, Vec4 *b);
extern void math_mtx_copy_transpose_rot(Mat *out, Mat *in);

/* How high and how low an actor reaches: `kind` says with what. */
void fighter_get_height_span(int side, int kind, float *top, float *bottom)
{
    Reach *reach = &g_collision_work.reach[side];
    Actor *actor = &g_fighters[side];
    float highest, lowest, height;
    switch (kind) {
    case 0:
        highest = reach->top;
        lowest = SPAN_FLOOR_MARGIN;
        break;
    case 1:
        highest = reach->top;
        lowest = actor->pose_matrices[FOOT_BONE_1].t.y;
        height = actor->pose_matrices[FOOT_BONE_2].t.y;
        if (lowest > height)
            lowest = height;
        if (lowest > actor->pose_matrices[14].t.y)
            lowest = actor->pose_matrices[14].t.y;
        break;
    case 2:
        highest = actor->pose_matrices[UPPER_BODY_BONE].t.y;
        lowest = reach->bottom;
        break;
    case 3:
        highest = reach->top;
        lowest = actor->pose_matrices[14].t.y;
        break;
    }
    if (lowest > highest) {
        height = highest;
        highest = lowest;
        lowest = height;
    }
    *top = highest;
    *bottom = lowest;
}

/* Whether two balls touch. */
int collide_ball_ball(Vec3 *pos_a, float radius_a, Vec3 *pos_b, float radius_b)
{
    float x, y, z;
    radius_a += radius_b;
    radius_b = -radius_a;
    x = pos_a->x - pos_b->x;
    if (x > radius_a || x < radius_b)
        return 0;
    x = x * x;
    y = pos_a->y - pos_b->y;
    if (y > radius_a || y < radius_b)
        return 0;
    y = y * y;
    z = pos_a->z - pos_b->z;
    if (z > radius_a || z < radius_b)
        return 0;
    z = z * z;
    radius_b = radius_b * radius_b;
    radius_a = x + y + z;
    return radius_a <= radius_b;
}

/* Whether a ball reaches the origin. */
int collide_ball_origin(Vec3 *pos, float radius)
{
    Vec3 zero;

    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    return collide_ball_ball(pos, radius, &zero, 0.0f);
}

/* How deep two balls overlap, 0 when they do not touch. */
float collide_ball_ball_depth(Vec3 *pos_a, Vec3 *pos_b, float radius_a, float radius_b)
{
    float distance, delta;

    radius_a = radius_a + radius_b;
    radius_b = -radius_a;
    distance = pos_a->x - pos_b->x;
    if (distance > radius_a || distance < radius_b)
        return 0.0f;
    distance = distance * distance;
    delta = pos_a->y - pos_b->y;
    if (delta > radius_a || delta < radius_b)
        return 0.0f;
    distance = distance + delta * delta;
    delta = pos_a->z - pos_b->z;
    if (delta > radius_a || delta < radius_b)
        return 0.0f;
    distance = distance + delta * delta;
    radius_b = radius_b * radius_b;
    if (distance <= radius_b)
        return radius_a - sqrt(distance);
    return 0.0f;
}

/* Whether a ball touches either of two faces. */
int collide_ball_faces(Face *face, Vec3 *centre, float radius)
{
    int i, outside;
    float *size;
    Vec4 local;
    float along, radius_sq, x, y, z;

    radius_sq = radius * radius;
    for (i = 1; i >= 0; i--, face++) {
        size = face->size;
        if (size[0] == 0.0f || size[1] == 0.0f)
            goto next;
        if (face->scale == 0.0f)
            goto next;
        ld_ext((float(*)[4])face);
        ftrv((float *)centre, (float *)&local);
        z = local.z;
        if (z < 0.0f)
            z = -z;
        if (z > radius)
            goto next;
        x = local.x * face->scale;
        y = local.y * face->scale;
        if (x < 0.0f || x > face->size[0])
            goto edge;
        if (y < 0.0f || y > face->size[1])
            goto edge;
        size = face->size;
        if (x * ((Vec3 *)size)->y + y * ((Vec3 *)size)->x <= face->area)
            goto hit;
    edge:
        outside = (y < 0.0f) << 1;
        outside |= x < 0.0f;
        switch (outside) {
        case 0:
            if (math_point_line_dist_sq(&face->p[0], &face->p[1], centre, &along) > radius_sq)
                goto next;
            if (along < 0.0f) {
                if (collide_ball_ball(&face->p[0], radius, centre, 0.0f) == 0)
                    goto next;
            } else if (along > 1.0f) {
                if (collide_ball_ball(&face->p[1], radius, centre, 0.0f) == 0)
                    goto next;
            }
            break;
        case 2:
            local.x = local.y = local.z = 0.0f;
            if (math_point_line_dist_sq((Vec3 *)&local, &face->p[0], centre, &along) > radius_sq)
                goto next;
            if (along < 0.0f) {
                if (collide_ball_origin(centre, radius) == 0)
                    goto next;
            } else if (along > 1.0f) {
                if (collide_ball_ball(&face->p[1], radius, centre, 0.0f) == 0)
                    goto next;
            }
            break;
        case 1:
            local.x = local.y = local.z = 0.0f;
            if (math_point_line_dist_sq((Vec3 *)&local, &face->p[1], centre, &along) > radius_sq)
                goto next;
            if (along < 0.0f) {
                if (collide_ball_origin(centre, radius) == 0)
                    goto next;
            } else if (along > 1.0f) {
                if (collide_ball_ball(&face->p[1], radius, centre, 0.0f) == 0)
                    goto next;
            }
            break;
        case 3:
            if (collide_ball_origin(centre, radius) == 0)
                goto next;
            break;
        default:
            goto next;
        }
    hit:
        return 1;
    next:;
    }
    return 0;
}

/* Sets up the two faces that share edge `b`; a bit is set for each usable one. */
int collide_setup_face_pair(Face *tri, Vec4 *edge_a, Vec4 *edge_b, Vec4 *edge_c)
{
    int flags = 3;
    int i, bit, mask;
    Vec4 unit_a, unit_b, unit_c, normal;
    Mat inv;
    Face *face;
    float x;

    if (edge_a->x == 0.0f && edge_a->y == 0.0f && edge_a->z == 0.0f) {
        flags = 2;
        tri->size[0] = 0.0f;
    } else {
        unit_a = *edge_a;
        if (!((tri->size[0] = sqrt(math_vec3_normalize(&unit_a))) > 0.0f))
            flags = 2;
    }
    face = tri + 1;
    if (edge_b->x == 0.0f && edge_b->y == 0.0f && edge_b->z == 0.0f) {
        flags &= ~3;
        tri->size[1] = 0.0f;
        face->size[0] = 0.0f;
    } else {
        unit_b = *edge_b;
        if (!((face->size[0] = tri->size[1] = sqrt(math_vec3_normalize(&unit_b))) > 0.0f))
            flags &= ~3;
    }
    if (edge_c->x == 0.0f && edge_c->y == 0.0f && edge_c->z == 0.0f) {
        flags &= ~2;
        face->size[1] = 0.0f;
    } else {
        unit_c = *edge_c;
        if (!((face->size[1] = sqrt(math_vec3_normalize(&unit_c))) > 0.0f))
            flags &= ~2;
    }
    for (i = 1, bit = 1; i >= 0; i--, bit <<= 1) {
        tri->area = 0.0f;
        face = tri;
        if (!(flags & bit))
            goto next;
        mask = ~bit;
        if (edge_a->x == edge_b->x && edge_a->y == edge_b->y && edge_a->z == edge_b->z) {
            flags &= mask;
            tri->size[0] = 0.0f;
            goto next;
        }
        face->xx = unit_a.x;
        face->xy = unit_a.y;
        face->xz = unit_a.z;
        math_vec3_cross(&normal, &unit_a, &unit_b);
        if (!(math_vec3_normalize(&normal) > 0.0f)) {
            flags &= mask;
            tri->size[0] = 0.0f;
            goto next;
        }
        face->zx = normal.x;
        face->zy = normal.y;
        face->zz = normal.z;
        math_vec3_cross(&normal, &unit_a, &normal);
        face->yx = normal.x;
        face->yy = normal.y;
        face->yz = normal.z;
        if (normal.x == 0.0f && normal.y == 0.0f && normal.z == 0.0f) {
            flags &= mask;
            tri->size[0] = 0.0f;
            goto next;
        }
        face->xw = face->yw = face->zw = face->x = face->y = face->z = 0.0f;
        face->w = 1.0f;
        normal.x = unit_b.x;
        normal.y = unit_b.y;
        normal.z = unit_b.z;
        normal.w = 0.0f;
        ld_ext((float(*)[4])face);
        ftrv((float *)&normal, (float *)&normal);
        if (normal.y == 0.0f) {
            flags &= mask;
            tri->size[0] = 0.0f;
        } else
            tri->scale = 1.0f / normal.y;
        x = -normal.x;
        normal.x = normal.y;
        normal.y = x;
        normal.z = 0.0f;
        normal.w = 0.0f;
        math_mtx_copy_transpose_rot(&inv, (Mat *)face);
        ld_ext(inv.m);
        ftrv((float *)&normal, (float *)&normal);
        face->xx = normal.x;
        face->xy = normal.y;
        face->xz = normal.z;
        tri->area = tri->size[0] * tri->size[1];
    next:
        tri++;
        edge_a = edge_b;
        edge_b = edge_c;
        unit_a = unit_b;
        unit_b = unit_c;
    }
    return flags;
}

/* Stores the corners of the two faces, then sets them up. */
int collide_store_face_pair(Face *tri, Vec4 *corner_a, Vec4 *corner_b, Vec4 *corner_c)
{
    Face *face = tri + 1;

    tri->p[0].x = corner_a->x;
    tri->p[0].y = corner_a->y;
    tri->p[0].z = corner_a->z;
    tri->p[1].x = face->p[0].x = corner_b->x;
    tri->p[1].y = face->p[0].y = corner_b->y;
    tri->p[1].z = face->p[0].z = corner_b->z;
    face->p[1].x = corner_c->x;
    face->p[1].y = corner_c->y;
    face->p[1].z = corner_c->z;
    return collide_setup_face_pair(tri, corner_a, corner_b, corner_c);
}

/* Whether any of `n` edges crosses a face. */
int collide_edges_face(Face *tri, Vec4 *start, Vec4 *end, int n)
{
    Vec4 p, q;
    float *size;
    float size_y, scale;
    register float size_x, area;
    float share, x, y;
    int s, k;

    size_x = *(size = tri->size);
    if (size_x == 0.0f || (size_y = size[1]) == 0.0f)
        return 0;
    if ((scale = tri->scale) == 0.0f)
        return 0;
    /* The original keeps these three in memory; taking their addresses does that. */
    {
        float *u = &size_y, *v = &scale, **w = &size;
    }
    ld_ext((float(*)[4])tri);
    area = tri->area;
    while (n-- > 0) {
        ftrv((float *)start, (float *)&p);
        ftrv((float *)end, (float *)&q);
        s = p.z < 0.0f;
        k = q.z < 0.0f;
        if (p.z == q.z)
            goto next;
        if (!(s ^ k))
            goto next;
        share = p.z / (p.z - q.z);
        x = (p.x + share * (q.x - p.x)) * scale;
        y = (p.y + share * (q.y - p.y)) * scale;
        if (x < 0.0f || y < 0.0f)
            goto next;
        if (x > size_x)
            goto next;
        if (y > size_y)
            goto next;
        if (x * size_y + y * size_x > area)
            goto next;
        return 1;
    next:
        start++;
        end++;
    }
    return 0;
}

/* Sets up the faces of a quad, nudged along its motion when it is degenerate. */
int collide_setup_swept_quad(Face *tri, Edge *edge, Bone *move)
{
    Vec4 side_a, side_b, diagonal;
    Vec4 *nudged;
    Vec3 *origin = &edge[0][1];
    float origin_x = origin->x;
    register float origin_y = origin->y;
    register float origin_z = origin->z;
    float x, y, z;

    side_a.x = edge[0][0].x - origin_x;
    side_a.y = edge[0][0].y - origin_y;
    side_a.z = edge[0][0].z - origin_z;
    side_b.x = edge[1][0].x - origin_x;
    side_b.y = edge[1][0].y - origin_y;
    side_b.z = edge[1][0].z - origin_z;
    diagonal.x = edge[1][1].x - origin_x;
    diagonal.y = edge[1][1].y - origin_y;
    diagonal.z = edge[1][1].z - origin_z;
    side_a.w = side_b.w = diagonal.w = 0.0f;
    if (!collide_store_face_pair(tri, &side_a, &side_b, &diagonal)) {
        nudged = (g_system_game_frame & 1) ? &side_b : &side_a;
        x = move->y.x;
        y = move->y.y;
        z = move->y.z;
        nudged->x = x * SWEEP_NUDGE + nudged->x;
        nudged->y = y * SWEEP_NUDGE + nudged->y;
        nudged->z = z * SWEEP_NUDGE + nudged->z;
        if (!collide_store_face_pair(tri, &side_a, &side_b, &diagonal))
            return 0;
    }
    return 1;
}

/* Whether an edge of a quad crosses either face; (x, y, z) is their origin. */
int collide_quad_edges_faces(Face *tri, Edge *edge, float x, float y, float z)
{
    Vec4 starts[5], ends[5];
    int hit;

    starts[4].x = starts[2].x = starts[0].x = edge[0][0].x - x;
    starts[4].y = starts[2].y = starts[0].y = edge[0][0].y - y;
    starts[4].z = starts[2].z = starts[0].z = edge[0][0].z - z;
    starts[3].x = ends[0].x = edge[0][1].x - x;
    starts[3].y = ends[0].y = edge[0][1].y - y;
    starts[3].z = ends[0].z = edge[0][1].z - z;
    ends[2].x = starts[1].x = edge[1][0].x - x;
    ends[2].y = starts[1].y = edge[1][0].y - y;
    ends[2].z = starts[1].z = edge[1][0].z - z;
    ends[4].x = ends[3].x = ends[1].x = edge[1][1].x - x;
    ends[4].y = ends[3].y = ends[1].y = edge[1][1].y - y;
    ends[4].z = ends[3].z = ends[1].z = edge[1][1].z - z;
    starts[0].w = starts[1].w = starts[2].w = starts[3].w = starts[4].w = 0.0f;
    ends[0].w = ends[1].w = ends[2].w = ends[3].w = ends[4].w = 0.0f;
    hit = collide_edges_face(tri, starts, ends, 5);
    if (hit)
        return 1;
    return collide_edges_face(tri + 1, starts, ends, 5);
}

/* Marks which hit balls and hit quads of two sides touch each other. */
void hitbox_test_attack_pairs(Slot *slots_a, Slot *slots_b, int mask_a, int mask_b)
{
    Slot *slot_a;
    unsigned bit;
    int i;
    int left_a;
    register float x;
    unsigned hit;
    Slot *slot_b;
    float power_a;
    int j;
    unsigned bit2;
    Ball *ball_b;
    int left_b;
    Wall *wall_b;
    float depth;
    Slot *attacker;
    unsigned wall_bit;
    int pass;
    int i2;
    Ball *ball_a;
    Slot *walls_b;
    int walls_left;
    Wall *wall_a;
    register float y;
    Slot *target;
    int j2;
    unsigned target_bit;
    int balls_left;
    register unsigned hit2;
    Face tri[2];
    Ball *ball;
    Slot *swap_slots;
    int swap_mask;
    float power;
    register float z;
    Vec4 offset;
    slot_a = slots_a;
    if (mask_a & BODY_SHAPE_BITS) {
        for (bit = 1, i = 0; i < BODY_SHAPES; i++, slot_a++, bit <<= 1) {
            if (0)
                bit++; /* SHC regalloc barrier */
            if (!(mask_a & bit) || !slot_a->list)
                continue;
            left_a = slot_a->list->count;
            ball_a = slot_a->list->u.balls;
            if (0)
                ball_a++; /* SHC regalloc barrier */
            hit = 0;
            for (; left_a > 0; left_a--, ball_a++) {
                power_a = *ball_a->power;
                if (0)
                    i++; /* SHC regalloc barrier */
                for (bit2 = 1, slot_b = slots_b, j = 0; j < BODY_SHAPES;
                     j++, slot_b++, bit2 <<= 1) {
                    if (!(mask_b & bit2) || (hit & bit2) || !slot_b->list)
                        continue;
                    ball_b = slot_b->list->u.balls;
                    left_b = slot_b->list->count;
                    for (; left_b > 0; left_b--, ball_b++) {
                        depth = collide_ball_ball_depth(&ball_a->pos, &ball_b->pos, ball_a->r,
                                                        ball_b->r);
                        if (depth > 0.0f) {
                            hit |= bit2;
                            slot_a->hits |= bit2;
                            slot_b->hits |= bit;
                            power = *ball_b->power;
                            if (power > power_a)
                                power = power_a;
                            depth *= power;
                            if (depth > g_collision_work.power)
                                g_collision_work.power = depth;
                        }
                    }
                }
            }
        }
    }
    attacker = slots_a + BODY_SHAPES;
    wall_bit = FIRST_WALL_BIT;
    for (pass = 0; pass <= 1; pass++) {
        for (i2 = BODY_SHAPES, walls_b = slots_b + BODY_SHAPES; i2 < FIRST_CLASH_SHAPE;
             i2++, attacker++, wall_bit <<= 1) {
            if (!(mask_a & wall_bit) || !attacker->list)
                continue;
            walls_left = attacker->list->count;
            wall_a = attacker->list->u.walls;
            hit2 = 0;
            for (; walls_left > 0; walls_left--, wall_a++) {
                if (!collide_setup_swept_quad(tri, wall_a->edge, attacker->list->move))
                    continue;
                x = wall_a->edge[0][1].x;
                y = wall_a->edge[0][1].y;
                z = wall_a->edge[0][1].z;
                if (0)
                    hit2++; /* SHC regalloc barrier */
                if (mask_b & BODY_SHAPE_BITS) {
                    for (target = slots_b, j2 = 0, target_bit = 1; j2 < BODY_SHAPES;
                         j2++, target_bit <<= 1, target++) {
                        if ((hit2 & target_bit) || !(mask_b & target_bit) || !target->list)
                            continue;
                        balls_left = target->list->count;
                        ball = target->list->u.balls;
                        for (; balls_left > 0; balls_left--, ball++) {
                            offset.x = ball->pos.x - x;
                            offset.y = ball->pos.y - y;
                            offset.z = ball->pos.z - z;
                            offset.w = 0.0f;
                            if (collide_ball_faces(tri, (Vec3 *)&offset, ball->r) != 0) {
                                hit2 |= target_bit;
                                attacker->hits |= target_bit;
                                target->hits |= wall_bit;
                                break;
                            }
                        }
                    }
                }
                for (target = walls_b, target_bit = FIRST_WALL_BIT, j2 = BODY_SHAPES;
                     j2 < FIRST_CLASH_SHAPE; j2++, target++, target_bit <<= 1) {
                    if (!(mask_b & target_bit) || !target->list)
                        continue;
                    if ((attacker->hits & target_bit) || (target->hits & wall_bit))
                        continue;
                    balls_left = target->list->count;
                    wall_b = target->list->u.walls;
                    for (; balls_left > 0; balls_left--, wall_b++) {
                        if (collide_quad_edges_faces(tri, wall_b->edge, x, y, z) != 0) {
                            attacker->hits |= target_bit;
                            target->hits |= wall_bit;
                            break;
                        }
                    }
                }
            }
        }
        if (pass == 0) {
            wall_bit = FIRST_WALL_BIT;
            attacker = walls_b;
            swap_slots = slots_a;
            slots_a = slots_b;
            slots_b = swap_slots;
            swap_mask = mask_a;
            mask_a = mask_b;
            mask_b = swap_mask;
        }
    }
}

/* The same for the two quads that only meet each other. */
void hitbox_test_weapon_clash(Slot *first, Slot *second)
{
    int other_bit;
    Face tri[2];
    register Slot *slot;
    register int bit;
    int pass;
    slot = &first[23];
    bit = FIRST_CLASH_BIT;
    for (pass = 0; pass <= 1; pass++) {
        Slot *other_slots;
        int i;
        for (i = FIRST_CLASH_SHAPE, other_slots = second + i; i < SHAPE_SLOTS;
             i++, slot++, bit <<= 1) {
            Wall *wall;
            int left;
            if (!slot->list)
                continue;
            left = slot->list->count;
            wall = slot->list->u.walls;
            for (; left > 0; left--, wall++) {
                int j;
                Slot *other;
                register float z;
                register float y;
                register float x;
                Vec3 *origin;
                if (!collide_setup_swept_quad(tri, wall->edge, slot->list->move))
                    continue;
                origin = &wall->edge[0][1];
                x = origin->x;
                y = origin->y;
                z = origin->z;
                for (other = other_slots, other_bit = FIRST_CLASH_BIT, j = FIRST_CLASH_SHAPE;
                     j < SHAPE_SLOTS; j++, other++, other_bit <<= 1) {
                    int other_left;
                    Wall *other_wall;
                    if (!other->list || (slot->hits & other_bit) || (other->hits & bit))
                        continue;
                    other_left = other->list->count;
                    other_wall = other->list->u.walls;
                    for (; other_left > 0; other_left--, other_wall++) {
                        if (collide_quad_edges_faces(tri, other_wall->edge, x, y, z) != 0) {
                            slot->hits |= other_bit;
                            other->hits |= bit;
                            break;
                        }
                    }
                }
            }
        }

        if (pass == 0) {
            Slot *swap;
            bit = FIRST_CLASH_BIT;
            slot = other_slots;
            swap = first;
            first = second;
            second = swap;
        }
    }
}

void hitbox_update_and_test_all(void)
{
    Actor *actor_1 = &g_fighters[0];
    Actor *actor_2 = &g_fighters[1];
    int attacks_1;
    int attacks_2;
    g_hitbox_best_distance = FARTHEST;
    hitbox_update_world_shapes(0, actor_1->pose_matrices, actor_1->attack, actor_1->node_flag_bits,
                               0);
    hitbox_update_world_shapes(1, actor_2->pose_matrices, actor_2->attack, actor_2->node_flag_bits,
                               0);
    attacks_1 = actor_1->attack_mask;
    if (attacks_1 && (!(attacks_1 & 2)))
        hitbox_test_attack_pairs(actor_1->attack, actor_2->attack, attacks_1, actor_2->target_mask);
    attacks_2 = actor_2->attack_mask;
    if (attacks_2 && (!(attacks_2 & 2)))
        hitbox_test_attack_pairs(actor_2->attack, actor_1->attack, attacks_2, actor_1->target_mask);
    hitbox_test_weapon_clash(actor_1->attack, actor_2->attack);
    g_hitbox_best_distance = -1.0f;
    hitbox_update_world_shapes(2, actor_1->pose_matrices, actor_1->body, 0, 0);
    hitbox_update_world_shapes(SHAPES_BODY_2P, actor_2->pose_matrices, actor_2->body, 0, 0);
    if (!((attacks_1 | attacks_2) & 2))
        hitbox_test_attack_pairs(actor_1->body, actor_2->body, actor_1->body_mask,
                                 actor_2->body_mask);
}

typedef struct {
    int a, b;
} Pair;
typedef struct {
    int a;
} One;
extern int k_ring_check_bones[];
extern float g_fighter_axis_angle, g_ring_edge_margin;
extern int g_match_rule;
extern Pair g_system_paused;
extern float math_atan2_turns(float x, float y);
extern float math_floor(float x);
extern void math_vec3_store_normalized(Vec4 *out, float x, float y, float z);
int ring_check_fighter_bones(Actor *a, int mode, int *bone);

#define MOVE(a, x, z) model_translate_all((Model *)(a), x, 0.0f, z)
#define PLACE(a, r)                                                                \
    if (a->ring_edge_mode > 0) {                                                   \
        a->unk_0008 = r.wall = ring_check_fighter_bones(a, 1, k_ring_check_bones); \
    } else if (a->ring_edge_mode == 0) {                                           \
        r.wall = 0;                                                                \
        a->unk_0008 = ring_check_fighter_bones(a, 0, k_ring_check_bones);          \
    } else {                                                                       \
        a->unk_0008 = r.wall = 1;                                                  \
        ring_check_fighter_bones(a, -1, k_ring_check_bones);                       \
    }

/* A fighter that is already pushed keeps its direction while that is within a sixteenth of a turn of straight away. */
#define PUSH_KEEP_LOW 0.4375f
#define PUSH_KEEP_HIGH 0.5625f
#define BOTH_FIGHTERS 3
#define PUSH_COUNT_WRAP 16
#define RING_EDGE_MARGIN 0.05f

/* Keeps the two characters apart and inside the ring. */
int fighter_resolve_push_out(int mode)
{
    float turn;
    float sine;
    register Bone *root_1;
    float cosine;
    float top_2;
    float move_cosine;
    register float power_2;
    register float power_1;
    register Reach *reach_1;
    register Reach *reach_2;
    register float hit_depth;
    register Actor *f;
    register float delta_x;
    float delta_z;
    register Actor *second;
    register float share;
    int move;
    float move_sine;
    register float grow;
    float reach;
    float rest;
    register Actor *first;
    float bottom_1;
    volatile int mode_2;
    register float other_share;
    volatile int mode_1;
    register int i;
    float bottom_2;
    register Reach *own;
    register float dist;
    float top_1;
    register float x;
    register float z;
    register float half;
    Bone *root_2;
    float far;
    if (0)
        mode++;
    if (0)
        mode++; /* SHC regalloc barrier */

    first = &g_fighters[0];
    second = &g_fighters[1];
    reach_1 = g_collision_work.reach;
    reach_2 = reach_1 + 1;
    first->push_x = first->push_z = 0.0f;
    second->push_x = second->push_z = 0.0f;
    g_collision_work.moved = 0;
    turn = g_fighter_axis_angle;
    grow = PUSH_RECOVERY;
    if (first->push_mode == 0) {
        if ((reach_1->power += grow) > 1.0f)
            reach_1->power = 1.0f;
    }
    if (second->push_mode == 0) {
        if ((reach_2->power += grow) > 1.0f)
            reach_2->power = 1.0f;
    }
    if (mode) {
        move = 0;
        if (first->throw_role == SC_THROW_NONE && second->throw_role == SC_THROW_NONE) {
            if (first->push_mode >= 0 && second->push_mode >= 0) {
                root_1 = first->root_matrix;
                root_2 = second->root_matrix;
                delta_x = root_1->t.x - root_2->t.x;
                delta_z = root_1->t.z - root_2->t.z;
                dist = _builtin_sqrtf(delta_x * delta_x + delta_z * delta_z);
                reach = reach_1->radius + reach_2->radius;
                if (reach > dist) {
                    fighter_get_height_span(0, mode_1 = first->push_mode, &top_1, &bottom_1);
                    fighter_get_height_span(1, mode_2 = second->push_mode, &top_2, &bottom_2);
                    if (top_1 > bottom_2 && top_2 > bottom_1) {
                        reach_1->touch = reach_2->touch = 1;
                        dist = reach - dist;
                        power_1 = reach_1->power;
                        power_2 = reach_2->power;
                        if (power_1 != power_2) {
                            if (power_1 > power_2)
                                power_1 = power_2;
                            dist *= power_1;
                        }

                        share = first->push_share;
                        other_share = second->push_share;
                        share = share / (share + other_share);
                        if (reach_1->count != 0 || mode_1 == 1) {
                            rest = reach_1->turn - turn;
                            rest -= math_floor(rest);
                            if (!(rest < PUSH_KEEP_LOW) && !(rest > PUSH_KEEP_HIGH))
                                reach_1->turn = turn;
                            fsca((int)(reach_1->turn * SC_ANGLE_UNITS), &sine, &cosine);
                        } else {
                            reach_1->turn = turn;
                            fsca((int)(turn * SC_ANGLE_UNITS), &sine, &cosine);
                        }
                        share *= dist;
                        rest = dist - share;
                        if (0) {
                            register int hit_depth = reach_1->wall;
                            reach_2->wall = hit_depth;
                        } /* SHC regalloc barrier */
                        x = share;
                        x *= cosine;
                        z = share;
                        z *= sine;
                        if (x != 0.0f || z != 0.0f)
                            MOVE(first, x, z);
                        half = turn + 0.5f;
                        if (reach_2->count != 0 || mode_2 == 1) {
                            dist = reach_2->turn - turn + 0.5f;
                            dist -= math_floor(dist);
                            if (!(dist < PUSH_KEEP_LOW) && !(dist > PUSH_KEEP_HIGH))
                                reach_2->turn = half;
                            fsca((int)(reach_2->turn * SC_ANGLE_UNITS), &sine, &cosine);
                        } else {
                            reach_2->turn = half;
                            fsca((int)((turn + 0.5f) * SC_ANGLE_UNITS), &sine, &cosine);
                        }
                        x = rest;
                        x *= cosine;
                        z = rest;
                        z *= sine;
                        if (x != 0.0f || z != 0.0f)
                            MOVE(second, x, z);
                        move = BOTH_FIGHTERS;
                        g_collision_work.moved = 1;
                    } else {
                        reach_1->touch = reach_2->touch = 0;
                    }
                } else {
                    reach_1->touch = reach_2->touch = 0;
                }
            } else {
                reach_1->touch = reach_2->touch = 0;
            }
            hitbox_update_and_test_all();
            if (first->push_mode == 1)
                reach_1->power = grow;
            if (second->push_mode == 1)
                reach_2->power = grow;
            hit_depth = g_collision_work.power;
            if (hit_depth > 0.0f) {
                share = first->push_share;
                other_share = second->push_share;
                share = share / (share + other_share);
                f = first;
                own = reach_1;
                reach_1->push_x /= 2.0f;
                reach_1->push_z /= 2.0f;
                reach_2->push_x /= 2.0f;
                reach_2->push_z /= 2.0f;
                for (i = 0; i <= 1; own++, i++, f++) {
                    if (own->count == 0)
                        own->turn = turn;

                    fsca((int)(own->turn * SC_ANGLE_UNITS), &move_sine, &move_cosine);
                    far = hit_depth * share;
                    move_sine = move_sine * far;
                    move_cosine = move_cosine * far;
                    own->count = own->touch == 0 ? (own->count + 1) % PUSH_COUNT_WRAP : 1;
                    x = own->push_x += move_cosine;
                    z = own->push_z += move_sine;
                    share = 1.0f - share;
                    turn += 0.5f;
                    if (x != 0.0f || z != 0.0f)
                        MOVE(f, x, z);
                }
                if (0)
                    ; /* SHC regalloc barrier */
                goto place;
            } else {
                if (move & 1)
                    ;
                else {
                    reach_1->count = 0;
                }
                if (0)
                    fighter_get_height_span(0, 0, &top_1, &bottom_1); /* SHC regalloc barrier */
                if (0) {
                    top_1++;
                    bottom_1++;
                    top_2++;
                    bottom_2++;
                } /* SHC regalloc barrier */
                if (0)
                    if (mode_1)
                        ; /* SHC regalloc barrier */
                if (move & 2)
                    ;
                else
                    reach_2->count = 0;
                if (0)
                    fighter_get_height_span(0, 0, &top_2, &bottom_2); /* SHC regalloc barrier */
                goto still;
            }
        }
        hitbox_update_and_test_all();
    }
    if (!g_system_paused.a)
        reach_1->touch = reach_2->touch = reach_2->count = reach_1->count = 0;
still:
    reach_1->push_x = 0.0f;
    reach_1->push_z = 0.0f;
    reach_2->push_x = 0.0f;
    reach_2->push_z = 0.0f;
    hit_depth = 0.0f;
place:
    PLACE(first, g_collision_work.reach[0])
    PLACE(second, g_collision_work.reach[1])
    reach_1->x = first->root_matrix->t.x;
    reach_1->z = first->root_matrix->t.z;
    reach_2->x = first->root_matrix->t.x;
    reach_2->z = first->root_matrix->t.z;
    return mode ? (int)hit_depth : 0;
}

float ring_get_relative_angle(float x, float z)
{
    float turn = math_atan2_turns(z, x) + g_collision_work.turn;
    return turn - math_floor(turn);
}

int ring_find_edge_index(float x, float z)
{
    Side *s = g_collision_work.sides;
    int n = g_collision_work.count;
    int i;
    float unused_x, turn;
    turn = z;
    unused_x = x;
    turn = math_atan2_turns(turn, unused_x) + g_collision_work.turn;
    unused_x = turn - math_floor(turn);
    i = 0;
    while (n > 0) {
        unused_x -= s->span;
        if (!(unused_x > 0.0f))
            break;
        n--;
        s++;
        i++;
    }
    return i;
}

float math_triangle_area_2d(float x1, float y1, float x2, float y2, float x3, float y3)
{
    return x1 * (y2 - y3) + x2 * (y3 - y1) + x3 * (y1 - y2);
}

/* Keeps a point of a fighter on the right side of the ring's edge. Mode 0 only tells whether the point is outside. A
 * positive mode pushes the fighter back in, along its own movement as far as possible, and takes the opponent along
 * during a throw. A negative mode pushes the other way, off the ring. Tries at most two edges, for corners. */
int ring_push_actor_inside(Actor *actor, int mode, float x, float z, float from_x, float from_z)
{
    Side *last = 0;
    int i = 0;
    int hit;
    float zero = 0.0f;
    do {
        Side *edge;
        float depth;
        edge = &g_collision_work.sides[ring_find_edge_index(x, z)];
        if (last == edge)
            break;
        depth = math_triangle_area_2d(edge->x0, edge->z0, edge->x1, edge->z1, x, z);
        last = edge;
        if (mode < 0) {
            if (mode >= 0)
                break;
            if (!(depth < 0.0f))
                break;
        }
        if (mode == 0) {
            if (0) {
                int q = actor->side;
                actor->side = q;
            } /* SHC regalloc barrier */
            if (!(depth > 0.0f))
                break;
            return 1;
        }
        if (mode > 0) {
            float ease, move_x, move_z, e;
            Vec4 push, toward;
            ease = g_collision_work.hold[actor->side] >= 0 ? 1.0f : 0.5f;
            depth = depth * edge->scale + RING_EDGE_MARGIN;
            if (!(depth > 0.0f))
                break;
            push.x = move_x = edge->nx * depth;
            push.z = move_z = edge->nz * depth;
            depth = depth * depth;
            push.y = push.w = 0.0f;
            math_vec3_store_normalized(&toward, from_x - x, 0.0f, from_z - z);
            toward.w = 0.0f;
            {
                float along = fipr((float *)&push, (float *)&toward);
                if (along != 0.0f) {
                    depth /= along;
                    toward.x *= depth;
                    toward.z *= depth;
                    move_x = toward.x + ease * (push.x - toward.x);
                    move_z = toward.z + ease * (push.z - toward.z);
                }
            }
            if (move_x == 0.0f && move_z == 0.0f)
                break;
            actor->push_x = move_x;
            actor->push_z = move_z;
            MOVE(actor, move_x, move_z);
            x += move_x;
            z += move_z;
            hit = 1;
            if (g_collision_work.moved != 0 || (g_fighters[0].throw_role != SC_THROW_NONE &&
                                                g_fighters[1].throw_role != SC_THROW_NONE)) {
                {
                    Actor *other = actor->opponent;
                    other->push_x = move_x;
                    other->push_z = move_z;
                    MOVE(other, move_x, move_z);
                };
            }
        } else {
            float move_x, move_z;
            depth = depth * edge->scale + -RING_EDGE_MARGIN;
            if (depth > 0.0f)
                depth = -depth;
            if (0)
                i -= 1; /* SHC regalloc barrier */
            move_x = edge->nx * depth;
            move_z = edge->nz * depth;
            if (move_x == 0.0f && move_z == 0.0f)
                break;
            actor->push_x = move_x;
            actor->push_z = move_z;
            MOVE(actor, move_x, move_z);
            x += move_x;
            z += move_z;
            hit = 1;
        }
    } while (++i <= 1);
    return hit;
}

#define CC(i, x, z) ring_edge_distance_at(x, z, i)
float ring_edge_distance_at(float x, float z, int i)
{
    Side *s = &g_collision_work.sides[i];
    return math_triangle_area_2d(s->x0, s->z0, s->x1, s->z1, x, z) * s->scale;
}

float ring_edge_distance(float x, float z)
{
    return CC(ring_find_edge_index(x, z), x, z);
}

typedef struct {
    int bone;
    float dist;
} Near;

/* How far a foot may pass the edge of the ring. An attack with that leg gives it a hold of a few frames. */
#define ATTACK_FOOT_PUSH 0.125f
#define ATTACK_FOOT_HOLD 4
#define FOOT_PUSH_RECOVERY 0.25f
#define BONE_OUTSIDE_RADIUS 0.512f
#define FOOT_ON_FLOOR_HEIGHT 0.1f
#define EDGE_FOUND_MARGIN (-0.05f)

/* Finds the bones past the ring's edge and pushes the character back in. */
int ring_check_fighter_bones(Actor *actor, int mode, int *bone)
{
    Bone *bones;
    Hit *hit;
    unsigned mask;
    int found;
    int i;
    int edge;
    int next_edge;
    int count;
    Side *side;
    float edge_dist;
    float next_edge_dist;
    float x;
    float root_x;
    float root_z;
    float z;
    float turn;
    float dist;
    int j;
    Bone *prev;
    Bone *body;
    float body_x;
    float keep;
    float body_z;
    Near near[32];


    bones = actor->pose_matrices;
    hit = actor->hits;
    mask = 0;
    found = -1;


    if (actor->attack_mask & SC_HIT_SHAPES_FOOT_1) {
        g_collision_work.push[actor->side][0] = ATTACK_FOOT_PUSH;
        g_collision_work.hold[actor->side] = ATTACK_FOOT_HOLD;
    } else {
        if ((g_collision_work.push[actor->side][0] += FOOT_PUSH_RECOVERY) > actor->recovery_ramp)
            g_collision_work.push[actor->side][0] = actor->recovery_ramp;
        if (--g_collision_work.hold[actor->side] < 0)
            g_collision_work.hold[actor->side] = 0;
    }
    if (actor->attack_mask & SC_HIT_SHAPES_FOOT_2) {
        g_collision_work.push[actor->side][1] = ATTACK_FOOT_PUSH;
        g_collision_work.hold[actor->side] = ATTACK_FOOT_HOLD;
    } else {
        if ((g_collision_work.push[actor->side][1] += FOOT_PUSH_RECOVERY) > actor->recovery_ramp)
            g_collision_work.push[actor->side][1] = actor->recovery_ramp;
        if (--g_collision_work.hold[actor->side] < 0)
            g_collision_work.hold[actor->side] = 0;
    }
    while ((i = *bone++) >= 0) {
        if (0) {
            i++;
            i++;
        } /* SHC regalloc barrier */
        if (0) {
            hit++;
            hit++;
            hit++;
            hit++;
        } /* SHC regalloc barrier */
        if (0) {
            mask++;
            mask++;
            mask++;
            mask++;
        } /* SHC regalloc barrier */
        if (0) {
            near[0].bone = near[1].bone;
            near[0].bone = near[1].bone;
            near[0].bone = near[1].bone;
            near[0].bone = near[1].bone;
        } /* SHC regalloc barrier */
        x = bones[i].t.x;
        z = bones[i].t.z;
        if (x > BONE_OUTSIDE_RADIUS || x < -BONE_OUTSIDE_RADIUS || z > BONE_OUTSIDE_RADIUS ||
            z < -BONE_OUTSIDE_RADIUS) {
            /* SHC regalloc barrier */
            hit->side = edge = ring_find_edge_index(x, z);
            while (0)
                ;
            side = &g_collision_work.sides[edge];
            while (0)
                ; /* SHC regalloc barrier */
            hit->area = dist = math_triangle_area_2d(side->x0, side->z0, side->x1, side->z1, x, z);
            hit->angle = side->angle;
            hit->dist = dist * side->scale;
            if (mode < 0) {
                if (!(bones[i].t.y < -FOOT_ON_FLOOR_HEIGHT))
                    dist = 0.0f;
                else
                    dist = -dist;
            } else {
                if (bones[i].t.y > FOOT_ON_FLOOR_HEIGHT) {
                    if ((i == SC_NODE_FOOT_1 && (actor->attack_mask & SC_HIT_SHAPES_FOOT_1)) ||
                        (i == SC_NODE_FOOT_2 && (actor->attack_mask & SC_HIT_SHAPES_FOOT_2))) {
                        if (hit->dist > EDGE_FOUND_MARGIN)
                            found = i;
                        goto next;
                    }
                }
            }
            if (!(mask & (1 << edge))) {
                mask |= 1 << edge;
                {
                    int k = edge;
                    near[k].bone = i;
                    near[k].dist = dist;
                }
            } else if (dist > near[edge].dist) {
                {
                    int k = edge;
                    near[k].bone = i;
                    near[k].dist = dist;
                }
            }
            if (hit->dist > EDGE_FOUND_MARGIN)
                found = i;
        }
    next:
        hit++;
    }
    if (mode != 0 && found >= 0) {
        prev = actor->last_pose_matrices;
        j = 0;
        body = &bones[1];
        for (; mask; j++, mask >>= 1) {
            if (mask & 1) {
                i = near[j].bone;
                x = bones[i].t.x;
                z = bones[i].t.z;
                if (i != 1) {
                    body_x = body->t.x;
                    body_z = body->t.z;
                    keep = g_collision_work.push[actor->side][i != SC_NODE_FOOT_1];
                    if (0) {
                        body_x++;
                        body_x++;
                        body_z++;
                        keep++;
                    } /* SHC regalloc barrier */
                    x = body_x + keep * (x - body_x);
                    z = body_z + keep * (z - body_z);
                }
                ring_push_actor_inside(actor, mode, x, z, prev[i].t.x, prev[i].t.z);
            }
        }
        found = mode < 0 ? 1 : -1;
    }
    root_x = actor->root_matrix->t.x;
    root_z = actor->root_matrix->t.z;
    if (0)
        root_z++; /* SHC regalloc barrier */
    edge = ring_find_edge_index(root_x, root_z);
    edge_dist = ring_edge_distance_at(root_x, root_z, edge);

    turn = ring_get_relative_angle(root_x, root_z) - g_collision_work.turn;
    count = g_collision_work.count;
    side = &g_collision_work.sides[edge];
    if (side->half - turn < side->span / 2.0f) {
        next_edge = edge + 1;
        if (next_edge >= count)
            next_edge = 0;
    } else {
        next_edge = edge - 1;
        if (next_edge < 0)
            next_edge = count - 1;
    }

    next_edge_dist = ring_edge_distance_at(root_x, root_z, next_edge);
    if (0)
        actor->edge_distance = turn; /* SHC regalloc barrier */
    if ((edge_dist < 0.0f && next_edge_dist < 0.0f) ||
        (!(edge_dist < 0.0f) && !(next_edge_dist < 0.0f))) {
        if (next_edge_dist > edge_dist) {
            edge_dist = next_edge_dist;
            edge = next_edge;
        }
    }
    actor->edge_distance = -edge_dist;
    actor->edge_angle = g_collision_work.sides[edge].angle;
    return found >= 0;
}

int ring_is_outside(float x, float z)
{
    Side *s = &g_collision_work.sides[ring_find_edge_index(x, z)];
    float area = math_triangle_area_2d(s->x0, s->z0, s->x1, s->z1, x, z);
    return area > 0.0f;
}

int ring_is_outside_stage(float x, float z)
{
    int i;
    float distance;
    switch (g_match_rule) {
    default:
        return ring_is_outside(x, z);
    case SC_RULE_MISSION:
        distance = ring_edge_distance(x, z);
        return distance > -g_ring_edge_margin;
    }
}

int ring_find_crossed_edge(float x, float z)
{
    int i;
    Side *s;
    float area;
    s = &g_collision_work.sides[i = ring_find_edge_index(x, z)];
    area = math_triangle_area_2d(s->x0, s->z0, s->x1, s->z1, x, z);
    if (area > 0.0f)
        return i;
    return -1;
}


Side *ring_get_edges(void)
{
    return g_collision_work.sides;
}
