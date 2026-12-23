/* @unit 8c018e40-8c0197a0 -round=zero -speed */
#include "game/battle.h"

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

typedef struct { int unk_0000; unsigned short move[8]; } MoveRow;

#pragma inline(scale_uint)
static void scale_uint(unsigned int *p, float k)
{
    float x = (float)*p * k;

    *p = (int)(x > 2147483648.0f ? x + -4294967296.0f : x);
}

#pragma inline(scale_all)
static void scale_all(unsigned int *p, float k)
{
    scale_uint(p + 0, k); scale_uint(p + 2, k); scale_uint(p + 4, k); scale_uint(p + 6, k); scale_uint(p + 8, k);
}

void fighter_resolve_hit(Fighter *f)
{
    register Fighter *g = f->opponent;
    int n; int bits;
    int kind; int side;
    unsigned short *moves;
    int big;
    float power;
    float start; float scale;
    float h;

    if (f->incoming_attack_phase != 2)
        goto fail;
    switch (f->ringout_phase) {
    case 5:
        goto fail;
    case 1:
        goto fail;
    }
    if (hitbox_find_contact_point(f, f->incoming_attack_mask, f->contact_point, &f->contact_bone) == 0)
        goto fail;
    n = f->incoming_attack_code;
    if (g->attack_power >= 15)
        n &= ~0x38;
    bits = f->guard;
    if (g_attack_guard_point_enabled && f->guard_point && !f->back_turned && !f->control_type
        && ((!f->crouching && f->stick.i_7898 == 0) || (f->crouching && f->stick.i_7898 == 2)))
        bits |= 1;
    if (f->lying)
        power = ((unsigned char *)f->incoming_attack)[10];
    else
        power = ((unsigned char *)f->incoming_attack)[8];
    start = 0.0f;
    scale = 1.0f;

    if ((n & 0x80) && f->outside_active_frames == 0)
        goto fail;
    big = f->airborne || f->ringout_phase >= 2 || f->air_flags;
    if (big) {
        math_wrap_half_turn(math_fixed12_to_float(f->step[2].turn));
        math_wrap_half_turn(math_fixed12_to_float((int)(f->step[2].angle + f->incoming_heading)));
        if (!(n & 0x40) && f->air_flags == 0)
            goto fail;
        if (0) f->incoming_damage = h; /* SHC regalloc barrier */
        if (0) f->counter_flags = f->lying;
        n = (int)((rand() & 0x7fff) * 0.000213623046875f + 4098.0f);
        if (0) { f->incoming_damage = scale; f->incoming_damage = scale; f->incoming_damage = scale; f->incoming_damage = scale; f->incoming_damage = scale; } /* SHC regalloc barrier */
        f->mtx_394 = *f->root_matrix;
        f->mtx_354 = f->last_pose_matrices[1].cur;
        h = 0.25f;
        if (0) h = scale; /* SHC regalloc barrier */
        {
            Mtx m;

            math_mtx_rot_zyx(&m, 0.0f, h, 0.0f);
            math_mtx_mul_rot(&f->mtx_354, &m, &f->mtx_354);
        }
        {
            Vec4 v;
            Mtx m;
            int pad;
            float k;
            Vec4 *d;

            v.x = v.y = v.z = 0.0f;
            d = (Vec4 *)&f->tumble_spin_x;
            pad = g->attack_swing;
            if (pad & 1)
                v.y += 1.0f;
            if (pad & 2)
                v.y -= 1.0f;
            if (pad & 4)
                v.x += 1.0f;
            if (pad & 8)
                v.x -= 1.0f;
            v.z = -1.0f;
            math_mtx_rot_zyx(&m, 0.0f, g->heading + h, 0.0f);
            ld_ext((float (*)[4])&m);
            ftrv((float *)&v, (float *)d);
            math_vec3_normalize((float *)d);
            k = 0.02f;
            if (pad & 16)
                k = 0.015f;
            d->x *= k;
            d->y *= k;
            d->z *= k;
        }
        if (0) { register int d0 = f->counter_flags; f->counter_flags = 16; f->counter_flags = 8; f->incoming_damage = 1.0f; side = 0; f->counter_flags = d0; } /* SHC regalloc barrier */
        if (f->ringout_phase >= 2) {
            f->ringout_phase = 3;
            f->last_move_number = move_id_get_number(n);
        }
    } else {
        int b8, b2, b1, b16;

        b2 = n & 2;
        if (0) ; /* SHC regalloc barrier */
        b16 = n & 16;
        b1 = n & 1;
        b8 = n & 8;
        if (f->lying) {
            moves = (unsigned short *)g->reaction_moves_lying;
            if (f->lying_side >= 0)
                side = 0;
            else
                side = 4;
            if (n & 4) {
                if (bits) {
                    if (f->crouching) {
                        side = 4;
                        if (b2) {
                            if (b16)
                                goto guard;
                        }
                    } else {
                        side = 0;
                        if (b1) {
                            if (b8)
                                goto guard;
                        }
                    }
                }
            } else
                goto fail;
        } else {
            moves = (unsigned short *)g->reaction_moves_standing;
            if (f->crouching) {
                side = 4;
                if (!b2)
                    goto fail;
                if (bits) {
                    if (0) { { int t = f->counter_flags; f->counter_flags = b2 + b1 + b16 + b1 + b2; f->counter_flags = t; } } /* SHC regalloc barrier */
                    if (b16)
                        goto guard;
                }
            } else {
                side = 0;
                if (!b1)
                    goto fail;
                if (bits) {
                    if (0) f->counter_flags = f->lying; /* SHC regalloc barrier */
                    if (b8)
                        goto guard;
                }
            }
        }
        n = moves[f->hit_sector + side];
    }
    if (0) f->counter_flags = moves[0]; /* SHC regalloc barrier */
    if (0) f->counter_flags = moves[0];
    if (0) f->counter_flags = moves[0];
    if (0) f->counter_flags = moves[0];

    if (g_match_rule == 8) {
        switch (mission_filter_hit(f)) {
        case -1:
            fighter_force_move(g, 0x1241);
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
        g->attack_phase = 0;
        return;
    }

    f->combo_count++;
    if (big)
        f->air_combo_count++;
    f->start_frame = start;
    if (f->throw_role == -1)
        f->throw_role = 0;
    if (big) {
        kind = 2;
    } else if (f->lying) {
        kind = 4;
    } else {
        kind = 0;
        {
            int *p = move_get_header(f, n);

            if (*p & 0x100200)
                kind = 1;
        }
    }

    fighter_calc_counter_scale(f);
    if (f->counter_kind != -1 && f->lying == 0 && !big) {
        int m = ((MoveRow *)f->counter_entry)->move[f->hit_sector + side];

        if (m) {
            n = m;
            {
                int *p = move_get_header(f, n);

                if (*p & 0x100200)
                    kind = 1;
            }
        }
    }
    goto done;
guard:
    {
        int k;

        if (f->crouching)
            k = 1;
        else
            k = 0;
        n = ((unsigned short *)g->reaction_moves_guard)[k];
    }
    power = ((unsigned char *)f->incoming_attack)[9];
    kind = 3;
    f->counter_kind = -1;
    f->damage_multiplier = f->stun_multiplier = f->push_multiplier = 1.0f;
    if (0) { f->incoming_damage = scale; f->damage = scale; } /* SHC regalloc barrier */
done:
    noop_stub_hit_resolve(f);
    fighter_reset_screen_dim(f);
    if (f->charge_state) {
        if (f->charge_state < 6) {
            if (0) f->counter_flags = f->lying; /* SHC regalloc barrier */
            f->charge_state = 3;
        } else {
            if (0) f->counter_flags = f->lying; /* SHC regalloc barrier */
            f->charge_state = 3;
        }
        f->charge_level = 0.0f;
    }

    f->hit_locks_guard_height = g->lock_guard_height;
    f->hit_stance_rule = g->attack_stance_rule;
    f->angle = f->body_angle;
    fighter_update_opponent_angle(f);
    f->knockback_index = kind;
    f->damage = f->incoming_damage * g->attack_scale * f->defense_scale;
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
    if (0) { f->counter_flags = side; f->incoming_damage = 0.0f; f->damage = 0.0f; f->incoming_damage = h; f->incoming_damage = h; } /* SHC regalloc barrier */
    f->unk_7A98 = 0;
    f->reaction_move = n;
    f->speed = scale;
    f->base_speed = scale;
    if (mission_is_enemy_wave_rule()) {
        g->attack_result = -2;
        f->counter_flags = 0;
    } else {
        g->attack_result = 1;
    }
    return;
fail:
    if (f->queued_move)
        f->order_count = 0;
}
