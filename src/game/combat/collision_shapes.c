/* @unit 8c04dc00-8c050840 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { float x, y, z; } Vec;
typedef struct { float unk_00[12]; Vec pos; float unk_3C; } Matrix;
typedef struct { float unk_00[4]; Vec pos; float unk_1C; } Sphere;
typedef struct { float unk_00[6]; Vec a, b, c, d; } Quad;
typedef struct { signed char type; char unk_01; unsigned short count; int unk_04; } Shapes;
typedef struct { int unk_00; Shapes *shapes; } Node;
typedef struct {
    char unk_0000[12];
    Node nodes1[25];
    Node nodes2[23];
    char unk_018C[23584];
    Matrix *matrices;
    char unk_5DB0[6924];
    Vec pos;
    float unk_78C8;
    Vec pos2;
} Model;

#define SHIFT(v) (v).x += x; (v).y += y; (v).z += z

#define SHIFT_NODES(list, total) { \
    Node *node = list; \
    int i; \
    for (i = 0; i < total; i++, node++) { \
        Shapes *s = node->shapes; \
        int n; \
        if (!s) continue; \
        n = s->count; \
        switch (s->type) { \
        case 0: { \
            Sphere *p = (Sphere *)(s + 1); \
            for (; n > 0; n--, p++) { SHIFT(p->pos); } \
            break; } \
        case 1: { \
            Quad *q = (Quad *)(s + 1); \
            for (; n > 0; n--, q++) { SHIFT(q->a); SHIFT(q->b); SHIFT(q->c); SHIFT(q->d); } \
            break; } \
        } \
    } \
}

/* Moves a character, with its bone matrices and collision shapes, by x, y, z. */
void model_translate_all(Model *m, float x, float y, float z)
{
    Matrix *t = m->matrices;
    unsigned k;

    SHIFT(m->pos);
    SHIFT(m->pos2);
    for (k = 0; k < 106; k++, t++) { SHIFT(t->pos); }
    SHIFT_NODES(m->nodes2, 23)
    SHIFT_NODES(m->nodes1, 25)
}

typedef struct { Vec4 x, y, z, t; } Bone;
/* A hit ball and a hit quad: two triangles over four corners. */
typedef struct { Vec3 local; float r; Vec3 pos; float *power; } Ball;
typedef Vec3 Edge[2];
typedef struct { Edge local, edge[2]; } Wall;
typedef struct { signed char type, bone; unsigned short count; Bone *move; union { char recs[4]; Ball balls[1]; Wall walls[1]; } u; } List;
typedef struct { int hits; List *list; } Slot;
/* A bone against the ring's edge. */
typedef struct { int side; float angle, area, dist; } Hit;
typedef struct Actor {
    float mass;
    int unk_0004, unk_0008;
    Slot attack[25];
    Slot body[50];
    int body_mask, attack_mask, target_mask, unk_0270, unk_0274;
    float body_top, body_bottom;
    float edge, edge_angle;
    float push_x, push_z;
    float max_push;
    Hit hits[1];
    char unk_02A4[0x5968];
    int no;
    char unk_5C10[0x118];
    int character;
    char unk_5D2C[0xc];
    struct Actor *foe;
    char unk_5D3C[0x70];
    Bone *bones;
    Bone *body_bone, *prev;
    char unk_5DB8[0x1ec4];
    int unk_7C7C;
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
typedef struct { float x0, z0, x1, z1, span, half, scale, nx, nz, angle; } Side;

extern Actor g_fighters[2];
typedef struct { Reach reach[2]; int moved, unk_6C; float power; int hold[2]; Side *sides; int count; float turn; float push[2][2]; } Work;
extern Work g_collision_work;
extern int g_system_game_frame;

#define COPY(d, s) (d).x = (s).x; (d).y = (s).y; (d).z = (s).z
#define TIP(d, m) (d).x = (m).t.x + (m).x.x * 85.0f / 1000.0f; (d).y = (m).t.y + 85.0f * (m).x.y / 1000.0f; (d).z = (m).t.z + 85.0f * (m).x.z / 1000.0f

/* Places an actor's hit shapes on its bones, once a frame unless forced. */
void hitbox_update_world_shapes(int id, Bone *bones, Slot *slots, unsigned flags, int force)
{
    int side = id & 1;
    int frame = g_system_game_frame;
    int kind = id >> 1;
    int state = g_fighters[side].character;
    Slot *base = slots;
    int last = -1;
    int two = 2;
    Reach *reach;
    List *list;
    Ball *ball;
    Wall *wall;
    float hi, lo, y;
    int i, n;
    Vec4 v, u;

    if (0 == force && frame == g_collision_work.reach[side].seen[kind]) return;
    reach = &g_collision_work.reach[side];
    reach->seen[kind] = frame;
    frame = frame & 1;
    hi = -1.0f;
    lo = 32767.0f;
    if (!kind && state == 11) {
        slots[19].list->count = 0;
        flags >>= 28;
        switch (flags) {
        case 0:
        case 1:
            slots[21].list->bone = 104;
            slots[21].list->count = two;
            slots[21].list->u.walls[0].local[0].x = 0.085f;
            slots[21].list->u.walls[0].local[0].y = -0.1f;
            slots[21].list->u.walls[0].local[0].z = -0.1f;
            slots[21].list->u.walls[0].local[1].x = 0.085f;
            slots[21].list->u.walls[0].local[1].y = 0.1f;
            slots[21].list->u.walls[0].local[1].z = 0.1f;
            slots[21].list->u.walls[1].local[0].x = 0.085f;
            slots[21].list->u.walls[1].local[0].y = 0.1f;
            slots[21].list->u.walls[1].local[0].z = -0.1f;
            slots[21].list->u.walls[1].local[1].x = 0.085f;
            if (0) flags++; /* SHC regalloc barrier */
            slots[21].list->u.walls[1].local[1].y = -0.1f;
            slots[21].list->u.walls[1].local[1].z = 0.1f;
            if (0) bones++; /* SHC regalloc barrier */
            break;
        default:
            slots[21].list->count = 0;
        }
    }
    for (i = 25; i > 0; i--, slots++) {
        slots->hits = 0;
        if (!(list = slots->list)) continue;
        if ((n = list->count) <= 0) continue;
        list->move = &bones[list->bone];
        if (last != list->bone) {
            last = list->bone;
            ld_ext((float (*)[4])list->move);
        }
        switch (list->type) {
        case 0:
            ball = (Ball *)list->u.recs;
            for (; n-- > 0; ball++) {
                v.x = ball->local.x;
                v.y = ball->local.y;
                if (0) flags++; /* SHC regalloc barrier */
                v.z = ball->local.z;
                v.w = 1.0f;
                ftrv((float *)&v, (float *)&v);
                ball->pos.x = v.x;
                ball->pos.y = y = v.y;
                ball->pos.z = v.z;
                if (y > hi) hi = y;
                else if (lo > y) lo = y;
            }
            break;
        case 1:
            wall = (Wall *)list->u.recs;
            if (0) bones++; /* SHC regalloc barrier */
            while (n--) {
                v.x = wall->local[0].x;
                v.y = wall->local[0].y;
                v.z = wall->local[0].z;
                v.w = 1.0f;
                ftrv((float *)&v, (float *)&v);
                u.x = wall->local[1].x;
                u.y = wall->local[1].y;
                u.z = wall->local[1].z;
                u.w = 1.0f;
                ftrv((float *)&u, (float *)&u);
                COPY(wall->edge[frame][0], v);
                COPY(wall->edge[frame][1], u);
                wall++;
            }
            break;
        }
    }
    reach->top = hi;
    reach->bottom = lo;
    if (kind) {
        g_fighters[side].body_top = hi;
        g_fighters[side].body_bottom = lo;
    }
    if (kind == 0 && state == 11) {
        Bone *b;

        b = (&g_fighters[side])->bones;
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
            COPY(list->u.walls[0].edge[frame][0], b[96].t);
            COPY(list->u.walls[0].edge[frame][1], b[100].t);
            COPY(list->u.walls[1].edge[frame][0], b[100].t);
            TIP(list->u.walls[1].edge[frame][1], b[104]);
            break;
        case 2:
            list->count = two;
            COPY(list->u.walls[0].edge[frame][0], b[96].t);
            COPY(list->u.walls[0].edge[frame][1], b[98].t);
            COPY(list->u.walls[1].edge[frame][0], b[98].t);
            COPY(list->u.walls[1].edge[frame][1], b[100].t);
            list = slots[2].list;
            list->count = two;
            COPY(list->u.walls[0].edge[frame][0], b[100].t);
            COPY(list->u.walls[0].edge[frame][1], b[102].t);
            COPY(list->u.walls[1].edge[frame][0], b[102].t);
            TIP(list->u.walls[1].edge[frame][1], b[104]);
            if (0) g_system_game_frame++; /* SHC regalloc barrier */
            break;
        }
    }
}

#define sqrt(x) _builtin_sqrtf(x)
typedef struct { float m[4][4]; } Mat;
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
    Reach *r = &g_collision_work.reach[side];
    Actor *a = &g_fighters[side];
    float hi, lo, v;
    switch (kind) {
    case 0:
        hi = r->top;
        lo = -0.01f;
        break;
    case 1:
        hi = r->top;
        lo = a->bones[15].t.y;
        v = a->bones[18].t.y;
        if (lo > v) lo = v;
        if (lo > a->bones[14].t.y) lo = a->bones[14].t.y;
        break;
    case 2:
        hi = a->bones[3].t.y;
        lo = r->bottom;
        break;
    case 3:
        hi = r->top;
        lo = a->bones[14].t.y;
        break;
    }
    if (lo > hi) {
        v = hi;
        hi = lo;
        lo = v;
    }
    *top = hi;
    *bottom = lo;
}

/* Whether two balls touch. */
int collide_ball_ball(Vec3 *a, float ra, Vec3 *b, float rb)
{
    float x, y, z;
    ra += rb;
    rb = -ra;
    x = a->x - b->x;
    if (x > ra || x < rb) return 0;
    x = x * x;
    y = a->y - b->y;
    if (y > ra || y < rb) return 0;
    y = y * y;
    z = a->z - b->z;
    if (z > ra || z < rb) return 0;
    z = z * z;
    rb = rb * rb;
    ra = x + y + z;
    return ra <= rb;
}

/* Whether a ball reaches the origin. */
int collide_ball_origin(Vec3 *a, float ra)
{
    Vec3 zero;

    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    return collide_ball_ball(a, ra, &zero, 0.0f);
}

/* How deep two balls overlap, 0 when they do not touch. */
float collide_ball_ball_depth(Vec3 *a, Vec3 *b, float ra, float rb)
{
    float d, t;

    ra = ra + rb;
    rb = -ra;
    d = a->x - b->x;
    if (d > ra || d < rb)
        return 0.0f;
    d = d * d;
    t = a->y - b->y;
    if (t > ra || t < rb)
        return 0.0f;
    d = d + t * t;
    t = a->z - b->z;
    if (t > ra || t < rb)
        return 0.0f;
    d = d + t * t;
    rb = rb * rb;
    if (d <= rb)
        return ra - sqrt(d);
    return 0.0f;
}

/* Whether a ball touches either of two faces. */
int collide_ball_faces(Face *tri, Vec3 *pos, float r)
{
    int i, k;
    float *s;
    Vec4 v;
    float t, r2, x, y, z;

    r2 = r * r;
    for (i = 1; i >= 0; i--, tri++) {
        s = tri->size;
        if (s[0] == 0.0f || s[1] == 0.0f)
            goto next;
        if (tri->scale == 0.0f)
            goto next;
        ld_ext((float (*)[4])tri);
        ftrv((float *)pos, (float *)&v);
        z = v.z;
        if (z < 0.0f)
            z = -z;
        if (z > r)
            goto next;
        x = v.x * tri->scale;
        y = v.y * tri->scale;
        if (x < 0.0f || x > tri->size[0])
            goto edge;
        if (y < 0.0f || y > tri->size[1])
            goto edge;
        s = tri->size;
        if (x * ((Vec3 *)s)->y + y * ((Vec3 *)s)->x <= tri->area) goto hit;
    edge:
        k = (y < 0.0f) << 1;
        k |= x < 0.0f;
        switch (k) {
        case 0:
            if (math_point_line_dist_sq(&tri->p[0], &tri->p[1], pos, &t) > r2)
                goto next;
            if (t < 0.0f) {
                if (collide_ball_ball(&tri->p[0], r, pos, 0.0f) == 0)
                    goto next;
            } else if (t > 1.0f) {
                if (collide_ball_ball(&tri->p[1], r, pos, 0.0f) == 0)
                    goto next;
            }
            break;
        case 2:
            v.x = v.y = v.z = 0.0f;
            if (math_point_line_dist_sq((Vec3 *)&v, &tri->p[0], pos, &t) > r2)
                goto next;
            if (t < 0.0f) {
                if (collide_ball_origin(pos, r) == 0)
                    goto next;
            } else if (t > 1.0f) {
                if (collide_ball_ball(&tri->p[1], r, pos, 0.0f) == 0)
                    goto next;
            }
            break;
        case 1:
            v.x = v.y = v.z = 0.0f;
            if (math_point_line_dist_sq((Vec3 *)&v, &tri->p[1], pos, &t) > r2)
                goto next;
            if (t < 0.0f) {
                if (collide_ball_origin(pos, r) == 0)
                    goto next;
            } else if (t > 1.0f) {
                if (collide_ball_ball(&tri->p[1], r, pos, 0.0f) == 0)
                    goto next;
            }
            break;
        case 3:
            if (collide_ball_origin(pos, r) == 0)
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
int collide_setup_face_pair(Face *tri, Vec4 *a, Vec4 *b, Vec4 *c)
{
    int flags = 3;
    int i, bit, mask;
    Vec4 v0, v1, v2, n;
    Mat inv;
    Face *t;
    float x;

    if (a->x == 0.0f && a->y == 0.0f && a->z == 0.0f) {
        flags = 2;
        tri->size[0] = 0.0f;
    } else {
        v0 = *a;
        if (!((tri->size[0] = sqrt(math_vec3_normalize(&v0))) > 0.0f))
            flags = 2;
    }
    t = tri + 1;
    if (b->x == 0.0f && b->y == 0.0f && b->z == 0.0f) {
        flags &= ~3;
        tri->size[1] = 0.0f;
        t->size[0] = 0.0f;
    } else {
        v1 = *b;
        if (!((t->size[0] = tri->size[1] = sqrt(math_vec3_normalize(&v1))) > 0.0f))
            flags &= ~3;
    }
    if (c->x == 0.0f && c->y == 0.0f && c->z == 0.0f) {
        flags &= ~2;
        t->size[1] = 0.0f;
    } else {
        v2 = *c;
        if (!((t->size[1] = sqrt(math_vec3_normalize(&v2))) > 0.0f))
            flags &= ~2;
    }
    for (i = 1, bit = 1; i >= 0; i--, bit <<= 1) {
        tri->area = 0.0f;
        t = tri;
        if (!(flags & bit))
            goto next;
        mask = ~bit;
        if (a->x == b->x && a->y == b->y && a->z == b->z) {
            flags &= mask;
            tri->size[0] = 0.0f;
            goto next;
        }
        t->xx = v0.x;
        t->xy = v0.y;
        t->xz = v0.z;
        math_vec3_cross(&n, &v0, &v1);
        if (!(math_vec3_normalize(&n) > 0.0f)) {
            flags &= mask;
            tri->size[0] = 0.0f;
            goto next;
        }
        t->zx = n.x;
        t->zy = n.y;
        t->zz = n.z;
        math_vec3_cross(&n, &v0, &n);
        t->yx = n.x;
        t->yy = n.y;
        t->yz = n.z;
        if (n.x == 0.0f && n.y == 0.0f && n.z == 0.0f) {
            flags &= mask;
            tri->size[0] = 0.0f;
            goto next;
        }
        t->xw = t->yw = t->zw = t->x = t->y = t->z = 0.0f;
        t->w = 1.0f;
        n.x = v1.x;
        n.y = v1.y;
        n.z = v1.z;
        n.w = 0.0f;
        ld_ext((float (*)[4])t);
        ftrv((float *)&n, (float *)&n);
        if (n.y == 0.0f) {
            flags &= mask;
            tri->size[0] = 0.0f;
        } else
            tri->scale = 1.0f / n.y;
        x = -n.x;
        n.x = n.y;
        n.y = x;
        n.z = 0.0f;
        n.w = 0.0f;
        math_mtx_copy_transpose_rot(&inv, (Mat *)t);
        ld_ext(inv.m);
        ftrv((float *)&n, (float *)&n);
        t->xx = n.x;
        t->xy = n.y;
        t->xz = n.z;
        tri->area = tri->size[0] * tri->size[1];
    next:
        tri++;
        a = b;
        b = c;
        v0 = v1;
        v1 = v2;
    }
    return flags;
}

/* Stores the corners of the two faces, then sets them up. */
int collide_store_face_pair(Face *tri, Vec4 *a, Vec4 *b, Vec4 *c)
{
    Face *t = tri + 1;

    tri->p[0].x = a->x;
    tri->p[0].y = a->y;
    tri->p[0].z = a->z;
    tri->p[1].x = t->p[0].x = b->x;
    tri->p[1].y = t->p[0].y = b->y;
    tri->p[1].z = t->p[0].z = b->z;
    t->p[1].x = c->x;
    t->p[1].y = c->y;
    t->p[1].z = c->z;
    return collide_setup_face_pair(tri, a, b, c);
}

/* Whether any of `n` edges crosses a face. */
int collide_edges_face(Face *tri, Vec4 *a, Vec4 *b, int n)
{
    Vec4 p, q;
    float *size;
    float sy, scale;
    register float sx, area;
    float t, x, y;
    int s, k;

    sx = *(size = tri->size);
    if (sx == 0.0f || (sy = size[1]) == 0.0f) return 0;
    if ((scale = tri->scale) == 0.0f) return 0;
    /* The original keeps these three in memory; taking their addresses does that. */
    { float *u = &sy, *v = &scale, **w = &size; }
    ld_ext((float (*)[4])tri);
    area = tri->area;
    while (n-- > 0) {
        ftrv((float *)a, (float *)&p);
        ftrv((float *)b, (float *)&q);
        s = p.z < 0.0f;
        k = q.z < 0.0f;
        if (p.z == q.z) goto next;
        if (!(s ^ k)) goto next;
        t = p.z / (p.z - q.z);
        x = (p.x + t * (q.x - p.x)) * scale;
        y = (p.y + t * (q.y - p.y)) * scale;
        if (x < 0.0f || y < 0.0f) goto next;
        if (x > sx) goto next;
        if (y > sy) goto next;
        if (x * sy + y * sx > area) goto next;
        return 1;
    next:
        a++;
        b++;
    }
    return 0;
}

/* Sets up the faces of a quad, nudged along its motion when it is degenerate. */
int collide_setup_swept_quad(Face *tri, Edge *e, Bone *move)
{
    Vec4 a, b, c;
    Vec4 *v;
    Vec3 *o = &e[0][1];
    float ox = o->x;
    register float oy = o->y;
    register float oz = o->z;
    float x, y, z;

    a.x = e[0][0].x - ox;
    a.y = e[0][0].y - oy;
    a.z = e[0][0].z - oz;
    b.x = e[1][0].x - ox;
    b.y = e[1][0].y - oy;
    b.z = e[1][0].z - oz;
    c.x = e[1][1].x - ox;
    c.y = e[1][1].y - oy;
    c.z = e[1][1].z - oz;
    a.w = b.w = c.w = 0.0f;
    if (!collide_store_face_pair(tri, &a, &b, &c)) {
        v = (g_system_game_frame & 1) ? &b : &a;
        x = move->y.x;
        y = move->y.y;
        z = move->y.z;
        v->x = x * 0.05f + v->x;
        v->y = y * 0.05f + v->y;
        v->z = z * 0.05f + v->z;
        if (!collide_store_face_pair(tri, &a, &b, &c)) return 0;
    }
    return 1;
}

/* Whether an edge of a quad crosses either face; (x, y, z) is their origin. */
int collide_quad_edges_faces(Face *tri, Edge *e, float x, float y, float z)
{
    Vec4 a[5], b[5];
    int r;

    a[4].x = a[2].x = a[0].x = e[0][0].x - x;
    a[4].y = a[2].y = a[0].y = e[0][0].y - y;
    a[4].z = a[2].z = a[0].z = e[0][0].z - z;
    a[3].x = b[0].x = e[0][1].x - x;
    a[3].y = b[0].y = e[0][1].y - y;
    a[3].z = b[0].z = e[0][1].z - z;
    b[2].x = a[1].x = e[1][0].x - x;
    b[2].y = a[1].y = e[1][0].y - y;
    b[2].z = a[1].z = e[1][0].z - z;
    b[4].x = b[3].x = b[1].x = e[1][1].x - x;
    b[4].y = b[3].y = b[1].y = e[1][1].y - y;
    b[4].z = b[3].z = b[1].z = e[1][1].z - z;
    a[0].w = a[1].w = a[2].w = a[3].w = a[4].w = 0.0f;
    b[0].w = b[1].w = b[2].w = b[3].w = b[4].w = 0.0f;
    r = collide_edges_face(tri, a, b, 5);
    if (r) return 1;
    return collide_edges_face(tri + 1, a, b, 5);
}

/* Marks which hit balls and hit quads of two sides touch each other. */
void hitbox_test_attack_pairs(Slot *a, Slot *b, int ma, int mb)
{
    Slot *p;
    unsigned bit;
    int i;
    int n;
    register float x;
    unsigned hit;
    Slot *q;
    float r;
    int j;
    unsigned bit2;
    Ball *v;
    int m;
    Wall *w2;
    float f;
    Slot *p2;
    unsigned bitw;
    int pass;
    int i2;
    Ball *u;
    Slot *q2;
    int n2;
    Wall *w;
    register float y;
    Slot *s;
    int j2;
    unsigned b2;
    int m2;
    register unsigned hit2;
    Face tri[2];
    Ball *u2;
    Slot *t;
    int k;
    float g;
    register float z;
    Vec4 d;
    p = a;
    if (ma & 0xffff) {
        for (bit = 1, i = 0; i < 16; i++, p++, bit <<= 1) {
if (0) bit++; /* SHC regalloc barrier */
            if (!(ma & bit) || !p->list) continue;
            n = p->list->count;
            u = p->list->u.balls;
if (0) u++; /* SHC regalloc barrier */
            hit = 0;
            for (; n > 0; n--, u++) {
                r = *u->power;
if (0) i++; /* SHC regalloc barrier */
                for (bit2 = 1, q = b, j = 0; j < 16; j++, q++, bit2 <<= 1) {
                    if (!(mb & bit2) || (hit & bit2) || !q->list) continue;
                    v = q->list->u.balls;
                    m = q->list->count;
                    for (; m > 0; m--, v++) {
                        f = collide_ball_ball_depth(&u->pos, &v->pos, u->r, v->r);
                        if (f > 0.0f) {
                            hit |= bit2;
                            p->hits |= bit2;
                            q->hits |= bit;
                            g = *v->power;
                            if (g > r) g = r;
                            f *= g;
                            if (f > g_collision_work.power) g_collision_work.power = f;
                        }
                    }
                }
            }
        }
    }
    p2 = a + 16;
    bitw = 0x10000;
    for (pass = 0; pass <= 1; pass++) {
        for (i2 = 16, q2 = b + 16; i2 < 23; i2++, p2++, bitw <<= 1) {
            if (!(ma & bitw) || !p2->list) continue;
            n2 = p2->list->count;
            w = p2->list->u.walls;
            hit2 = 0;
            for (; n2 > 0; n2--, w++) {
                if (!collide_setup_swept_quad(tri, w->edge, p2->list->move)) continue;
                x = w->edge[0][1].x;
                y = w->edge[0][1].y;
                z = w->edge[0][1].z;
if (0) hit2++; /* SHC regalloc barrier */
                if (mb & 0xffff) {
                    for (s = b, j2 = 0, b2 = 1; j2 < 16; j2++, b2 <<= 1, s++) {
                        if ((hit2 & b2) || !(mb & b2) || !s->list) continue;
                        m2 = s->list->count;
                        u2 = s->list->u.balls;
                        for (; m2 > 0; m2--, u2++) {
                            d.x = u2->pos.x - x;
                            d.y = u2->pos.y - y;
                            d.z = u2->pos.z - z;
                            d.w = 0.0f;
                            if (collide_ball_faces(tri, (Vec3 *)&d, u2->r) != 0) {
                                hit2 |= b2;
                                p2->hits |= b2;
                                s->hits |= bitw;
                                break;
                            }
                        }
                    }
                }
                for (s = q2, b2 = 0x10000, j2 = 16; j2 < 23; j2++, s++, b2 <<= 1) {
                    if (!(mb & b2) || !s->list) continue;
                    if ((p2->hits & b2) || (s->hits & bitw)) continue;
                    m2 = s->list->count;
                    w2 = s->list->u.walls;
                    for (; m2 > 0; m2--, w2++) {
                        if (collide_quad_edges_faces(tri, w2->edge, x, y, z) != 0) {
                            p2->hits |= b2;
                            s->hits |= bitw;
                            break;
                        }
                    }
                }
            }
        }
        if (pass == 0) {
            bitw = 0x10000;
            p2 = q2;
            t = a;
            a = b;
            b = t;
            k = ma;
            ma = mb;
            mb = k;
        }
    }
}

/* The same for the two quads that only meet each other. */
void hitbox_test_weapon_clash(Slot *a, Slot *b)
{
  int bit2;
  Face tri[2];
  register Slot *p;
  register int bit;
  int pass;
  p = &a[23];
  bit = 0x800000;
  for (pass = 0; pass <= 1; pass++)
  {
    Slot *pb;
    int i;
    for (i = 23, pb = b + i; i < 25; i++, p++, bit <<= 1)
    {
      Wall *w;
      int n;
      if (!p->list)
        continue;
      n = p->list->count;
      w = p->list->u.walls;
      for (; n > 0; n--, w++)
      {
int j; Slot *q; register float z; register float y; register float x; Vec3 *o;
        if (!collide_setup_swept_quad(tri, w->edge, p->list->move))
          continue;
        o = &w->edge[0][1];
        x = o->x;
        y = o->y;
        z = o->z;
        for (q = pb, bit2 = 0x800000, j = 23; j < 25; j++, q++, bit2 <<= 1)
        {
          int m;
          Wall *w2;
          if (!q->list || (p->hits & bit2) || (q->hits & bit))
            continue;
          m = q->list->count;
          w2 = q->list->u.walls;
          for (; m > 0; m--, w2++)
          {
            if (collide_quad_edges_faces(tri, w2->edge, x, y, z) != 0)
            {
              p->hits |= bit2;
              q->hits |= bit;
              break;
            }
          }

        }

      }

    }

    if (pass == 0)
    {
      Slot *t;
      bit = 0x800000;
      p = pb;
      t = a;
      a = b;
      b = t;
    }
  }

}

void hitbox_update_and_test_all(void)
{
  Actor *a = &g_fighters[0];
  Actor *b = &g_fighters[1];
  int ka;
  int kb;
  g_hitbox_best_distance = 1.0e10f;
  hitbox_update_world_shapes(0, a->bones, a->attack, a->unk_0274, 0);
  hitbox_update_world_shapes(1, b->bones, b->attack, b->unk_0274, 0);
  ka = a->attack_mask;
  if (ka && (!(ka & 2)))
    hitbox_test_attack_pairs(a->attack, b->attack, ka, b->target_mask);
  kb = b->attack_mask;
  if (kb && (!(kb & 2)))
    hitbox_test_attack_pairs(b->attack, a->attack, kb, a->target_mask);
  hitbox_test_weapon_clash(a->attack, b->attack);
  g_hitbox_best_distance = -1.0f;
  hitbox_update_world_shapes(2, a->bones, a->body, 0, 0);
  hitbox_update_world_shapes(3, b->bones, b->body, 0, 0);
  if (!((ka | kb) & 2))
    hitbox_test_attack_pairs(a->body, b->body, a->body_mask, b->body_mask);
}

typedef struct { int a, b; } Pair;
typedef struct { int a; } One;
extern int k_ring_check_bones[];
extern float g_fighter_axis_angle, g_ring_edge_margin;
extern int g_match_rule;
extern Pair g_system_paused;
extern float math_atan2_turns(float x, float y);
extern float math_floor(float x);
extern void math_vec3_store_normalized(Vec4 *out, float x, float y, float z);
int ring_check_fighter_bones(Actor *a, int mode, int *bone);

#define MOVE(a, x, z) model_translate_all((Model *)(a), x, 0.0f, z)
#define PLACE(a, r) \
    if (a->unk_0004 > 0) { \
        a->unk_0008 = r.wall = ring_check_fighter_bones(a, 1, k_ring_check_bones); \
    } else if (a->unk_0004 == 0) { \
        r.wall = 0; \
        a->unk_0008 = ring_check_fighter_bones(a, 0, k_ring_check_bones); \
    } else { \
        a->unk_0008 = r.wall = 1; \
        ring_check_fighter_bones(a, -1, k_ring_check_bones); \
    }

/* Keeps the two characters apart and inside the ring. */
int fighter_resolve_push_out(int mode)
{
    float turn;
    float s;
    register Bone *pa;
    float c;
    float top_b;
    float vc;
    register float q;
    register float p;
    register Reach *ra;
    register Reach *rb;
    register float d;
    register Actor *w;
    register float dx;
    float dz;
    register Actor *b;
    register float share;
    int move;
    float vs;
    register float grow;
    float reach;
    float rest;
    register Actor *a;
    float bottom_a;
    volatile int kb;
    register float m;
    volatile int ka;
    register int i;
    float bottom_b;
    register Reach *r;
    register float dist;
    float top_a;
    register float x;
    register float z;
    register float half;
    Bone *pb;
    float far;
if (0) mode++; if (0) mode++; /* SHC regalloc barrier */

    a = &g_fighters[0]; b = &g_fighters[1];
    ra = g_collision_work.reach; rb = ra + 1;
    a->push_x = a->push_z = 0.0f;
    b->push_x = b->push_z = 0.0f;
    g_collision_work.moved = 0;
    turn = g_fighter_axis_angle;
    grow = 0.125f;
    if (a->unk_0270 == 0) { if ((ra->power += grow) > 1.0f) ra->power = 1.0f; }
    if (b->unk_0270 == 0) { if ((rb->power += grow) > 1.0f) rb->power = 1.0f; }
    if (mode) {
        move = 0;
        if (a->unk_7C7C == 0 && b->unk_7C7C == 0) {
            if (a->unk_0270 >= 0 && b->unk_0270 >= 0) {
                pa = a->body_bone; pb = b->body_bone;
                dx = pa->t.x - pb->t.x; dz = pa->t.z - pb->t.z;
                dist = _builtin_sqrtf(dx * dx + dz * dz);
                reach = ra->radius + rb->radius;
                if (reach > dist) {
                    fighter_get_height_span(0, ka = a->unk_0270, &top_a, &bottom_a);
                    fighter_get_height_span(1, kb = b->unk_0270, &top_b, &bottom_b);
                    if (top_a > bottom_b && top_b > bottom_a) {
                        ra->touch = rb->touch = 1;
                        dist = reach - dist;
                        p = ra->power; q = rb->power;
                        if (p != q) { if (p > q) p = q; dist *= p; }
                        
                share = a->mass; m = b->mass; share = share / (share + m);
                        if (ra->count != 0 || ka == 1) {
                            rest = ra->turn - turn;
                            rest -= math_floor(rest);
                            if (!(rest < 0.4375f) && !(rest > 0.5625f)) ra->turn = turn;
                            fsca((int)(ra->turn * 65536.0f), &s, &c);
                        } else {
                            ra->turn = turn;
                            fsca((int)(turn * 65536.0f), &s, &c);
                        }
                        share *= dist;
                        rest = dist - share;
if (0) { register int d = ra->wall; rb->wall = d; } /* SHC regalloc barrier */
                        x = share; x *= c; z = share; z *= s;
                        if (x != 0.0f || z != 0.0f) MOVE(a, x, z);
                        half = turn + 0.5f;
                        if (rb->count != 0 || kb == 1) {
                            dist = rb->turn - turn + 0.5f;
                            dist -= math_floor(dist);
                            if (!(dist < 0.4375f) && !(dist > 0.5625f)) rb->turn = half;
                            fsca((int)(rb->turn * 65536.0f), &s, &c);
                        } else {
                            rb->turn = half;
                            fsca((int)((turn + 0.5f) * 65536.0f), &s, &c);
                        }
                        x = rest; x *= c; z = rest; z *= s;
                        if (x != 0.0f || z != 0.0f) MOVE(b, x, z);
                        move = 3;
                        g_collision_work.moved = 1;
                    } else {
                        ra->touch = rb->touch = 0;
                    }
                } else {
                    ra->touch = rb->touch = 0;
                }
            } else {
                ra->touch = rb->touch = 0;
            }
            hitbox_update_and_test_all();
            if (a->unk_0270 == 1) ra->power = grow;
            if (b->unk_0270 == 1) rb->power = grow;
            d = g_collision_work.power;
            if (d > 0.0f) {
                share = a->mass; m = b->mass; share = share / (share + m);
                w = a; r = ra; ra->push_x /= 2.0f; ra->push_z /= 2.0f;
                rb->push_x /= 2.0f; rb->push_z /= 2.0f;
                for (i = 0; i <= 1; r++, i++, w++) {
                    if (r->count == 0) r->turn = turn;
                    
                    fsca((int)(r->turn * 65536.0f), &vs, &vc);
                    far = d * share;
                    vs = vs * far; vc = vc * far;
                    r->count = r->touch == 0 ? (r->count + 1) % 16 : 1;
                    x = r->push_x += vc;
                    z = r->push_z += vs;
                    share = 1.0f - share;
                    turn += 0.5f;
                    if (x != 0.0f || z != 0.0f) MOVE(w, x, z);
                }
if (0) ; /* SHC regalloc barrier */
                goto place;
            } else {
if (move & 1) ; else { ra->count = 0; }
if (0) fighter_get_height_span(0, 0, &top_a, &bottom_a); /* SHC regalloc barrier */
if (0) { top_a++; bottom_a++; top_b++; bottom_b++; }
if (0) if (ka) ;
if (move & 2) ; else rb->count = 0;
if (0) fighter_get_height_span(0, 0, &top_b, &bottom_b); /* SHC regalloc barrier */
            goto still;
            }
        }
        hitbox_update_and_test_all();
    }
    if (!g_system_paused.a) ra->touch = rb->touch = rb->count = ra->count = 0;
still:
    ra->push_x = 0.0f; ra->push_z = 0.0f;
    rb->push_x = 0.0f; rb->push_z = 0.0f;
    d = 0.0f;
place:
    PLACE(a, g_collision_work.reach[0])
    PLACE(b, g_collision_work.reach[1])
    ra->x = a->body_bone->t.x;
    ra->z = a->body_bone->t.z;
    rb->x = a->body_bone->t.x;
    rb->z = a->body_bone->t.z;
    return mode ? (int)d : 0;
}

float ring_get_relative_angle(float x, float z)
{
    float t = math_atan2_turns(z, x) + g_collision_work.turn;
    return t - math_floor(t);
}

int ring_find_edge_index(float x, float z)
{
    Side *s = g_collision_work.sides;
    int n = g_collision_work.count;
    int i;
    float a, t;
    t = z;
    a = x;
    t = math_atan2_turns(t, a) + g_collision_work.turn;
    a = t - math_floor(t);
    i = 0;
    while (n > 0) {
        a -= s->span;
        if (!(a > 0.0f))
            break;
        n--;
        s++;
        i++;
    }
    return i;
}

float math_triangle_area_2d(float ax, float ay, float bx, float by, float px, float py)
{
    return ax * (by - py) + bx * (py - ay) + px * (ay - by);
}

int ring_push_actor_inside(Actor *a, int mode, float x, float z, float px, float pz)
{
    Side *last = 0;
    int i = 0;
    int hit;
    float zero = 0.0f;
    do {
        Side *s;
        float d;
        s = &g_collision_work.sides[ring_find_edge_index(x, z)];
        if (last == s) break;
        d = math_triangle_area_2d(s->x0, s->z0, s->x1, s->z1, x, z);
        last = s;
        if (mode < 0) {
            if (mode >= 0) break;
            if (!(d < 0.0f)) break;
        }
        if (mode == 0) {
if (0) { int q = a->no; a->no = q; } /* SHC regalloc barrier */
            if (!(d > 0.0f)) break;
            return 1;
        }
        if (mode > 0) {
            float k, vx, vz, e;
            Vec4 v, n;
            k = g_collision_work.hold[a->no] >= 0 ? 1.0f : 0.5f;
            d = d * s->scale + 0.05f;
            if (!(d > 0.0f)) break;
            v.x = vx = s->nx * d;
            v.z = vz = s->nz * d;
            d = d * d;
            v.y = v.w = 0.0f;
            math_vec3_store_normalized(&n, px - x, 0.0f, pz - z);
            n.w = 0.0f;
            {
                float t = fipr((float *)&v, (float *)&n);
                if (t != 0.0f) {
                    d /= t;
                    n.x *= d;
                    n.z *= d;
                    vx = n.x + k * (v.x - n.x);
                    vz = n.z + k * (v.z - n.z);
                }
            }
            if (vx == 0.0f && vz == 0.0f) break;
            a->push_x = vx; a->push_z = vz; MOVE(a, vx, vz);
            x += vx;
            z += vz;
            hit = 1;
            if (g_collision_work.moved != 0 || (g_fighters[0].unk_7C7C != 0 && g_fighters[1].unk_7C7C != 0)) {
                { Actor *b = a->foe; b->push_x = vx; b->push_z = vz; MOVE(b, vx, vz); };
            }
        } else {
            float vx, vz;
            d = d * s->scale + -0.05f;
            if (d > 0.0f) d = -d;
if (0) i -= 1; /* SHC regalloc barrier */
            vx = s->nx * d;
            vz = s->nz * d;
            if (vx == 0.0f && vz == 0.0f) break;
            a->push_x = vx; a->push_z = vz; MOVE(a, vx, vz);
            x += vx;
            z += vz;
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

typedef struct { int bone; float dist; } Near;

/* Finds the bones past the ring's edge and pushes the character back in. */
int ring_check_fighter_bones(Actor *a, int mode, int *bone)
{
    Bone *bones;
    Hit *h;
    unsigned mask;
    int found;
    int i;
    int n;
    int m;
    int count;
    Side *s;
    float d;
    float e;
    float x;
    float px;
    float pz;
    float z;
    float turn;
    float dist;
    int j;
    Bone *prev;
    Bone *body;
    float bx;
    float f;
    float bz;
    Near near[32];
    

    bones = a->bones;
    h = a->hits;
    mask = 0;
    found = -1;
    

    if (a->attack_mask & 0x5040) {
        g_collision_work.push[a->no][0] = 0.125f;
        g_collision_work.hold[a->no] = 4;
    } else {
        if ((g_collision_work.push[a->no][0] += 0.25f) > a->max_push) g_collision_work.push[a->no][0] = a->max_push;
        if (--g_collision_work.hold[a->no] < 0) g_collision_work.hold[a->no] = 0;
    }
    if (a->attack_mask & 0xa080) {
        g_collision_work.push[a->no][1] = 0.125f;
        g_collision_work.hold[a->no] = 4;
    } else {
        if ((g_collision_work.push[a->no][1] += 0.25f) > a->max_push) g_collision_work.push[a->no][1] = a->max_push;
        if (--g_collision_work.hold[a->no] < 0) g_collision_work.hold[a->no] = 0;
    }
    while ((i = *bone++) >= 0) {
        if (0) { i++; i++; } /* SHC regalloc barrier */
        if (0) { h++; h++; h++; h++; }
        if (0) { mask++; mask++; mask++; mask++; }
        if (0) { near[0].bone = near[1].bone; near[0].bone = near[1].bone; near[0].bone = near[1].bone; near[0].bone = near[1].bone; }
        x = bones[i].t.x;
        z = bones[i].t.z;
        if (x > 0.512f || x < -0.512f || z > 0.512f || z < -0.512f) {
            /* SHC regalloc barrier */
            h->side = n = ring_find_edge_index(x, z); while (0) ; s = &g_collision_work.sides[n];
while (0) ;
            h->area = dist = math_triangle_area_2d(s->x0, s->z0, s->x1, s->z1, x, z);
            h->angle = s->angle;
            h->dist = dist * s->scale;
            if (mode < 0) {
                if (!(bones[i].t.y < -0.1f)) dist = 0.0f;
                else dist = -dist;
            } else {
                if (bones[i].t.y > 0.1f) {
                    if ((i == 16 && (a->attack_mask & 0x5040)) || (i == 19 && (a->attack_mask & 0xa080))) {
                        if (h->dist > -0.05f) found = i;
                        goto next;
                    }
                }
            }
            if (!(mask & (1 << n))) {
                mask |= 1 << n;
                { int k = n; near[k].bone = i; near[k].dist = dist; }
            } else if (dist > near[n].dist) {
                { int k = n; near[k].bone = i; near[k].dist = dist; }
            }
            if (h->dist > -0.05f) found = i;
        }
    next:
        h++;
    }
    if (mode != 0 && found >= 0) {
        prev = a->prev;
        j = 0;
        body = &bones[1];
        for (; mask; j++, mask >>= 1) {
            if (mask & 1) {
                i = near[j].bone;
                x = bones[i].t.x;
                z = bones[i].t.z;
                if (i != 1) {
                    bx = body->t.x; bz = body->t.z; f = g_collision_work.push[a->no][i != 16];
                    if (0) { bx++; bx++; bz++; f++; } /* SHC regalloc barrier */
                    x = bx + f * (x - bx);
                    z = bz + f * (z - bz);
                }
                ring_push_actor_inside(a, mode, x, z, prev[i].t.x, prev[i].t.z);
            }
        }
        found = mode < 0 ? 1 : -1;
    }
    px = a->body_bone->t.x;
    pz = a->body_bone->t.z; 
    if (0) pz++; /* SHC regalloc barrier */
    n = ring_find_edge_index(px, pz);
    d = ring_edge_distance_at(px, pz, n);
    
    turn = ring_get_relative_angle(px, pz) - g_collision_work.turn;
    count = g_collision_work.count;
    s = &g_collision_work.sides[n];
    if (s->half - turn < s->span / 2.0f) {
        m = n + 1;
        if (m >= count) m = 0;
    } else {
        m = n - 1;
        if (m < 0) m = count - 1;
    }
    
    e = ring_edge_distance_at(px, pz, m);
    if (0) a->edge = turn; /* SHC regalloc barrier */
    if ((d < 0.0f && e < 0.0f) || (!(d < 0.0f) && !(e < 0.0f))) {
        if (e > d) { d = e; n = m; }
    }
    a->edge = -d;
    a->edge_angle = g_collision_work.sides[n].angle;
    return found >= 0;
}

int ring_is_outside(float x, float z)
{
    Side *s = &g_collision_work.sides[ring_find_edge_index(x, z)];
    float d = math_triangle_area_2d(s->x0, s->z0, s->x1, s->z1, x, z);
    return d > 0.0f;
}

int ring_is_outside_stage(float x, float z)
{
    int i; float d;
    switch (g_match_rule) {
    default:
        return ring_is_outside(x, z);
    case 8:
        d = ring_edge_distance(x, z);
        return d > -g_ring_edge_margin;
    }
}

int ring_find_crossed_edge(float x, float z)
{
    int i;
    Side *s;
    float d;
    s = &g_collision_work.sides[i = ring_find_edge_index(x, z)];
    d = math_triangle_area_2d(s->x0, s->z0, s->x1, s->z1, x, z);
    if (d > 0.0f) return i;
    return -1;
}


Side *ring_get_edges(void)
{
    return g_collision_work.sides;
}
