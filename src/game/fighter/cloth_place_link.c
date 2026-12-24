/* @unit 8c048060-8c048620 -round=zero -speed */
/* Cloth simulation: places and resets links, keeps their length, and pushes them out of spheres and boxes. */
#include "game/sh4_math.h"
#define sub4(a, b, c) _builtin_sub4(a, b, c)

typedef struct { float m[4][4]; } Mtx;
typedef struct { short kind, node; char unk_04[0x4C]; float x, y, z; } Link;
typedef struct { int count; Link *link[1]; } LinkList;
typedef struct { float m[8]; Vec4 axis; Vec4 pos; } Node;
typedef struct { char unk_0000[0x5C0C]; int side; char unk_5C10[0x5DAC - 0x5C10]; Node *pose_matrices; } Body;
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

float math_vec3_store_normalized(Vec4 *out, float x, float y, float z)
{
    return normalize(out, x, y, z);
}

#define LINK_KIND_P 4

void cloth_push_links_along_axis(Body *body, float distance)
{
    LinkList *link_list = g_cloth_state[body->side][0];
    if (link_list) {
        int left = link_list->count;
        Link **p = link_list->link;
        while (left-- > 0) {
            Link *k = *p++;
            if ((unsigned short)k->kind == LINK_KIND_P) {
                Vec4 axis;
                Node *node = &body->pose_matrices[k->node];
                axis.x = node->axis.x;
                axis.y = node->axis.y;
                axis.z = node->axis.z;
                k->x += distance * axis.x;
                k->y += distance * axis.y;
                k->z += distance * axis.z;
            }
        }
    }
}

void cloth_place_link(Body *body, Bone *bone)
{
    Vec4 offset;
    Joint *j = &bone->joint;
    Node *parent = &body->pose_matrices[bone->parent];
    Node *node = &body->pose_matrices[bone->node];

    math_mtx_mul(node, parent, &j->mtx);
    j->x = node->pos.x;
    j->y = node->pos.y;
    j->z = node->pos.z;
    offset.x = j->length;
    offset.y = offset.z = 0.0f;
    offset.w = 1.0f;
    ld_ext(node);
    ftrv(&offset, &offset);
    j->tip.x = offset.x;
    j->tip.y = offset.y;
    j->tip.z = offset.z;
}

void cloth_reset_link(Body *body, Bone *bone)
{
    Joint *j = &bone->joint;
    Bone *prev;

    cloth_place_link(body, bone);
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
    float reach, reach_sq, depth;
    float x, y, z;
    Vec4 away;

    x = at->x - box->x;
    y = at->y - box->y;
    z = at->z - box->z;
    reach = box->radius + p->radius;
    reach_sq = reach * reach;
    depth = length_sq(x, y, z);
    if (reach_sq > depth) {
        away.x = x;
        away.y = y;
        away.z = z;
        math_vec3_normalize(&away);
        depth = reach - sqrtf(depth);
        at->x += away.x * depth;
        at->y += away.y * depth;
        at->z += away.z * depth;
        return 1;
    }
    return 0;
}

void cloth_fit_length_along_dir(Vec4 *tip, Vec4 *base, Vec4 *direction, float length_sq)
{
    Vec4 offset;
    float len, dot, discriminant;

    sub4(&tip->x, &base->x, &offset.x);
    offset.w = 0.0f;
    len = vec_length_sq(&offset);
    dot = fipr(direction, &offset);
    discriminant = dot * dot + length_sq - len;
    if (discriminant >= 0.0f) {
        dot = -dot + sqrtf(discriminant);
        tip->x += dot * direction->x;
        tip->y += dot * direction->y;
        tip->z += dot * direction->z;
    }
}

int cloth_push_out_neg_y(float scale, Probe *p, Vec4 *tip, Vec4 *base)
{
    Vec4 from, to, along;
    int hit;
    Box *box = g_cloth_own_colliders[p->bone - 2];
    tip->w = 1.0f;
    base->w = 1.0f;
    ld_ext(&box->mtx);
    ftrv(tip, &from);
    hit = box->y0 - p->radius < from.y;
    if (hit) {
        from.y = box->y0 - p->radius + -0.0f;
        from.w = 1.0f;
        ftrv(base, &to);
        if (normalize_xz(&along, from.x - to.x, 0.0f, from.z - to.z) > 0.0f) {
            along.w = 0.0f;
            cloth_fit_length_along_dir(&from, &to, &along, scale);
        }
        ld_ext(box->view);
        ftrv(&from, tip);
    }
    return hit;
}
