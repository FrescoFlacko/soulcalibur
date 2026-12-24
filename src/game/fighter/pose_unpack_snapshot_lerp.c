/* @unit 8c047260-8c048060 @fill NOP:00 -round=zero -speed */
/* Unpacks two packed replay poses and blends between them. */
#include "game/sc_gameplay_defs.h"
typedef struct {
    float x, y, z, w;
} Vec4;
typedef union {
    float m[4][4];
    struct {
        float x0, x1, x2, x3, y0, y1, y2, y3, z0, z1, z2, z3, w0, w1, w2, w3;
    } f;
} Mtx;
typedef struct {
    short x[3], y[3];
    float pos[3];
} Root;
typedef struct {
    short x[3], y[3], pos[3];
} Joint;
typedef struct {
    char pad_0000[0x5C30];
    int character;
    char pad_5C34[0xF4];
    int style;
    char pad_5D2C[0x80];
    Mtx *pose_matrices;
} Fighter;

extern float g_character_size_table[][3];
extern float g_borrowed_style_size_table[][2];
extern signed char k_weapon_joint_counts[];
extern void math_vec3_cross(Vec4 *dst, Vec4 *a, Vec4 *b);
extern float math_vec3_normalize(Vec4 *);
extern void math_mtx_scale_axes(Mtx *m, float s);

#define UNIT(v) ((v) * (1.0f / 8192.0f))
#define LERP(a, b) ((a) + ((b) - (a)) * t)
#define AXES(a, b)               \
    p = UNIT(a->x[0]);           \
    q = UNIT(b->x[0]);           \
    x.x = LERP(p, q);            \
    p = UNIT(a->x[1]);           \
    q = UNIT(b->x[1]);           \
    x.y = LERP(p, q);            \
    p = UNIT(a->x[2]);           \
    q = UNIT(b->x[2]);           \
    x.z = LERP(p, q);            \
    p = UNIT(a->y[0]);           \
    q = UNIT(b->y[0]);           \
    y.x = LERP(p, q);            \
    p = UNIT(a->y[1]);           \
    q = UNIT(b->y[1]);           \
    y.y = LERP(p, q);            \
    p = UNIT(a->y[2]);           \
    q = UNIT(b->y[2]);           \
    y.z = LERP(p, q);            \
    math_vec3_cross(&z, &x, &y); \
    math_vec3_normalize(&x);     \
    math_vec3_normalize(&z);     \
    math_vec3_cross(&y, &z, &x); \
    m->m[0][0] = x.x;            \
    m->m[0][1] = x.y;            \
    m->m[0][2] = x.z;            \
    m->m[1][0] = y.x;            \
    m->m[1][1] = y.y;            \
    m->m[1][2] = y.z;            \
    m->m[2][0] = z.x;            \
    m->m[2][1] = z.y;            \
    m->m[2][2] = z.z
#define MOVE(i) ((a->pos[i] + (b->pos[i] - a->pos[i]) * t) / 1000.0f / 4.0f)
#define JOINT                  \
    AXES(a, b);                \
    m->m[3][0] = MOVE(0) + px; \
    m->m[3][1] = MOVE(1) + py; \
    m->m[3][2] = MOVE(2) + pz; \
    CLEAR
#define CLEAR                           \
    m->f.x3 = m->f.y3 = m->f.z3 = 0.0f; \
    m->f.w3 = 1.0f

#define BODY_PARTS 17
#define FIRST_PART_NODE 96
#define AXES_ENTRY 8

void pose_unpack_snapshot_lerp(Fighter *f, Root *from, Root *to, float t)
{
    Vec4 x, y, z;
    float scale;
    float *row;
    int kind;
    int chara;
    Root *root, *root_b;
    float px, py, pz;
    int n;
    float p, q;
    Joint *a = (Joint *)(from + 1);
    Mtx *m = f->pose_matrices + 2;
    Joint *b = (Joint *)(to + 1);

    kind = f->character;
    chara = f->style;
    row = (float *)(chara * AXES_ENTRY);
    row = (float *)((int)g_borrowed_style_size_table + (int)row);
    switch (kind) {
    case SC_CHAR_EDGE_MASTER:
        scale = row[0];
        break;
    case SC_CHAR_INFERNO:
        scale = row[1];
        break;
    default:
        scale = g_character_size_table[kind][2];
        break;
    }
    if (0) /* SHC regalloc barrier */
        scale = 1.0f / 8192.0f;
    root = from;
    root_b = to;
    AXES(root, root_b);
    m->m[3][0] = px = LERP(root->pos[0], root_b->pos[0]);
    m->m[3][1] = py = LERP(root->pos[1], root_b->pos[1]);
    m->m[3][2] = pz = LERP(root->pos[2], root_b->pos[2]);
    CLEAR;
    m++;
    for (n = BODY_PARTS; n > 0; n--, m++, a++, b++) {
        JOINT;
    }
    n = *(signed char *)(n = (int)(k_weapon_joint_counts + chara) - 1);
    m = f->pose_matrices + FIRST_PART_NODE;
    for (; n > 0; n--, m++, a++, b++) {
        JOINT;
        math_mtx_scale_axes(m, scale);
    }
    f->pose_matrices[1].m[3][0] = f->pose_matrices[2].m[3][0];
    f->pose_matrices[1].m[3][1] = f->pose_matrices[2].m[3][1];
    f->pose_matrices[1].m[3][2] = f->pose_matrices[2].m[3][2];
}
