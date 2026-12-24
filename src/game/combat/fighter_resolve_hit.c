/* @unit 8c018e40-8c0197a0 -round=zero -speed */
/* Decides whether an incoming attack hits, is guarded or misses, then picks the reaction and works out the damage. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern int g_attack_guard_point_enabled, g_match_rule;
extern int rand(void);
extern int hitbox_find_contact_point(Fighter *f, int n, int *a, int *b);
extern float math_fixed12_to_float(int n);
extern float math_wrap_half_turn(float x);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void math_mtx_mul_rot(Mtx *a, Mtx *b, Mtx *out);
extern void math_vec3_normalize(float *v);
extern int move_id_get_number(int n);
extern int *move_get_header(Fighter *f, int n);
extern int mission_filter_hit(Fighter *f);
extern void fighter_force_move(Fighter *f, int n);
extern void fighter_start_move(Fighter *f, int n);
extern void fighter_calc_counter_scale(Fighter *f);
extern void noop_stub_hit_resolve(Fighter *f);
extern void fighter_reset_screen_dim(Fighter *f);
extern void fighter_update_opponent_angle(Fighter *f);
extern int mission_is_enemy_wave_rule(void);

typedef struct {
    int unk_0000;
    unsigned short move[8];
} MoveRow;

#define FLOAT_2_31 2147483648.0f /* converts to unsigned by hand */
#define FLOAT_2_32 4294967296.0f
#define UNGUARDABLE_POWER 15
#define GUARD_BITS 0x38
#define RAND_TO_FALL_MOVE 0.000213623046875f /* one of seven moves */
#define FIRST_FALL_MOVE 4098.0f

#pragma inline(scale_uint)
static void scale_uint(unsigned int *p, float k)
{
    float x = (float)*p * k;

    *p = (int)(x > FLOAT_2_31 ? x + -FLOAT_2_32 : x);
}

#pragma inline(scale_all)
static void scale_all(unsigned int *p, float k)
{
    scale_uint(p + 0, k);
    scale_uint(p + 2, k);
    scale_uint(p + 4, k);
    scale_uint(p + 6, k);
    scale_uint(p + 8, k);
}

/* How fast a hit turns a fighter that is in the air. */
#define SWING_ADD_X_BIT 4
#define SWING_SUB_X_BIT 8
#define SWING_SLOW_SPIN_BIT 16
#define TUMBLE_SPIN 0.02f
#define TUMBLE_SLOW_SPIN 0.015f
#define REACTION_SECTORS 4
#define REPELLED_BY_MISSION_MOVE 0x1241
#define HIT_KIND_LYING 4
#define HIT_KIND_GUARDED 3
#define HEADER_FLAGS_KIND_1 0x100200

/* Decides what an incoming attack does to a fighter. It can miss (wrong height, too late, no contact), be guarded or
 * hit; in the air almost everything hits and sends the body tumbling. The attacker's tables then give the reaction
 * move for the side that was hit, and the damage, stun and knockback are scaled by the kind of counter. */
void fighter_resolve_hit(Fighter *f)
{
    register Fighter *opp = f->opponent;
    int code_or_move;
    int guarding;
    int kind;
    int side;
    unsigned short *moves;
    int in_air;
    float power;
    float start;
    float scale;
    float quarter_turn;

    if (f->incoming_attack_phase != SC_ATTACK_ACTIVE)
        goto fail;
    switch (f->ringout_phase) {
    case SC_RINGOUT_FALL_MOVE:
        goto fail;
    case SC_RINGOUT_TEETERING:
        goto fail;
    }
    /* The shapes have to touch. */
    if (hitbox_find_contact_point(f, f->incoming_attack_mask, f->contact_point, &f->contact_bone) ==
        0)
        goto fail;
    code_or_move = f->incoming_attack_code;
    if (opp->attack_power >= UNGUARDABLE_POWER)
        code_or_move &= ~GUARD_BITS;
    guarding = f->guard;
    if (g_attack_guard_point_enabled && f->guard_point && !f->back_turned && !f->control_type &&
        ((!f->crouching && f->stick.i_7898 == 0) || (f->crouching && f->stick.i_7898 == 2)))
        guarding |= 1;
    if (f->lying)
        power = ((unsigned char *)f->incoming_attack)[10];
    else
        power = ((unsigned char *)f->incoming_attack)[8];
    start = 0.0f;
    scale = 1.0f;

    if ((code_or_move & SC_HITS_ACTIVE_ONLY) && f->outside_active_frames == 0)
        goto fail;
    /* In the air: pick a random fall and spin the body the way the weapon swung. */
    in_air = f->airborne || f->ringout_phase >= SC_RINGOUT_FALLING || f->air_flags;
    if (in_air) {
        math_wrap_half_turn(math_fixed12_to_float(f->step[2].turn));
        math_wrap_half_turn(math_fixed12_to_float((int)(f->step[2].angle + f->incoming_heading)));
        if (!(code_or_move & SC_HITS_AIRBORNE) && f->air_flags == 0)
            goto fail;
        if (0)
            f->incoming_damage = quarter_turn; /* SHC regalloc barrier */
        if (0)
            f->counter_flags = f->lying; /* SHC regalloc barrier */
        code_or_move = (int)((rand() & SC_RAND_MAX) * RAND_TO_FALL_MOVE + FIRST_FALL_MOVE);
        if (0) {
            f->incoming_damage = scale;
            f->incoming_damage = scale;
            f->incoming_damage = scale;
            f->incoming_damage = scale;
            f->incoming_damage = scale;
        } /* SHC regalloc barrier */
        f->mtx_394 = *f->root_matrix;
        f->mtx_354 = f->last_pose_matrices[1].cur;
        quarter_turn = SC_QUARTER_TURN;
        if (0)
            quarter_turn = scale; /* SHC regalloc barrier */
        {
            Mtx turn;

            math_mtx_rot_zyx(&turn, 0.0f, quarter_turn, 0.0f);
            math_mtx_mul_rot(&f->mtx_354, &turn, &f->mtx_354);
        }
        {
            Vec4 push;
            Mtx turn;
            int pad;
            float k;
            Vec4 *spin;

            push.x = push.y = push.z = 0.0f;
            spin = (Vec4 *)&f->tumble_spin_x;
            pad = opp->attack_swing;
            if (pad & 1)
                push.y += 1.0f;
            if (pad & 2)
                push.y -= 1.0f;
            if (pad & SWING_ADD_X_BIT)
                push.x += 1.0f;
            if (pad & SWING_SUB_X_BIT)
                push.x -= 1.0f;
            push.z = -1.0f;
            math_mtx_rot_zyx(&turn, 0.0f, opp->heading + quarter_turn, 0.0f);
            ld_ext((float(*)[4]) & turn);
            ftrv((float *)&push, (float *)spin);
            math_vec3_normalize((float *)spin);
            k = TUMBLE_SPIN;
            if (pad & SWING_SLOW_SPIN_BIT)
                k = TUMBLE_SLOW_SPIN;
            spin->x *= k;
            spin->y *= k;
            spin->z *= k;
        }
        if (0) {
            register int d0 = f->counter_flags;
            f->counter_flags = 16;
            f->counter_flags = 8;
            f->incoming_damage = 1.0f;
            side = 0;
            f->counter_flags = d0;
        } /* SHC regalloc barrier */
        if (f->ringout_phase >= SC_RINGOUT_FALLING) {
            f->ringout_phase = SC_RINGOUT_TUMBLING;
            f->last_move_number = move_id_get_number(code_or_move);
        }
    } else {
        int guard_standing, hits_crouching, hits_standing, guard_crouching;

        hits_crouching = code_or_move & SC_HITS_CROUCHING;
        if (0)
            ; /* SHC regalloc barrier */
        guard_crouching = code_or_move & SC_HITS_GUARD_CROUCHING;
        hits_standing = code_or_move & SC_HITS_STANDING;
        guard_standing = code_or_move & SC_HITS_GUARD_STANDING;
        if (f->lying) {
            moves = (unsigned short *)opp->reaction_moves_lying;
            if (f->lying_side >= 0)
                side = 0;
            else
                side = REACTION_SECTORS;
            if (code_or_move & SC_HITS_LYING) {
                if (guarding) {
                    if (f->crouching) {
                        side = REACTION_SECTORS;
                        if (hits_crouching) {
                            if (guard_crouching)
                                goto guard;
                        }
                    } else {
                        side = 0;
                        if (hits_standing) {
                            if (guard_standing)
                                goto guard;
                        }
                    }
                }
            } else
                goto fail;
        } else {
            moves = (unsigned short *)opp->reaction_moves_standing;
            if (f->crouching) {
                side = REACTION_SECTORS;
                if (!hits_crouching)
                    goto fail;
                if (guarding) {
                    if (0) {
                        {
                            int t = f->counter_flags;
                            f->counter_flags = hits_crouching + hits_standing + guard_crouching +
                                               hits_standing + hits_crouching;
                            f->counter_flags = t;
                        }
                    } /* SHC regalloc barrier */
                    if (guard_crouching)
                        goto guard;
                }
            } else {
                side = 0;
                if (!hits_standing)
                    goto fail;
                if (guarding) {
                    if (0)
                        f->counter_flags = f->lying; /* SHC regalloc barrier */
                    if (guard_standing)
                        goto guard;
                }
            }
        }
        code_or_move = moves[f->hit_sector + side];
    }
    if (0)
        f->counter_flags = moves[0]; /* SHC regalloc barrier */
    if (0)
        f->counter_flags = moves[0]; /* SHC regalloc barrier */
    if (0)
        f->counter_flags = moves[0]; /* SHC regalloc barrier */
    if (0)
        f->counter_flags = moves[0]; /* SHC regalloc barrier */

    /* A mission can turn the hit away or against the attacker. */
    if (g_match_rule == SC_RULE_MISSION) {
        switch (mission_filter_hit(f)) {
        case -1:
            fighter_force_move(opp, REPELLED_BY_MISSION_MOVE);
            return;
        case 1:
            f->incoming_damage = 0.0f;
            break;
        case 2:
            return;
        }
    }

    if (f->queued_move) {
        fighter_start_move(f, f->queued_move);
        opp->attack_phase = SC_ATTACK_IDLE;
        return;
    }

    /* It is a hit: count it and find the reaction. */
    f->combo_count++;
    if (in_air)
        f->air_combo_count++;
    f->start_frame = start;
    if (f->throw_role == SC_THROW_VICTIM)
        f->throw_role = SC_THROW_NONE;
    if (in_air) {
        kind = 2;
    } else if (f->lying) {
        kind = HIT_KIND_LYING;
    } else {
        kind = 0;
        {
            int *p = move_get_header(f, code_or_move);

            if (*p & HEADER_FLAGS_KIND_1)
                kind = 1;
        }
    }

    fighter_calc_counter_scale(f);
    if (f->counter_kind != SC_COUNTER_NONE && f->lying == 0 && !in_air) {
        int turn = ((MoveRow *)f->counter_entry)->move[f->hit_sector + side];

        if (turn) {
            code_or_move = turn;
            {
                int *p = move_get_header(f, code_or_move);

                if (*p & HEADER_FLAGS_KIND_1)
                    kind = 1;
            }
        }
    }
    goto done;
/* It is guarded: the move for a standing or a crouching guard, and no counter. */
guard : {
    int k;

    if (f->crouching)
        k = 1;
    else
        k = 0;
    code_or_move = ((unsigned short *)opp->reaction_moves_guard)[k];
}
    power = ((unsigned char *)f->incoming_attack)[9];
    kind = HIT_KIND_GUARDED;
    f->counter_kind = SC_COUNTER_NONE;
    f->damage_multiplier = f->stun_multiplier = f->push_multiplier = 1.0f;
    if (0) {
        f->incoming_damage = scale;
        f->damage = scale;
    } /* SHC regalloc barrier */
done:
    /* Work out damage, stun and knockback. */
    noop_stub_hit_resolve(f);
    fighter_reset_screen_dim(f);
    if (f->charge_state) {
        if (f->charge_state < SC_CHARGE_AURA_RISE) {
            if (0)
                f->counter_flags = f->lying; /* SHC regalloc barrier */
            f->charge_state = SC_CHARGE_RELEASED;
        } else {
            if (0)
                f->counter_flags = f->lying; /* SHC regalloc barrier */
            f->charge_state = SC_CHARGE_RELEASED;
        }
        f->charge_level = 0.0f;
    }

    f->hit_locks_guard_height = opp->lock_guard_height;
    f->hit_stance_rule = opp->attack_stance_rule;
    f->angle = f->body_angle;
    fighter_update_opponent_angle(f);
    f->knockback_index = kind;
    f->damage = f->incoming_damage * opp->attack_scale * f->defense_scale;
    f->stun_power = power;
    f->down_power = ((unsigned char *)f->incoming_attack)[10];
    {
        unsigned int *p = (unsigned int *)f->step;
        float k = f->push_multiplier;

        p[0] = (unsigned)(p[0] * k);
        p[2] = (unsigned)(p[2] * k);
        p[4] = (unsigned)(p[4] * k);
        p[6] = (unsigned)(p[6] * k);
        p[8] = (unsigned)(p[8] * k);
    }
    f->damage = f->damage * f->damage_multiplier;
    f->stun_power = f->stun_power * f->stun_multiplier;
    if (0) {
        f->counter_flags = side;
        f->incoming_damage = 0.0f;
        f->damage = 0.0f;
        f->incoming_damage = quarter_turn;
        f->incoming_damage = quarter_turn;
    } /* SHC regalloc barrier */
    f->unk_7A98 = 0;
    f->reaction_move = code_or_move;
    f->speed = scale;
    f->base_speed = scale;
    if (mission_is_enemy_wave_rule()) {
        opp->attack_result = -2;
        f->counter_flags = 0;
    } else {
        opp->attack_result = 1;
    }
    return;
fail:
    if (f->queued_move)
        f->order_count = 0;
}
