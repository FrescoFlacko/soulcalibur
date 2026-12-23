/* @unit 8c048060-8c048620 -round=zero -speed */
#include "game/sh4_math.h"
#define sub4(a, b, c) _builtin_sub4(a, b, c)

typedef struct { float m[4][4]; } Mtx;
typedef struct { short kind, node; char unk_04[0x4C]; float x, y, z; } Link;
typedef struct { int count; Link *link[1]; } LinkList;
typedef struct { float m[8]; Vec4 axis; Vec4 pos; } Node;
typedef struct { char unk_0000[0x5C0C]; int side; char unk_5C10[0x5DAC - 0x5C10]; Node *node; } Body;
typedef struct Joint {
    char unk_00[12];
    float length;
    char unk_10[8];
    struct Bone *prev;
    float dist;
    char unk_20[16];
    float x, y, z;
    Vec3 tip;
    char unk_48[12];
    Mtx mtx;
} Joint;
typedef struct Bone { short kind, node, parent, unk_06; Joint joint; } Bone;
typedef struct { char unk_00[6]; short bone; float radius; } Probe;
typedef struct { float radius; char unk_04[8]; float x1, y0, y1, x0; char unk_1C[0x18]; float x, y, z; Mtx mtx; Mtx *view; } Box;
extern LinkList *g_cloth_state[][2];
extern Box **g_cloth_own_colliders;
extern void math_mtx_mul(Node *, Node *, Mtx *);
extern float math_vec3_normalize(Vec4 *);

/* FIPR FV4,FV4 and the FSRRA behind its zero test: SHC only emits fipr fv4,fv0.
   Scales (x, y, z) to length 1, writes it to v, and returns the squared length. */
#pragma inline_asm(normalize)
static float normalize(Vec4 *v, float x, float y, float z)
{
    FLDI0 FR7
    FIPR FV4,FV4
    FLDI0 FR0
    FCMP/EQ FR7,FR0
    BT/S L9901
    FMOV FR7,FR0
    .DATA.W H'F77D            ; FSRRA FR7: no mnemonic in this assembler
    ADD #8,R4
    FMUL FR7,FR6
    FMUL FR7,FR5
    FMOV.S FR6,@R4
    FMUL FR7,FR4
    FMOV.S FR5,@-R4
    FMOV.S FR4,@-R4
L9901:
}

#pragma inline_asm(normalize_xz)
static float normalize_xz(Vec4 *v, float x, float y, float z)
{
    FLDI0 FR7
    FIPR FV4,FV4
    FLDI0 FR0
    FCMP/EQ FR7,FR0
    BT/S L9902
    FMOV FR7,FR0
    .DATA.W H'F77D            ; FSRRA FR7: no mnemonic in this assembler
    ADD #8,R4
    FMUL FR7,FR6
    FMUL FR7,FR5
    FMOV.S FR6,@R4
    FMUL FR7,FR4
    FMOV.S FR5,@-R4
    FMOV.S FR4,@-R4
L9902:
}

/* x*x + y*y + z*z */
#pragma inline_asm(length_sq)
static float length_sq(float x, float y, float z)
{
    FLDI0 FR7
    FIPR FV4,FV4
    FMOV FR7,FR0
}

/* The same for a vector in memory. */
#pragma inline_asm(vec_length_sq)
static float vec_length_sq(Vec4 *v)
{
    FMOV.S @R4+,FR0
    FMOV.S @R4+,FR1
    FMOV.S @R4+,FR2
    FLDI0 FR3
    FIPR FV0,FV0
    FMOV FR3,FR0
}

float math_vec3_store_normalized(Vec4 *v, float x, float y, float z)
{
    return normalize(v, x, y, z);
}

void cloth_push_links_along_axis(Body *b, float s)
{
    LinkList *l = g_cloth_state[b->side][0];
    if (l) {
        int n = l->count;
        Link **p = l->link;
        while (n-- > 0) {
            Link *k = *p++;
            if ((unsigned short)k->kind == 4) {
                Vec4 v;
                Node *nd = &b->node[k->node];
                v.x = nd->axis.x;
                v.y = nd->axis.y;
                v.z = nd->axis.z;
                k->x += s * v.x;
                k->y += s * v.y;
                k->z += s * v.z;
            }
        }
    }
}

void cloth_place_link(Body *b, Bone *bone)
{
    Vec4 v;
    Joint *j = &bone->joint;
    Node *parent = &b->node[bone->parent];
    Node *node = &b->node[bone->node];

    math_mtx_mul(node, parent, &j->mtx);
    j->x = node->pos.x;
    j->y = node->pos.y;
    j->z = node->pos.z;
    v.x = j->length;
    v.y = v.z = 0.0f;
    v.w = 1.0f;
    ld_ext(node);
    ftrv(&v, &v);
    j->tip.x = v.x;
    j->tip.y = v.y;
    j->tip.z = v.z;
}

void cloth_reset_link(Body *b, Bone *bone)
{
    Joint *j = &bone->joint;
    Bone *prev;

    cloth_place_link(b, bone);
    if ((prev = bone->joint.prev) != 0) {
        float x = j->tip.x;
        float y = j->tip.y;
        float z = j->tip.z;
        j->dist = sqrtf(length_sq(prev->joint.tip.x - x, prev->joint.tip.y - y, prev->joint.tip.z - z));
    }
}

int cloth_push_out_sphere(Probe *p, Vec3 *at)
{
    Box *box = g_cloth_own_colliders[p->bone - 2];
    float r, rr, d;
    float x, y, z;
    Vec4 v;

    x = at->x - box->x;
    y = at->y - box->y;
    z = at->z - box->z;
    r = box->radius + p->radius;
    rr = r * r;
    d = length_sq(x, y, z);
    if (rr > d) {
        v.x = x;
        v.y = y;
        v.z = z;
        math_vec3_normalize(&v);
        d = r - sqrtf(d);
        at->x += v.x * d;
        at->y += v.y * d;
        at->z += v.z * d;
        return 1;
    }
    return 0;
}

void cloth_fit_length_along_dir(Vec4 *a, Vec4 *b, Vec4 *n, float rr)
{
    Vec4 v;
    float len, dot, d;

    sub4(&a->x, &b->x, &v.x);
    v.w = 0.0f;
    len = vec_length_sq(&v);
    dot = fipr(n, &v);
    d = dot * dot + rr - len;
    if (d >= 0.0f) {
        dot = -dot + sqrtf(d);
        a->x += dot * n->x;
        a->y += dot * n->y;
        a->z += dot * n->z;
    }
}

int cloth_push_out_neg_y(float scale, Probe *p, Vec4 *a, Vec4 *b)
{
    Vec4 from, to, d;
    int hit;
    Box *box = g_cloth_own_colliders[p->bone - 2];
    a->w = 1.0f;
    b->w = 1.0f;
    ld_ext(&box->mtx);
    ftrv(a, &from);
    hit = box->y0 - p->radius < from.y;
    if (hit) {
        from.y = box->y0 - p->radius + -0.0f;
        from.w = 1.0f;
        ftrv(b, &to);
        if (normalize_xz(&d, from.x - to.x, 0.0f, from.z - to.z) > 0.0f) {
            d.w = 0.0f;
            cloth_fit_length_along_dir(&from, &to, &d, scale);
        }
        ld_ext(box->view);
        ftrv(&from, a);
    }
    return hit;
}
