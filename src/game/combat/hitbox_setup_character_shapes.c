/* @unit 8c04d4c0-8c04da20 @fill NOP -round=zero -speed */
/* Gives each character its attack and body shapes from the tables. */
#include "game/sc_gameplay_defs.h"

typedef struct {
    signed char kind, sub;
    unsigned short count;
    short data[12];
} Source;
typedef struct {
    float v[4];
    int unk_10[3];
    float *scale;
} Ball;
typedef struct {
    float v[6];
    int unk_18[12];
} Limb;
typedef struct {
    signed char kind, sub;
    unsigned short count;
    int unk_04;
    union {
        Ball balls[1];
        Limb limbs[2];
    } u;
} Shape;
typedef struct {
    int unk_00;
    Shape *shape;
} Slot;
typedef struct {
    int unk_00[4];
    float push_x, push_z;
    int wall;
    int unk_1C[4];
    float radius;
    int unk_30;
} Motion;
typedef struct {
    int unk_00[3];
    Slot attack[25], body[25];
    float scale[25], size[25];
    char unk_264[0x5c0c - 0x264];
    int side;
    char unk_5C10[0x20];
    int character;
    char unk_5C34[0x5d28 - 0x5c34];
    int style;
} Player;
extern struct {
    Motion m[2];
    float unk_68, unk_6C;
} g_collision_work;
extern Shape g_attack_hit_shapes[][25], g_body_hit_shapes[][23];
extern Source k_attack_shape_table[][25], k_body_shape_table[][23];
extern float g_hitbox_unit_scale;

#define ROOT_RADIUS 0.35f
#define SHAPES 25
#define FIRST_REPEATED_SHAPE 19
#define USED_BODY_SHAPES 23

/* Sets up an actor's hit shapes from the tables for its character. */
void hitbox_setup_character_shapes(Player *player)
{
    int i;
    Ball *ball;
    Shape *shape;
    short *from;
    Limb *limb;
    Source *source;
    Slot *slot;
    int left;
    Shape *next_shape;
    Motion *motion;

    motion = &g_collision_work.m[player->side];
    motion->push_x = 0.0f;
    motion->push_z = 0.0f;
    motion->wall = 0;
    motion->radius = ROOT_RADIUS;
    g_collision_work.unk_6C = 0.5f;
    next_shape = g_attack_hit_shapes[player->side];
    source = k_attack_shape_table[player->character - 1];
    slot = player->attack;
    for (i = 0; i < SHAPES; i++, slot++, next_shape++, source++) {
        shape = slot->shape = next_shape;
        switch (source->kind) {
        case -1:
        default:
            slot->shape = 0;
            break;
        case 0:
            shape->kind = source->kind;
            shape->sub = source->sub;
            shape->count = left = source->count;
            from = source->data;
            ball = shape->u.balls;
            for (; left > 0; left--) {
                ball->v[0] = from[0] / SC_MILLI;
                ball->v[1] = from[1] / SC_MILLI;
                ball->v[2] = from[2] / SC_MILLI;
                ball->v[3] = from[3] / SC_MILLI;
                ball->scale = &g_hitbox_unit_scale;
                ball++;
                from += 4;
            }
            break;
        case 1:
            shape->kind = source->kind;
            shape->sub = source->sub;
            shape->count = left = source->count;
            from = source->data;
            limb = shape->u.limbs;
            for (; left > 0; left--) {
                limb->v[0] = from[0] / SC_MILLI;
                limb->v[1] = from[1] / SC_MILLI;
                limb->v[2] = from[2] / SC_MILLI;
                limb->v[3] = from[3] / SC_MILLI;
                limb->v[4] = from[4] / SC_MILLI;
                limb->v[5] = from[5] / SC_MILLI;
                limb++;
                from += 6;
            }
            break;
        }
    }
    next_shape = g_body_hit_shapes[player->side];
    slot = player->body;
    source = k_body_shape_table[player->character - 1];
    for (i = 0; i < SHAPES; i++, slot++, next_shape++, source++) {
        if (i >= USED_BODY_SHAPES) {
            slot->shape = 0;
            continue;
        }
        shape = slot->shape = next_shape;
        switch (source->kind) {
        case -1:
        default:
            slot->shape = 0;
            break;
        case 0:
            shape->kind = source->kind;
            shape->sub = source->sub;
            shape->count = left = source->count;
            from = source->data;
            ball = shape->u.balls;
            for (; left > 0; left--) {
                ball->v[0] = from[0] / SC_MILLI;
                ball->v[1] = from[1] / SC_MILLI;
                ball->v[2] = from[2] / SC_MILLI;
                ball->v[3] = from[3] / SC_MILLI;
                player->size[i] = from[4] / SC_FIXED_ONE;
                ball->scale = &player->scale[i];
                ball++;
                from += 5;
            }
            break;
        case 1:
            shape->kind = source->kind;
            shape->sub = source->sub;
            shape->count = left = source->count;
            from = source->data;
            limb = shape->u.limbs;
            for (; left > 0; left--) {
                limb->v[0] = from[0] / SC_MILLI;
                limb->v[1] = from[1] / SC_MILLI;
                limb->v[2] = from[2] / SC_MILLI;
                limb->v[3] = from[3] / SC_MILLI;
                limb->v[4] = from[4] / SC_MILLI;
                limb->v[5] = from[5] / SC_MILLI;
                limb++;
                from += 6;
            }
            break;
        }
    }
    if (player->style != player->character) {
        slot = &player->attack[19];
        next_shape = &g_attack_hit_shapes[player->side][19];
        source = &k_attack_shape_table[player->style - 1][19];
        for (i = FIRST_REPEATED_SHAPE; i < 25; i++, slot++, next_shape++, source++) {
            shape = slot->shape = next_shape;
            switch (source->kind) {
            case -1:
            default:
                slot->shape = 0;
                break;
            case 0:
                shape->kind = source->kind;
                shape->sub = source->sub;
                shape->count = left = source->count;
                from = source->data;
                ball = shape->u.balls;
                for (; left > 0; left--) {
                    ball->v[0] = from[0] / SC_MILLI;
                    ball->v[1] = from[1] / SC_MILLI;
                    ball->v[2] = from[2] / SC_MILLI;
                    ball->v[3] = from[3] / SC_MILLI;
                    ball->scale = &g_hitbox_unit_scale;
                    ball++;
                    from += 4;
                }
                break;
            case 1:
                shape->kind = source->kind;
                shape->sub = source->sub;
                shape->count = left = source->count;
                from = source->data;
                limb = shape->u.limbs;
                for (; left > 0; left--) {
                    limb->v[0] = from[0] / SC_MILLI;
                    limb->v[1] = from[1] / SC_MILLI;
                    limb->v[2] = from[2] / SC_MILLI;
                    limb->v[3] = from[3] / SC_MILLI;
                    limb->v[4] = from[4] / SC_MILLI;
                    limb->v[5] = from[5] / SC_MILLI;
                    limb++;
                    from += 6;
                }
                break;
            }
        }
    }
}
