/* @unit 8c0c2d20-8c0c3300 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    unsigned short unk_00;
    unsigned short type;
    int unk_04;
    union {
        struct { char pad_00[0x10]; Vec3 pos; } point;
        struct { struct { Vec4 a, b; } seg[2]; } capsule;
        struct { struct { Vec3 unk_00[2]; Vec3 edge[2][2]; } part[1]; } blade;
    } u;
} Shape;

typedef struct {
    int flags;
    Shape *shape;
} HitSlot;

typedef struct {
    int unk_00[3];
    HitSlot slot[32];
} HitTable;

typedef struct Fighter {
    char pad_0000[0xC];
    HitSlot slot[16];
    char pad_008C[0x5BA4 - 0x8C];
    Vec4 contact_angles[2];
    char pad_5BC4[0x5BF4 - 0x5BC4];
    int contact_weapon_slot;
    char pad_5BF8[0x5D38 - 0x5BF8];
    HitTable *opponent_hits;
    char pad_5D3C[0x7DD8 - 0x5D3C];
    Vec4 contact_pos;
    int contact_bone;
} Fighter;

typedef struct {
    char pad_000[0x114];
    int game_frame;
} SystemState;

extern SystemState g_system;
extern int g_system_game_frame;
extern Mtx g_effect_scratch_matrix;
extern Vec4 g_effect_scratch_vec;
extern float atan2f(float y, float x);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void math_mtx_transpose_rot(Mtx *m);
extern int g_hit_slot_bones[];
void math_direction_to_angles(Vec4 *rot, float x, float y, float z, Vec4 *up);

int hitbox_find_contact_point(Fighter *f, int mask, Vec4 *pos, int *kind)
{
    register int i;
    register int k;
    register int bits;
    register Vec3 *a;
    register Vec3 *b;
    register Vec3 *p;
    register Vec3 *q;
    register Vec4 *up;
    register Vec4 *rot;
    register HitSlot *s;

    s = &f->opponent_hits->slot[17];
    bits = mask;
    rot = f->contact_angles;
    up = &g_effect_scratch_vec;
    for (i = 17; i <= 22; i++) {
        if (bits & 0x20000) {
            k = g_system.game_frame & 1;
            b = s->shape->u.blade.part[0].edge[k];
            a = s->shape->u.blade.part[0].edge[1 - k];
            up->x = a->x - b->x;
            up->y = a->y - b->y;
            up->z = a->z - b->z;
            math_direction_to_angles(rot++, a->x - b[1].x, a->y - b[1].y, a->z - b[1].z, up);
            math_direction_to_angles(rot, b[1].x - a->x, b[1].y - a->y, b[1].z - a->z, up);
            break;
        }
        bits >>= 1;
        s++;
    }
    s = f->slot;
    for (i = 0; i <= 15; s++, i++) {
        if (s->flags & mask) {
            if (s->shape->type == 1) {
                p = &s->shape->u.point.pos;
                pos->x = p->x;
                pos->y = p->y;
                pos->z = p->z;
            } else {
                p = (Vec3 *)&s->shape->u.capsule.seg[0].b;
                q = (Vec3 *)&s->shape->u.capsule.seg[1].b;
                pos->x = (p->x + q->x) / 2.0f;
                pos->y = (p->y + q->y) / 2.0f;
                pos->z = (p->z + q->z) / 2.0f;
            }
            pos->w = 1.0f;
            *kind = g_hit_slot_bones[i];
            return 1;
        }
    }
    return 0;
}

void hitbox_set_contact_from_slot(Fighter *f, int n)
{
    register Vec4 *up;
    Vec4 *v;
    register Vec3 *b;
    register int k;
    register HitSlot *s;
    Vec4 *pos;
    register Vec4 *rot;
    Vec3 *p;
    Vec3 *q;
    register Vec3 *a;

    up = &g_effect_scratch_vec;
    s = &f->opponent_hits->slot[(f->contact_weapon_slot = (n >> 4) & 7) + 17];
    k = 1 & g_system_game_frame;
    b = s->shape->u.blade.part[0].edge[k];
    a = s->shape->u.blade.part[0].edge[1 - k];
    rot = f->contact_angles;
    up->x = a->x - b->x;
    up->y = a->y - b->y;
    up->z = a->z - b->z;
    v = &g_effect_scratch_vec;
    math_direction_to_angles(rot++, a->x - b[1].x, a->y - b[1].y, a->z - b[1].z, v);
    math_direction_to_angles(rot, b[1].x - a->x, b[1].y - a->y, b[1].z - a->z, up);

    n = n & 15;
    pos = &f->contact_pos;
    if (n == 1)
        n = 2;
    f->contact_bone = g_hit_slot_bones[n];
    s = &f->slot[n];

    if (s->shape->type == 1) {
        p = &s->shape->u.point.pos;
        pos->x = p->x;
        pos->y = p->y;
        pos->z = p->z;
    } else {
        p = (Vec3 *)&s->shape->u.capsule.seg[0].b;
        q = (Vec3 *)&s->shape->u.capsule.seg[1].b;
        pos->x = (p->x + q->x) / 2.0f;
        pos->y = (p->y + q->y) / 2.0f;
        pos->z = (p->z + q->z) / 2.0f;
    }
    pos->w = 1.0f;
}

int hitbox_find_weapon_contact(Fighter *f)
{
    register int i;
    register int k;
    register int bits;
    register Vec3 *a;
    register Vec3 *b;
    Vec3 *c;
    register Vec4 *up;
    register Vec4 *rot;
    register Vec4 *pos;
    register HitSlot *s = &f->opponent_hits->slot[23];

    bits = s->flags;
    rot = f->contact_angles;
    up = &g_effect_scratch_vec;

    pos = &f->contact_pos;
    for (i = 23; i <= 24; i++) {
        if (bits & 0x800000) {
            k = g_system.game_frame & 1;
            b = s->shape->u.blade.part[0].edge[k];
            a = s->shape->u.blade.part[0].edge[1 - k];
            up->x = a->x - b->x;
            up->y = a->y - b->y;
            up->z = a->z - b->z;
            math_direction_to_angles(rot++, a->x - b[1].x, a->y - b[1].y, a->z - b[1].z, up);
            math_direction_to_angles(rot, b[1].x - a->x, b[1].y - a->y, b[1].z - a->z, up);
            c = &b[1];
            pos = &f->contact_pos;
            pos->x = (b->x + c->x) / 2.0f;
            pos->y = (b->y + c->y) / 2.0f;
            pos->z = (b->z + c->z) / 2.0f;
            pos->w = 1.0f;
            return 1;
        }
        bits >>= 1;
        s++;
    }
    return 0;
}

void math_direction_to_angles(register Vec4 *rot, register float x, float y, float z, Vec4 *up)
{
    Mtx *m;
    Vec4 *v;
    float d;

    rot->z = atan2f(y, x) * 0.159154937f;
    d = sqrt(x * x + y * y);
    while (0) ; /* SHC regalloc barrier */
    rot->y = -(atan2f(z, d) * 0.159154937f);
    rot->x = 0.0f;
    m = &g_effect_scratch_matrix;
    math_mtx_rot_zyx(m, 0.0f, rot->y, rot->z);
    math_mtx_transpose_rot(m);
    m->m32 = 0.0f;
    m->m31 = 0.0f;
    m->m30 = 0.0f;
    m->m33 = 1.0f;
    v = &g_effect_scratch_vec;
    ld_ext(m);
    ftrv(up, v);
    rot->x = -(atan2f(v->y, v->z) * 0.159154937f);
}

void trail_set_next_style(char *p, int n)
{
    short *s = (short *)(p + 0x5BF8);
    int k = n & 15;

    if (k == 14)
        k = s[0] & 15;
    s[1] = (n & -16) | k;
}

