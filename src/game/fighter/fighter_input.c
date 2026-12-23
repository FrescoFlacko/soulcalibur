/* @unit 8c012aa0-8c013aa0 -round=zero -speed */
#include "game/battle.h"

extern GameState g_match;
extern Tape g_battle_mode_work;
extern float g_hit_shake_amplitude_table[];
extern float g_wind_sway_scale;
extern void wind_update_fighter_gust(Hit *hit);
extern int g_input_direction_table[16];
extern int g_input_direction_table_mirrored[16];
extern unsigned short *g_input_command_table[];
extern void fighter_load_move_header(Fighter *p0, int n1, int n2);
extern short g_push_mode_table[];
extern int g_mission_max_attack_level[];
extern int attack_get_height_class(int n);
extern void fighter_set_hit_node_mask(Fighter *f, int a, int b);
extern float g_air_combo_damage_table[];
extern float math_fixed12_to_float(int angle);

void input_history_clear(Fighter *f, int v);

void hit_shake_setup(Fighter *f, Hit *hit, int code, int flip)
{
    int kind = (code >> 4) & 15;
    int lo = 15 & code;
    register int h = (unsigned char)(code >> 8);
    float hi = h;
    float y = f->angle;
    Fighter *who;

    if (flip)
        who = f->opponent;
    else
        who = f;
    hit->kind = kind;
    hit->time = hi;
    hit->level = 1.0f;
    hit->amplitude = g_hit_shake_amplitude_table[lo];
    switch (kind) {
    case 0:
        break;
    case 1:
        hit->pitch = 0.0f;
        hit->yaw = y;
        break;
    case 2:
        hit->pitch = 0.0f;
        hit->yaw = y + 0.5f;
        break;
    case 3:
        hit->pitch = 0.0f;
        hit->yaw = y + 0.25f;
        break;
    case 4:
        hit->pitch = 0.0f;
        hit->yaw = y + -0.25f;
        break;
    case 5:
        hit->pitch = -0.258f;
        hit->yaw = 0.0f;
        break;
    case 6:
        hit->pitch = 0.258f;
        hit->yaw = 0.0f;
        break;
    case 7:
        hit->pitch = f->attack_swing_pitch;
        hit->yaw = y + f->attack_swing_yaw;
        break;
    case 9:
        hit->pitch = 0.004f;
        if (who->side != 0)
            hit->yaw = -g_match.fighter_angle + 0.25f;
        else
            hit->yaw = -0.25f + -g_match.fighter_angle;
        break;
    case 8:
        hit->pitch = 0.004f;
        if (0 == who->side)
            hit->yaw = -g_match.fighter_angle + 0.25f;
        else
            hit->yaw = -0.25f + -g_match.fighter_angle;
        break;
    }
}

void hit_shake_step(Fighter *f, Hit *hit)
{
    switch (hit->kind) {
    case 0:
        hit->wind_x = hit->wind_y = hit->wind_z = 0.0f;
        return;
        break;
    default:
        wind_update_fighter_gust(hit);
        break;
    }
    if (0.0f > (float)(--hit->time)) {
        hit->level = hit->level * 0.9375f;
        if (!(hit->level > 0.00078f))
            hit->kind = 0;
    }
}

void fighter_update_hit_shakes(Fighter *f)
{
    Hit *hit;
    float k;

    hit_shake_step(f, (Hit *)&f->first_hit_shake);
    hit = (Hit *)&f->second_hit_shake;
    k = hit->amplitude;
    hit->amplitude *= g_wind_sway_scale;
    hit_shake_step(f, hit);
    hit->amplitude = k;
}

void input_clear_fighter(Fighter *f)
{
    f->buttons_held.i_7888 = f->buttons_pressed.i_7890 = 0;
    input_history_clear(f, 0);
}

void input_decode_direction(Fighter *f)
{
    int key = f->buttons_held.i_7888;
    int flip = 0;
    int *dir;
    int now;
    int *time;
    int i;

    if (f->control_type == 1 && !(g_match.rule == 6 && g_battle_mode_work.unk_0000 == 2))
        f->on_right_side = 0;
    if (f->on_right_side == 0) {
        if (f->back_turned)
            flip = 1;
    } else {
        if (f->back_turned == 0)
            flip = 1;
    }
    if (!flip) {
        dir = g_input_direction_table;
        f->vertical_button_a = 0x2000;
        f->vertical_stick_a = 8;
        f->vertical_button_b = 0x1000;
        f->vertical_stick_b = 2;
        f->buttons_mirrored.i_788C = key;
    } else {
        dir = g_input_direction_table_mirrored;
        f->vertical_button_a = 0x1000;
        f->vertical_stick_a = 2;
        f->vertical_button_b = 0x2000;
        f->vertical_stick_b = 8;
        f->buttons_mirrored.i_788C = key & ~0xc00;
        if (key & 0x800)
            f->buttons_mirrored.i_788C |= 0x400;
        if (key & 0x400)
            f->buttons_mirrored.i_788C |= 0x800;
    }
    f->stick.i_7898 = now = dir[(key & 0x3c00) >> 10];
    f->stick_pressed = dir[(f->buttons_pressed.u_7890 & 0x3c00) >> 10] + 10;
    time = &f->dir_time[1];
    for (i = 1; i <= 9; i++, time++) {
        if (i == now)
            (*time)++;
        else
            *time = 0;
    }
    f->attack_held = (key & 0x3c0) >> 6;
    f->attack_pressed = ((f->buttons_pressed.u_7890 & 0x3c0) >> 6) << 4;
}

void input_history_clear(Fighter *f, int v)
{
    short *p = (short *)f->hist;
    int i;

    for (i = 0; i < 256; i++)
        *p++ = 0;
    if (v) {
        f->hist[0].dir = v;
        f->history_index = 1;
    } else
        f->history_index = 0;
}

void input_history_record(Fighter *f)
{
    f->hist[f->history_index].dir = f->stick.b_7898;
    f->hist[f->history_index].button = f->buttons_mirrored.u_788C >> 6;
    if (++f->history_index >= 256)
        f->history_index = 0;
}

typedef struct { Hist *first; } Ring;

int input_match_command(register Fighter *f, int n)
{
    register unsigned short *cmd = g_input_command_table[n];
    register Hist *p = f->hist;
    register Hist *first;
    Ring ring;
    int gap, key, len;

    ring.first = p;
    p += f->history_index - 1;
    first = ring.first;
    while ((gap = *cmd++) != 0xffff) {
        key = *cmd++;
        len = *cmd++;
        if (key >= 0x100) {
            key -= 0x100;
            while (gap--) {
                if (p < first)
                    p = &f->hist[255];
                if (key == p->dir)
                    goto hit1;
                p--;
            }
            return 0;
hit1:
            while (len--) {
                if (p < first)
                    p = &f->hist[255];
                if (key != p->dir)
                    return 0;
                p--;
            }
        } else {
            while (gap--) {
                if (p < first)
                    p = &f->hist[255];
                if (p->button & key)
                    goto hit2;
                p--;
            }
            return 0;
hit2:
            while (len--) {
                if (p < first)
                    p = &f->hist[255];
                if (!(p->button & key))
                    return 0;
                p--;
            }
        }
    }
    return 1;
}

int input_match_command_strict(register Fighter *f, int n)
{
    register unsigned short *cmd = g_input_command_table[n];
    Hist *first = f->hist;
    register Hist *p = &first[f->history_index - 1];
    int last = cmd[1];
    int gap, key, len, now;

    while ((gap = *cmd++) != 0xffff) {
        key = *cmd++;
        len = *cmd++;
        if (key >= 0x100) {
            key -= 0x100;
            while (gap--) {
                if (p < first)
                    p = &f->hist[255];
                now = p->dir;
                if (key == now)
                    goto hit1;
                p--;
                if (now != last)
                    return 0;
            }
            return 0;
hit1:
            last = key;
            while (len--) {
                if (p < first)
                    p = &f->hist[255];
                if (key != p->dir)
                    return 0;
                p--;
            }
        } else {
            while (gap--) {
                if (p < first)
                    p = &f->hist[255];
                now = (p--)->button;
                if (now & key)
                    goto hit2;
                if (!(now & last))
                    return 0;
            }
            return 0;
hit2:
            last = key;
            while (len--) {
                if (p < first)
                    p = &f->hist[255];
                if (!(p->button & key))
                    return 0;
                p--;
            }
        }
    }
    return 1;
}

void fighter_check_early_move_end(Fighter *f)
{
    if (f->early_end_frame == 0)
        return;
    if (f->tick < f->early_end_frame)
        return;
    if (f->throw_role)
        f->throw_role = 2;
    fighter_load_move_header(f, f->follow_header, 0);
}

int motion_advance_frame(Fighter *f)
{
    float pos = f->frame;
    float rate;
    float d;

    f->form_time++;
    rate = f->charge_state != 2 ? 0.25f : 0.5f;
    f->speed += (f->target_speed - f->speed) * rate;
    d = f->speed - (f->speed_loss > 1.0f ? 1.0f : f->speed_loss);
    d *= f->run_speed_scale;
    d *= f->unk_7ED4;
    d *= f->motion_rate;
    f->last_frame = f->frame;
    pos += d;
    f->frames_played += d < 0.0f ? -d : d;
    f->tick = pos;
    f->ticks_played = f->frames_played;
    f->frame = pos;
    f->speed_loss = f->speed_loss * 0.75f;
    if (pos < f->end_frame && !(pos < 0.0f)) {
        if (pos > f->end_frame - 1.0f)
            return -1;
        return 0;
    }
    if (f->reaction == -1 && !(d > 0.0f))
        return 0;
    return 1;
}

void fighter_set_airborne(Fighter *f, int n)
{
    f->airborne = n;
    switch (n) {
    case 1:
        if (f->push_mode == 0)
            f->push_mode = 1;
        break;
    case -1:
        f->push_mode = 1;
        break;
    case 0:
        f->air_combo_count = 0;
        break;
    }
}

void fighter_clear_airborne(Fighter *f)
{
    f->airborne = 0;
    if (f->push_mode == 1)
        f->push_mode = 0;
}

void fighter_set_push_mode_from_flags(Fighter *f, unsigned int flags)
{
    int idx = (flags >> 25) & 7;
    f->push_mode = g_push_mode_table[idx];
    fighter_set_airborne(f, f->airborne);
}

typedef struct {
    unsigned int flags;
    unsigned char damage;
    unsigned char power;
    unsigned char start;
    unsigned char end;
    unsigned char pad_08[4];
    unsigned char push_index;
    unsigned char air_push_index;
    unsigned char reaction_index;
    unsigned char pad_0F[15];
    unsigned short attack_code;
} AttackInfo;

typedef struct {
    char pad[0x10];
} Elem16;

typedef struct {
    char pad[0x6];
} Elem6;

void fighter_update_attack_phase(Fighter *f)
{
    register AttackInfo *atk = (AttackInfo *)f->attack;
    register unsigned int flags = atk->flags;
    float start = atk->start;
    float end = atk->end;
    float pos = f->frame;
    unsigned int code;
    register int prev;
    float amp;
    register int neg1 = -1;

    flags &= 0x007FFFFF;

    if (f->attack_phase <= 0) {
        f->attack_power = neg1;
        f->unk_7E78 = neg1;
        if (f->attack_phase == 0) {
            f->opponent->hit_stance_rule = 0;
            f->attack_stance_rule = 0;
        }
    } else {
    if (pos > end && f->attack_started) {
        f->attack_phase = neg1;
        return;
    }
    f->attack_sound_count = 1;
    if (g_match.rule == 8 && g_mission_max_attack_level[f->side]) {
        f->attack_power = 15;
    } else {
        f->attack_power = (f->charge_power + atk->power) > 15 ? 15 : (f->charge_power + atk->power);
    }
    if (f->charge_state == 2)
        f->trail_power = f->attack_power;
    if (flags & 0x00780000) {
        f->swing_kind = 0;
        if (f->style == 11) {
            f->attack_sound = 4;
        } else if (flags & 0x00280000) {
            f->attack_sound = f->hit_sound_a;
        } else {
            f->attack_sound = f->hit_sound_b;
        }
    } else if (flags & 0x0006F0C0) {
        f->swing_kind = 2;
        f->attack_sound = 8;
    } else {
        f->swing_kind = 1;
        f->attack_sound = 7;
    }
    if (start > pos)
        return;
    if (f->attack_started)
        return;
    prev = f->attack_phase;
    f->attack_phase = 2;
    f->attack_started = 1;
    if (f->attack_phase == prev)
        return;
    code = atk->attack_code;
    f->attack_mask = flags & ~2;
    f->attack_code = code & 0xFF;
    f->attack_height = attack_get_height_class(f->attack_code);
    f->reaction_moves_standing = (char *)(&((Elem16 *)f->reaction_tables_a[f->move_bank])[atk->push_index]);
    f->reaction_moves_lying = (char *)(&((Elem16 *)f->reaction_tables_b[f->move_bank])[atk->air_push_index]);
    f->reaction_moves_guard = (char *)(&((Elem6 *)f->reaction_tables_c[f->move_bank])[atk->reaction_index]);
    fighter_set_hit_node_mask(f, 0, f->attack_mask);
    if (code & 0x100)
        f->lock_guard_height = 1;
    else
        f->lock_guard_height = 0;
    f->attack_stance_rule = code & 0xE00;
    amp = f->attack_damage;
    hit_shake_setup(f, (Hit *)&f->first_hit_shake, 0x3291, 0);
    hit_shake_setup(f, (Hit *)&f->second_hit_shake, 0x3C71, 1);
    ((Hit *)&f->first_hit_shake)->amplitude = amp * 7.0f;
    ((Hit *)&f->second_hit_shake)->amplitude = amp * 7.0f;
    }
}

int fighter_is_outside_active_frames(Fighter *f)
{
    int ret = 1;
    AttackInfo *atk;
    int start, end, pos;

    if (f->attack_phase != 0) {
        atk = (AttackInfo *)f->attack;
        start = atk->start;
        end = atk->end;
        pos = f->tick;
        switch (f->swing_kind) {
        case 0:
            if (pos >= start && pos < end)
                ret = 0;
            break;
        case 1:
            if (pos >= start && pos < end)
                ret = 0;
            break;
        case 2:
            if (pos >= start && pos < end)
                ret = 0;
            break;
        }
    }
    return ret;
}

typedef struct {
    char pad[26];
    unsigned char counter_scale_index;
    unsigned char moving_scale_index;
    unsigned char advancing_scale_index;
} MoveTab;

typedef struct {
    unsigned short stun_scale;
    unsigned short push_scale;
    char pad_0004[0x10];
} HitScale;

void fighter_calc_counter_scale(register Fighter *f)
{
    int kind = -1;
    float scale = 1.0f;
    int idx;
    MoveTab *p;
    HitScale *entry;

    if ((g_match.forced_counter_type == -1 || g_match.rule != 8) && f->airborne && f->air_combo_count >= 1) {
        {
            int c = f->air_combo_count;
            if (c > 9)
                c = 9;
            scale = g_air_combo_damage_table[c] * scale;
        }
        scale *= 1.0f;
    } else {
        if (f->opponent->unk_7E78 == 0 || f->charge_state == 7) {
            f->attack_phase = 1;
        } else if (f->is_backdashing || g_match.forced_counter_type == 2) {
            kind = 2;
            scale = 1.1f;
        } else if (f->is_running || g_match.forced_counter_type == 1) {
            kind = 1;
            scale = 1.07f;
        } else if (f->airborne) {
            scale = 1.05f;
        } else if (f->lying_side == 1) {
            scale = 0.75f;
        } else if (f->lying_side == -1) {
            scale = 0.8f;
        } else if (f->crouching) {
            scale = 1.03f;
        } else {
            scale = 1.0f;
        }

        switch (f->hit_sector) {
        case 0:
            scale *= 1.0f;
            break;
        case 3:
            scale *= 1.15f;
            break;
        case 1:
            scale = scale * 1.07f;
            break;
        case 2:
            scale = scale * 1.07f;
            break;
        }

        if (g_match.forced_counter_type == 0) {
            kind = 0;
            scale = scale * 1.2f;
        } else {
            switch (f->attack_phase) {
            case 1:
            case 2:
                kind = 0;
                scale = scale * 1.2f;
                break;
            default:
                scale *= 1.0f;
                break;
            }
        }
    }

    p = (MoveTab *)f->incoming_attack;
    switch (kind) {
    case -1:
        idx = 0;
        break;
    case 0:
        idx = p->counter_scale_index;
        break;
    case 1:
        idx = p->moving_scale_index;
        break;
    case 2:
        idx = p->advancing_scale_index;
        break;
    }

    entry = &((HitScale *)g_match.counter_scales)[idx];
    f->counter_kind = kind;
    f->counter_entry = entry;
    f->damage_multiplier = scale;
    f->push_multiplier = math_fixed12_to_float(entry->push_scale);
    f->stun_multiplier = math_fixed12_to_float(entry->stun_scale);
    f->counter_flags = 1 << kind;
}

void fighter_clear_move_stats(Fighter *f)
{
    unsigned short *p0 = f->unk_806C;
    unsigned char *p1 = f->unk_8074;
    unsigned char *p2 = f->unk_8078;
    unsigned char *p3;
    int i;

    f->unk_8068 = 0;
    f->unk_8064 = 0;
    for (i = 0; i < 4; i++) {
        *p0++ = 0xFFFF;
        *p1++ = 0;
        *p2++ = 0;
    }
    p3 = f->use_count;
    for (i = 0; i < 1000; i++)
        *p3++ = 0;
}
