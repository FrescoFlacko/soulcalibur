/* @unit 8c01e6a0-8c01eee0 @fill NOP:00 -round=zero -speed */
#include "game/battle.h"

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

typedef struct { short a, b; } Knock;
typedef struct { char a, b; } Pair;
typedef struct { char pad[0x7B8C]; HitData *hit[2]; } Tab;
typedef struct { short unk_0[16]; unsigned short code; } Info;
typedef struct { Knock k; int unk_4; } KnockRow;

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
static int move_kind(int v)
{
    return (v & 0x7000) >> 12;
}

static int move_no(int v)
{
    return v & 0xfff;
}

void fighter_load_move_header(Fighter *f, int v, int start)
{
    register int kind;
    register MoveHead *mv;
    Step *st;
    int i, lim;
    register int n;

    {
        int w = v;

        f->move_bank = kind = (w & 0x7000) >> 12;
    }
    f->current_bank_data = f->move_bank_data[kind];
    f->move_number = move_no(v);
    f->header_only = 1 - start;
    mv = (MoveHead *)(f->move_header = (unsigned char *)move_get_header(f, v));
    f->cancel_rules = f->cancel_tables[kind] + mv->link * 12;
    f->link = (Link *)(f->link_tables[kind] + mv->span * 8);
    if (start)
        motion_events_begin(f);
    f->attack_phase = 0;
    f->attack_mask = 0;
    f->attack_result = -1;
    f->attack_limbs = 0;
    f->mission_hit_count = 0;
    st = f->next_step;
    for (i = 0; i < 5; i++, st++) {
        st->power = 0;
        st->angle = 0;
        st->turn = 0;
    }
    if (0) { int d0, d1; d0 = f->lock_guard_height; f->hit_locks_guard_height = d0; f->attack_stance_rule = d0; d1 = f->script_counter; f->hit_stance_rule = d1; f->move_stance_rule = d1; } /* SHC regalloc barrier */
    n = mv->hit;
    if (n != 0xffff) {
        fighter_reset_run_buildup(f);
        lim = 0xc000;
        if (n < lim) {
            HitData *hit;
            unsigned int flags;
            int bits;
            register KnockRow *k;

            hit = (HitData *)(f->attack = (char *)(((Tab *)f)->hit[kind] + n));
            f->attack_phase = 1;
            f->attack_started = 0;
            f->throw_data = 0;
            f->unk_7E78 = -1;
            f->unk_7D44 = 1.0f;
            switch (f->charge_state) {
            case 7:
                f->unk_7E78 = 0;
                break;
            case 8:
                f->unk_7D44 = f->charge_level * 1.5f;
                f->charge_power = (int)(f->charge_level * 4.0f > 1.0f ? 1.0f : f->charge_level * 4.0f);
                break;
            }
            f->attack_swing = hit->flags >> 27;
            k = &g_attack_swing_angle_table[f->attack_swing];
            f->attack_swing_pitch = math_fixed12_to_float(k->k.a);
            f->attack_swing_yaw = math_fixed12_to_float(k->k.b);
            f->next_step[0].turn = f->next_step[3].turn = f->next_step[4].turn = ANGLE(hit->ang0);
            f->next_step[0].angle = f->next_step[3].angle = f->next_step[4].angle = ANGLE(hit->ang1);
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
            bits = 0;
            if (flags & 0x280000)
                bits = 1;
            if (flags & 0x500000)
                bits |= 2;
            if (flags & 0x25040)
                bits |= 4;
            if (flags & 0x4a080)
                bits |= 8;
            if (flags & 0x510)
                bits |= 16;
            if (flags & 0xa20)
                bits |= 32;
            if (flags & 1)
                bits |= 64;
            f->attack_limbs = bits;
            if (g_match_rule == 6)
                practice_set_attack_type(f, hit, 0);
        } else {
            f->throw_data = f->throw_tables[kind] + (n - lim) * 4;
            f->throw_role = 1;
            f->reaction_moves_standing = 0;
            f->reaction_moves_lying = 0;
            f->reaction_moves_guard = 0;
            f->attack = (char *)f->throw_attack;
            *(int *)f->attack = 2;
            f->attack[4] = f->throw_data[0];
            ((HitData *)f->attack)->stats[6] = ((Pair *)f->throw_data)->b;
            if (g_match_rule == 6 && g_main_player_side == f->side)
                practice_set_attack_type(f, f->attack, 1);
        }
        f->attack_damage = (float)((unsigned char *)f->attack)[4] * math_fixed12_to_float(((Info *)f->profile)->code);
    } else {
        f->attack = g_empty_move_header;
        f->throw_data = (char *)&g_empty_move_header;
        f->reaction_moves_standing = 0;
        f->reaction_moves_lying = 0;
        f->reaction_moves_guard = 0;
        f->attack_damage = 0.0f;
    }
    f->body_mask = ~mv->mask;
    fighter_set_hit_node_mask(f, f->body_mask, 0);
    if (start) {
        if ((f->contact_blend_on = mv->flags & 0x100)) {
            f->contact_blend_on = 1;
            f->attack_mask |= 0x80000;
        } else {
            f->contact_decay_time = 0;
            f->contact_blend_on = 0;
            f->contact_blend_step = 0.0f;
            f->contact_blend = 0.0f;
            f->blend_rate = 0.0f;
            f->unk_7B48 = 0;
            f->attack_mask &= ~0x80000;
        }
    }
}

int move_id_get_bank(int v)
{
    return (v & 0x7000) >> 12;
}

int move_id_get_number(int v)
{
    return v & 0xfff;
}

#pragma inline(motion_id_get_pack, motion_id_get_number)
int motion_id_get_pack(int v)
{
    return (v & 0x7000) >> 12;
}

int motion_id_get_number(int v)
{
    return v & 0xfff;
}

char *move_get_header(Fighter *f, int v)
{
    return f->move_headers[motion_id_get_pack(v)] + motion_id_get_number(v) * 32;
}

int move_get_motion_number(Fighter *f, int v)
{
    char *p = move_get_header(f, v);

    return motion_id_get_number(*(unsigned short *)(p + 8));
}

int move_get_motion_pack(Fighter *f, int v)
{
    char *p = move_get_header(f, v);

    return f->motion_packs[motion_id_get_pack(*(unsigned short *)(p + 8))];
}

int move_is_attack(Fighter *f, int v)
{
    MoveInfo *mv;

    if (v == -1)
        return 0;
    v &= ~0x800;
    mv = (MoveInfo *)move_get_header(f, v);
    if (mv->flags & 0x20000000)
        return 1;
    if (mv->attack == 0xffff)
        return 0;
    return 1;
}

void fighter_set_hit_node_mask(Fighter *f, unsigned int mask, int blend)
{
    float *to, *from;
    unsigned int inv;
    int i, lim;

    f->target_mask = 0xff80ffff;
    if (mask) {
        from = &f->unk_0200;
        to = &f->unk_019C;
        inv = ~mask;
        fighter_set_push_mode_from_flags(f, inv);
        fighter_set_node_flag_bits(f, inv);
        for (i = 0; i < 25; i++, to++, from++, mask >>= 1) {
            if (mask & 1)
                *to = *from;
            else
                *to = 0.0f;
        }
    }
}

int move_get_reaction_type(Fighter *f, int v)
{
    MoveInfo *mv = (MoveInfo *)move_get_header(f, v);
    int type = motion_id_get_pack(v);
    int flags = mv->flags;
    int kind;

    if (type == 1) {
        if (flags & 64)
            kind = 2;
        else if (flags & 0x100200)
            kind = -1;
        else if (flags & 0x2000) {
            if (flags & 0x8000000)
                kind = 4;
            else
                kind = 3;
        } else if (flags & 0x8000000)
            kind = 6;
        else if (flags & 0x1000000)
            kind = 5;
        else if (v == 0x1000 || v == 0x1001)
            kind = 7;
        else
            kind = 1;
    } else
        kind = 0;
    return kind;
}

/* Keeps the top four flag bits */
void fighter_set_node_flag_bits(Fighter *f, unsigned int v)
{
    f->node_flag_bits = v & (1u << 31 | 1u << 30 | 1u << 29 | 1u << 28);
}
