/* @unit 8c0c2d20-8c0c3300 -round=zero -speed */
/* Finds the point where a weapon met a body or another weapon. */
#include "game/raw_access.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    unsigned short unk_00;
    unsigned short type;
    int unk_04;
    union {
        struct {
            char pad_00[0x10];
            Vec3 pos;
        } point;
        struct {
            struct {
                Vec4 a, b;
            } seg[2];
        } capsule;
        struct {
            struct {
                Vec3 unk_00[2];
                Vec3 edge[2][2];
            } part[1];
        } blade;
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
    HitTable *opponent;
    char pad_5D3C[0x7DD8 - 0x5D3C];
    Vec4 contact_point;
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

/* Slots of the hit shapes: 0 to 15 the body, 17 to 22 the weapon, 23 and 24 the weapon against weapons. */
#define FIRST_BLADE_SLOT 17
#define LAST_BLADE_SLOT 22
#define FIRST_BLADE_BIT 0x20000
#define LAST_BODY_SLOT 15
#define SLOT_LOW_BITS 15
#define WEAPON_SLOT_SHIFT 4
#define WEAPON_SLOT_MASK 7
#define FIRST_CLASH_SLOT 23
#define LAST_CLASH_SLOT 24
#define FIRST_CLASH_BIT 0x800000
#define TRAIL_COLOR_MASK 15
#define TRAIL_COLOR_KEEP 14 /* keeps the colour of the running trail */
#define TRAIL_STYLE_MASK (-16)
#define TRAIL_STYLES_OFFSET 0x5BF8

int hitbox_find_contact_point(Fighter *f, int mask, Vec4 *pos, int *kind)
{
    register int i;
    register int near_end;
    register int bits;
    register Vec3 *tip;
    register Vec3 *base;
    register Vec3 *point;
    register Vec3 *other_point;
    register Vec4 *up;
    register Vec4 *rot;
    register HitSlot *slot;

    slot = &f->opponent->slot[17];
    bits = mask;
    rot = f->contact_angles;
    up = &g_effect_scratch_vec;
    for (i = FIRST_BLADE_SLOT; i <= LAST_BLADE_SLOT; i++) {
        if (bits & FIRST_BLADE_BIT) {
            near_end = g_system.game_frame & 1;
            base = slot->shape->u.blade.part[0].edge[near_end];
            tip = slot->shape->u.blade.part[0].edge[1 - near_end];
            up->x = tip->x - base->x;
            up->y = tip->y - base->y;
            up->z = tip->z - base->z;
            math_direction_to_angles(rot++, tip->x - base[1].x, tip->y - base[1].y,
                                     tip->z - base[1].z, up);
            math_direction_to_angles(rot, base[1].x - tip->x, base[1].y - tip->y,
                                     base[1].z - tip->z, up);
            break;
        }
        bits >>= 1;
        slot++;
    }
    slot = f->slot;
    for (i = 0; i <= LAST_BODY_SLOT; slot++, i++) {
        if (slot->flags & mask) {
            if (slot->shape->type == 1) {
                point = &slot->shape->u.point.pos;
                pos->x = point->x;
                pos->y = point->y;
                pos->z = point->z;
            } else {
                point = (Vec3 *)&slot->shape->u.capsule.seg[0].b;
                other_point = (Vec3 *)&slot->shape->u.capsule.seg[1].b;
                pos->x = (point->x + other_point->x) / 2.0f;
                pos->y = (point->y + other_point->y) / 2.0f;
                pos->z = (point->z + other_point->z) / 2.0f;
            }
            pos->w = 1.0f;
            *kind = g_hit_slot_bones[i];
            return 1;
        }
    }
    return 0;
}

void hitbox_set_contact_from_slot(Fighter *f, int packed_slot)
{
    register Vec4 *up;
    Vec4 *scratch;
    register Vec3 *edge;
    register int k;
    register HitSlot *hit_slot;
    Vec4 *pos;
    register Vec4 *rot;
    Vec3 *p;
    Vec3 *segment;
    register Vec3 *other_edge;

    up = &g_effect_scratch_vec;
    hit_slot = &f->opponent->slot[(f->contact_weapon_slot =
                                       (packed_slot >> WEAPON_SLOT_SHIFT) & WEAPON_SLOT_MASK) +
                                  FIRST_BLADE_SLOT];
    k = 1 & g_system_game_frame;
    edge = hit_slot->shape->u.blade.part[0].edge[k];
    other_edge = hit_slot->shape->u.blade.part[0].edge[1 - k];
    rot = f->contact_angles;
    up->x = other_edge->x - edge->x;
    up->y = other_edge->y - edge->y;
    up->z = other_edge->z - edge->z;
    scratch = &g_effect_scratch_vec;
    math_direction_to_angles(rot++, other_edge->x - edge[1].x, other_edge->y - edge[1].y,
                             other_edge->z - edge[1].z, scratch);
    math_direction_to_angles(rot, edge[1].x - other_edge->x, edge[1].y - other_edge->y,
                             edge[1].z - other_edge->z, up);

    packed_slot = packed_slot & SLOT_LOW_BITS;
    pos = &f->contact_point;
    if (packed_slot == 1)
        packed_slot = 2;
    f->contact_bone = g_hit_slot_bones[packed_slot];
    hit_slot = &f->slot[packed_slot];

    if (hit_slot->shape->type == 1) {
        p = &hit_slot->shape->u.point.pos;
        pos->x = p->x;
        pos->y = p->y;
        pos->z = p->z;
    } else {
        p = (Vec3 *)&hit_slot->shape->u.capsule.seg[0].b;
        segment = (Vec3 *)&hit_slot->shape->u.capsule.seg[1].b;
        pos->x = (p->x + segment->x) / 2.0f;
        pos->y = (p->y + segment->y) / 2.0f;
        pos->z = (p->z + segment->z) / 2.0f;
    }
    pos->w = 1.0f;
}

int hitbox_find_weapon_contact(Fighter *f)
{
    register int i;
    register int k;
    register int bits;
    register Vec3 *other_edge;
    register Vec3 *edge;
    Vec3 *edge_end;
    register Vec4 *up;
    register Vec4 *rot;
    register Vec4 *pos;
    register HitSlot *hit_slot = &f->opponent->slot[23];

    bits = hit_slot->flags;
    rot = f->contact_angles;
    up = &g_effect_scratch_vec;

    pos = &f->contact_point;
    for (i = FIRST_CLASH_SLOT; i <= LAST_CLASH_SLOT; i++) {
        if (bits & FIRST_CLASH_BIT) {
            k = g_system.game_frame & 1;
            edge = hit_slot->shape->u.blade.part[0].edge[k];
            other_edge = hit_slot->shape->u.blade.part[0].edge[1 - k];
            up->x = other_edge->x - edge->x;
            up->y = other_edge->y - edge->y;
            up->z = other_edge->z - edge->z;
            math_direction_to_angles(rot++, other_edge->x - edge[1].x, other_edge->y - edge[1].y,
                                     other_edge->z - edge[1].z, up);
            math_direction_to_angles(rot, edge[1].x - other_edge->x, edge[1].y - other_edge->y,
                                     edge[1].z - other_edge->z, up);
            edge_end = &edge[1];
            pos = &f->contact_point;
            pos->x = (edge->x + edge_end->x) / 2.0f;
            pos->y = (edge->y + edge_end->y) / 2.0f;
            pos->z = (edge->z + edge_end->z) / 2.0f;
            pos->w = 1.0f;
            return 1;
        }
        bits >>= 1;
        hit_slot++;
    }
    return 0;
}

void math_direction_to_angles(register Vec4 *rot, register float x, float y, float z, Vec4 *up)
{
    Mtx *turn;
    Vec4 *turned;
    float length;

    rot->z = atan2f(y, x) * SC_RADIANS_TO_TURNS;
    length = sqrt(x * x + y * y);
    while (0)
        ; /* SHC regalloc barrier */
    rot->y = -(atan2f(z, length) * SC_RADIANS_TO_TURNS);
    rot->x = 0.0f;
    turn = &g_effect_scratch_matrix;
    math_mtx_rot_zyx(turn, 0.0f, rot->y, rot->z);
    math_mtx_transpose_rot(turn);
    turn->m32 = 0.0f;
    turn->m31 = 0.0f;
    turn->m30 = 0.0f;
    turn->m33 = 1.0f;
    turned = &g_effect_scratch_vec;
    ld_ext(turn);
    ftrv(up, turned);
    rot->x = -(atan2f(turned->y, turned->z) * SC_RADIANS_TO_TURNS);
}

void trail_set_next_style(char *fighter, int packed)
{
    short *styles = (short *)(fighter + TRAIL_STYLES_OFFSET);
    int k = packed & TRAIL_COLOR_MASK;

    if (k == TRAIL_COLOR_KEEP)
        k = styles[0] & TRAIL_COLOR_MASK;
    styles[1] = (packed & TRAIL_STYLE_MASK) | k;
}
