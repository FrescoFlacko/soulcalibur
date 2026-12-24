/* @unit 8c01e6a0-8c01eee0 @fill NOP:00 -round=zero -speed */
/* Finds a move's header by id and answers questions about it: bank, motion, attack, reaction type. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    unsigned int flags;
    unsigned int mask;
    unsigned short code;
    unsigned short link;
    unsigned short span;
    unsigned short unk_000E;
    unsigned short hit;
} MoveHead;

typedef struct {
    unsigned int flags;
    unsigned char stats[11];
    unsigned char time[5];
    unsigned char ang0, ang1, ang2, ang3, ang4, ang5;
    unsigned char unk_1A[10];
} HitData;

typedef struct {
    short a, b;
} Knock;
typedef struct {
    char a, b;
} Pair;
typedef struct {
    char pad[0x7B8C];
    HitData *hit[2];
} Tab;
typedef struct {
    short unk_0[16];
    unsigned short code;
} Info;
typedef struct {
    Knock k;
    int unk_4;
} KnockRow;

extern void fighter_set_push_mode_from_flags(Fighter *f, unsigned int v);
extern void fighter_set_node_flag_bits(Fighter *f, unsigned int v);
extern void motion_events_begin(Fighter *f);
extern void fighter_reset_run_buildup(Fighter *f);
extern float math_fixed12_to_float(int a);
extern void practice_set_attack_type(Fighter *f, void *hit, int hold);
extern int g_match_rule;
extern int g_main_player_side;
extern KnockRow g_attack_swing_angle_table[];
extern char g_empty_move_header[];
char *move_get_header(Fighter *f, int v);
void fighter_set_hit_node_mask(Fighter *f, unsigned int mask, int blend);

#define ANGLE(b) (((b) << 4 << 20) >> 20)

#pragma inline(move_kind, move_no)
static int move_kind(int move)
{
    return (move & SC_MOVE_BANK_MASK) >> SC_MOVE_BANK_SHIFT;
}

static int move_no(int move)
{
    return move & SC_MOVE_NUMBER_MASK;
}

/* Sizes of the entries in the tables of a move set. */
#define CANCEL_BYTES 12
#define LINK_BYTES 8
#define THROW_BYTES 4
#define MOVE_HEADER_BYTES 32
#define HEADER_MOTION_OFFSET 8
#define KNOCKBACKS 5

/* A header's attack index: nothing, an attack or a throw. */
#define NO_ATTACK 0xffff
#define FIRST_THROW 0xc000
#define HOLD_POWER_SCALE 1.5f
#define HOLD_LEVEL_SCALE 4.0f
#define SWING_SHIFT 27

/* Limbs that hit: groups of the attack's hit shapes, and the bits of attack_limbs they set. */
#define SHAPES_LIMB_1 0x280000
#define SHAPES_LIMB_2 0x500000
#define SHAPES_LIMB_4 0x25040
#define SHAPES_LIMB_8 0x4a080
#define SHAPES_LIMB_16 0x510
#define SHAPES_LIMB_32 0xa20
#define LIMB_4 4
#define LIMB_8 8
#define LIMB_16 16
#define LIMB_32 32
#define LIMB_64 64
#define CONTACT_BLEND_SHAPE_BIT 0x80000
#define NEXT_MOVE_FLAG 0x800
#define TARGET_SHAPES 0xff80ffff
#define HIT_NODES 25

/* Makes a move the current one for its data: header, cancel rules and links, plus the attack or throw it carries. An
 * attack brings its swing direction, knockback for the five kinds of hit and the limbs that can hit; a throw replaces
 * the attack data with its own. "start" is 0 when only the data is wanted and the motion goes on. */
void fighter_load_move_header(Fighter *f, int move, int start)
{
    register int bank;
    register MoveHead *header;
    Step *step;
    int i, throw_base;
    register int hit_index;

    {
        int id = move;

        f->move_bank = bank = (id & SC_MOVE_BANK_MASK) >> SC_MOVE_BANK_SHIFT;
    }
    f->current_bank_data = f->move_bank_data[bank];
    f->move_number = move_no(move);
    f->header_only = 1 - start;
    header = (MoveHead *)(f->move_header = (unsigned char *)move_get_header(f, move));
    f->cancel_rules = f->cancel_tables[bank] + header->link * CANCEL_BYTES;
    f->link = (Link *)(f->link_tables[bank] + header->span * LINK_BYTES);
    if (start)
        motion_events_begin(f);
    f->attack_phase = SC_ATTACK_IDLE;
    f->attack_mask = 0;
    f->attack_result = -1;
    f->attack_limbs = 0;
    f->mission_hit_count = 0;
    step = f->next_step;
    for (i = 0; i < KNOCKBACKS; i++, step++) {
        step->power = 0;
        step->angle = 0;
        step->turn = 0;
    }
    if (0) {
        int d0, d1;
        d0 = f->lock_guard_height;
        f->hit_locks_guard_height = d0;
        f->attack_stance_rule = d0;
        d1 = f->script_counter;
        f->hit_stance_rule = d1;
        f->move_stance_rule = d1;
    } /* SHC regalloc barrier */
    /* What the move does to the opponent: 0xFFFF is nothing, 0xC000 and up are throws. */
    hit_index = header->hit;
    if (hit_index != NO_ATTACK) {
        fighter_reset_run_buildup(f);
        throw_base = FIRST_THROW;
        if (hit_index < throw_base) {
            HitData *hit;
            unsigned int flags;
            int limbs;
            register KnockRow *swing_angle;

            hit = (HitData *)(f->attack = (char *)(((Tab *)f)->hit[bank] + hit_index));
            f->attack_phase = SC_ATTACK_STARTUP;
            f->attack_started = 0;
            f->throw_data = 0;
            f->unk_7E78 = -1;
            f->unk_7D44 = 1.0f;
            switch (f->charge_state) {
            case SC_CHARGE_AURA_FADE:
                f->unk_7E78 = 0;
                break;
            case SC_CHARGE_AURA_HOLD:
                f->unk_7D44 = f->charge_level * HOLD_POWER_SCALE;
                f->charge_power = (int)(f->charge_level * HOLD_LEVEL_SCALE > 1.0f
                                            ? 1.0f
                                            : f->charge_level * HOLD_LEVEL_SCALE);
                break;
            }
            f->attack_swing = hit->flags >> SWING_SHIFT;
            swing_angle = &g_attack_swing_angle_table[f->attack_swing];
            f->attack_swing_pitch = math_fixed12_to_float(swing_angle->k.a);
            f->attack_swing_yaw = math_fixed12_to_float(swing_angle->k.b);
            f->next_step[0].turn = f->next_step[3].turn = f->next_step[4].turn = ANGLE(hit->ang0);
            f->next_step[0].angle = f->next_step[3].angle = f->next_step[4].angle =
                ANGLE(hit->ang1);
            f->next_step[1].turn = ANGLE(hit->ang2);
            f->next_step[1].angle = ANGLE(hit->ang3);
            f->next_step[2].turn = ANGLE(hit->ang4);
            f->next_step[2].angle = ANGLE(hit->ang5);
            f->next_step[0].power = hit->time[0] * 2 + ((short *)f->profile)[52];
            f->next_step[1].power = hit->time[1] * 2;
            f->next_step[2].power = hit->time[2] * 2;
            f->next_step[3].power = hit->time[3] * 2 + ((short *)f->profile)[53];
            f->next_step[4].power = hit->time[4] * 2;
            flags = hit->flags;
            limbs = 0;
            if (flags & SHAPES_LIMB_1)
                limbs = 1;
            if (flags & SHAPES_LIMB_2)
                limbs |= 2;
            if (flags & SHAPES_LIMB_4)
                limbs |= LIMB_4;
            if (flags & SHAPES_LIMB_8)
                limbs |= LIMB_8;
            if (flags & SHAPES_LIMB_16)
                limbs |= LIMB_16;
            if (flags & SHAPES_LIMB_32)
                limbs |= LIMB_32;
            if (flags & 1)
                limbs |= LIMB_64;
            f->attack_limbs = limbs;
            if (g_match_rule == SC_RULE_PRACTICE)
                practice_set_attack_type(f, hit, 0);
        } else {
            f->throw_data = f->throw_tables[bank] + (hit_index - throw_base) * THROW_BYTES;
            f->throw_role = SC_THROW_ATTACKER;
            f->reaction_moves_standing = 0;
            f->reaction_moves_lying = 0;
            f->reaction_moves_guard = 0;
            f->attack = (char *)f->throw_attack;
            *(int *)f->attack = 2;
            f->attack[4] = f->throw_data[0];
            ((HitData *)f->attack)->stats[6] = ((Pair *)f->throw_data)->b;
            if (g_match_rule == SC_RULE_PRACTICE && g_main_player_side == f->side)
                practice_set_attack_type(f, f->attack, 1);
        }
        f->attack_damage = (float)((unsigned char *)f->attack)[4] *
                           math_fixed12_to_float(((Info *)f->profile)->code);
    } else {
        f->attack = g_empty_move_header;
        f->throw_data = (char *)&g_empty_move_header;
        f->reaction_moves_standing = 0;
        f->reaction_moves_lying = 0;
        f->reaction_moves_guard = 0;
        f->attack_damage = 0.0f;
    }
    f->body_mask = ~header->mask;
    fighter_set_hit_node_mask(f, f->body_mask, 0);
    if (start) {
        if ((f->contact_blend_on = header->flags & SC_MOVE_FLAG_CONTACT_BLEND)) {
            f->contact_blend_on = 1;
            f->attack_mask |= CONTACT_BLEND_SHAPE_BIT;
        } else {
            f->contact_decay_time = 0;
            f->contact_blend_on = 0;
            f->contact_blend_step = 0.0f;
            f->contact_blend = 0.0f;
            f->blend_rate = 0.0f;
            f->unk_7B48 = 0;
            f->attack_mask &= ~CONTACT_BLEND_SHAPE_BIT;
        }
    }
}

int move_id_get_bank(int move)
{
    return (move & SC_MOVE_BANK_MASK) >> SC_MOVE_BANK_SHIFT;
}

int move_id_get_number(int move)
{
    return move & SC_MOVE_NUMBER_MASK;
}

#pragma inline(motion_id_get_pack, motion_id_get_number)
int motion_id_get_pack(int motion)
{
    return (motion & SC_MOVE_BANK_MASK) >> SC_MOVE_BANK_SHIFT;
}

int motion_id_get_number(int motion)
{
    return motion & SC_MOVE_NUMBER_MASK;
}

char *move_get_header(Fighter *f, int move)
{
    return f->move_headers[motion_id_get_pack(move)] +
           motion_id_get_number(move) * MOVE_HEADER_BYTES;
}

int move_get_motion_number(Fighter *f, int move)
{
    char *header = move_get_header(f, move);

    return motion_id_get_number(*(unsigned short *)(header + HEADER_MOTION_OFFSET));
}

int move_get_motion_pack(Fighter *f, int move)
{
    char *header = move_get_header(f, move);

    return f->motion_packs[motion_id_get_pack(*(unsigned short *)(header + HEADER_MOTION_OFFSET))];
}

int move_is_attack(Fighter *f, int move)
{
    MoveInfo *move_info;

    if (move == -1)
        return 0;
    move &= ~NEXT_MOVE_FLAG;
    move_info = (MoveInfo *)move_get_header(f, move);
    if (move_info->flags & SC_MOVE_FLAG_IS_ATTACK)
        return 1;
    if (move_info->attack == NO_ATTACK)
        return 0;
    return 1;
}

void fighter_set_hit_node_mask(Fighter *f, unsigned int mask, int blend)
{
    float *to, *from;
    unsigned int inv;
    int i, lim;

    f->target_mask = TARGET_SHAPES;
    if (mask) {
        from = &f->unk_0200;
        to = &f->unk_019C;
        inv = ~mask;
        fighter_set_push_mode_from_flags(f, inv);
        fighter_set_node_flag_bits(f, inv);
        for (i = 0; i < HIT_NODES; i++, to++, from++, mask >>= 1) {
            if (mask & 1)
                *to = *from;
            else
                *to = 0.0f;
        }
    }
}

/* Reactions, told apart by the flags of the move. */
#define FLAG_SECOND_KIND 0x8000000
#define FLAG_REACTION_5 0x1000000
#define MOVE_LYING_FACE_UP 0x1000
#define MOVE_LYING_FACE_DOWN 0x1001

int move_get_reaction_type(Fighter *f, int move)
{
    MoveInfo *move_info = (MoveInfo *)move_get_header(f, move);
    int type = motion_id_get_pack(move);
    int flags = move_info->flags;
    int kind;

    if (type == SC_MOVE_BANK_COMMON) {
        if (flags & SC_MOVE_FLAG_GUARD)
            kind = 2;
        else if (flags & SC_MOVE_FLAG_AIR_BITS)
            kind = -1;
        else if (flags & SC_MOVE_FLAG_IMPACT) {
            if (flags & FLAG_SECOND_KIND)
                kind = SC_REACTION_IMPACT_4;
            else
                kind = SC_REACTION_IMPACT_3;
        } else if (flags & FLAG_SECOND_KIND)
            kind = 6;
        else if (flags & FLAG_REACTION_5)
            kind = 5;
        else if (move == MOVE_LYING_FACE_UP || move == MOVE_LYING_FACE_DOWN)
            kind = SC_REACTION_LYING;
        else
            kind = 1;
    } else
        kind = 0;
    return kind;
}

/* Keeps the top four flag bits */
void fighter_set_node_flag_bits(Fighter *f, unsigned int flags)
{
    f->node_flag_bits = flags & (1u << 31 | 1u << 30 | 1u << 29 | 1u << 28);
}
