/* @unit 8c018420-8c018cc0 -round=zero -speed */
#include "game/battle.h"

extern int g_script_opponent_on_left, g_script_opponent_on_right, g_script_facing_side0, g_script_facing_side1;
extern float g_fighter_axis_angle;
extern Span g_run_table_default[], g_run_table_kind4[], g_run_table_kind3[];
extern void fighter_sync_position_from_pose(Fighter *f);
extern void fighter_apply_move_turn(Fighter *f);
extern void motion_events_begin(Fighter *f);
extern void motion_events_update(Fighter *f);
extern void fighter_start_move(Fighter *f, int move);
extern int script_test_conditions(Fighter *f, int arg, int test);
extern float math_fixed12_to_float(int angle);
extern void fighter_load_move_header(Fighter *f, int move, int n);
void fighter_update_relative_side_flags(Fighter *f);

void fighter_finish_move(Fighter *f)
{
    int mode;
    int m;
    int dir;
    int side;
    int high;
    int buttons;
    int count;
    int move;
    register int kind;
    int key;
    register int a, b;
    int v;
    register int bit;
    register int bit2;
    int one;
    register Link *link;

    m = f->stick.i_7898;
    dir = f->attack_held;
    side = f->attack_pressed;
    high = dir << 8;
    buttons = f->buttons_held.i_7888;
    mode = m;
    if (f->motion_status != 1) return;
    f->throw_role = 0;
    f->turn_pending = one = 1;
    fighter_apply_move_turn(f);
    link = f->link;
    f->order_count = 0;
    fighter_update_relative_side_flags(f);
    if ((count = f->move_header[22]) != 0) {
        for (; count > 0; count--, link++) {
            kind = link->kind;
            key = link->key;
            bit = 0x1000;
            a = buttons;
            a &= bit;
            b = buttons;
            bit2 = 0x2000;
            b &= bit2;
            if (0) f->order_count = 0x1000; /* SHC regalloc barrier */
            switch (kind) {
                case 10:
                    goto found;
                case 5:
                    break;
                case 20:
                    if (f->buttons_pressed.i_7890 & 0x3fc0) {
                        goto found;
                    }
                    continue;
                case 15:
                    if (mode) {
                        break;
                    }
                    continue;
                case 0:
                    if (!mode) {
                        break;
                    }
                    continue;
                case 31:
                    if (a) {
                        break;
                    }
                    continue;
                case 30:
                    if (b) {
                        break;
                    }
                    continue;
                case 32:
                    if (!a) {
                        break;
                    }
                    continue;
                case 33:
                    if (!b) {
                        break;
                    }
                    continue;
                case 34:
    if (0) { f->order_count++; } /* SHC regalloc barrier */
                    if (kind == f->vertical_stick_a) {
                        break;
                    }
                    continue;
                case 35:
                    if (0) kind = 0; /* SHC regalloc barrier */
                    if (kind == f->vertical_stick_b) {
                        break;
                    }
                    continue;
                case 36:
                    if (buttons & f->vertical_button_a) {
                        break;
                    }
                    continue;
                case 37:
                    if (buttons & f->vertical_button_b) {
                        break;
                    }
                    continue;
                default:
                    if (kind > 9 || kind == mode) {
                        break;
                    }
                    continue;
            }
            switch (key) {
                case 0x1000:
                    break;
                case 0x1001:
                    if (dir) {
                        continue;
                    }
                    break;
                case 0x1002:
                    if (side) {
                        continue;
                    }
                    break;
                case 0x1003:
                    if (!dir) {
                        continue;
                    }
                    break;
                case 0x1004:
                    if (!side) {
                        continue;
                    }
                    break;
                case 0x1005:
                    if (!(dir & 0x8000)) {
                        continue;
                    }
                    break;
                case 0x1006:
                    if (!(side & 0x8000)) {
                        continue;
                    }
                    break;
                case 0x1007:
                    if (!(dir & one)) {
                        continue;
                    }
                    break;
                default:
                    if ((key & 0xf0) && side != (key & 0xf0)) {
                        continue;
                    }
                    v = key;
                    v &= 0xf;
                    if (v && dir != v) {
                        continue;
                    }
                    if ((key & 0xf00)) {
                        if ((0 && (f->order_count = (unsigned)(key & 0xf00))) || (high & (unsigned)(key & 0xf00))) continue;
                    }
                    break;
            }
found:
    if (0) { mode = 0; } /* SHC regalloc barrier */
            f->order_count = 0;
            if (link->test) {
                if (!script_test_conditions(f, link->arg, link->test)) {
                    if (0) f->order_count = bit; /* SHC regalloc barrier */
                    continue;
                }

            }
            move = link->next;
            goto change;
        }
    }
    if (0) { v = f->follow_header; f->next_move_on_counter = v; f->next_move_on_hit = v; count = f->next_move; f->next_move_on_counter = count; f->next_move_on_hit = count; v = f->motion_status; f->next_move_on_counter = v; f->next_move_on_hit = v; count = f->vertical_button_a; f->next_move_on_counter = count; f->next_move_on_hit = count; v = f->vertical_button_b; f->next_move_on_counter = v; f->next_move_on_hit = v; count = f->next_move_delay; f->next_move_on_counter = count; f->next_move_on_hit = count; f->unk_7A98 = dir; f->unk_7A98 = side; v = f->next_move_on_guard; f->next_move_on_counter = v; f->next_move_on_hit = v; f->unk_7A98 = mode; } /* SHC regalloc barrier */
    move = f->follow_header;
change:
    if (0) f->unk_7A98 = mode; /* SHC regalloc barrier */
    if (f->last_move_id == move) {
        motion_events_update(f);
        f->unk_7A98 = one;
        f->frame -= f->end_frame;
        fighter_sync_position_from_pose(f);
        motion_events_begin(f);
    } else {
        fighter_start_move(f, move);
    }
}

void fighter_update_relative_side_flags(Fighter *f)
{
    if (f->opponent_angle < 0.0f || f->opponent_angle_abs < 0.25f) {
        g_script_opponent_on_left = 0;
    } else {
        g_script_opponent_on_left = 1;
    }
    if (f->opponent_angle > 0.0f || f->opponent_angle_abs < 0.25f) {
        g_script_opponent_on_right = 0;
    } else {
        g_script_opponent_on_right = 1;
    }
    if (f->on_right_side || f->back_turned) {
        g_script_facing_side0 = 0;
    } else {
        g_script_facing_side0 = 1;
    }
    if (!f->on_right_side || f->back_turned) {
        g_script_facing_side1 = 0;
    } else {
        g_script_facing_side1 = 1;
    }
}

void fighter_start_pending_move(Fighter *f)
{
    int move;

    if (f->next_move_delay > 0) {
        f->next_move_delay--;
        if (f->next_move_delay == 0) {
            f->next_move_frame = 0.0f;
        } else {
            f->next_move_frame = 999.0f;
        }
    }
    if (f->next_move == -1) {
        return;
    }
    if (f->motion_status != 1 && f->frame < f->next_move_frame) {
        return;
    }
    if (f->next_move_on_counter != -1 && f->opponent->counter_kind != -1) {
        move = f->next_move_on_counter;
    } else if (f->next_move_on_hit != -1 && (f->opponent->reaction == 1 || f->opponent->reaction == -1)) {
        move = f->next_move_on_hit;
    } else if (f->next_move_on_guard != -1 && f->opponent->reaction == 2) {
        move = f->next_move_on_guard;
    } else {
        move = f->next_move & ~0x800;
    }
    if (f->next_move & 0x800) {
        fighter_load_move_header(f, move, 0);
    if (0) { f++; } /* SHC regalloc barrier */
    } else {
        fighter_start_move(f, move);
    }
    f->next_move = f->next_move_on_counter = f->next_move_on_hit = f->next_move_on_guard = -1;
}

float fighter_get_run_angle(Fighter *f)
{
    float x = f->span[f->stick.i_7898].unk_0000;

    if (x < 10.0f) {
        if (f->on_right_side) {
            x = -x;
        }
        if (f->back_turned) {
            x = 0.5f - x;
        }
        x += -g_fighter_axis_angle - f->side * 0.5f + 0.25f;
    }
    return x;
}

void fighter_update_eight_way_run(Fighter *f)
{
    Span *span = &f->span[f->stick.i_7898];
    float x, z, d, r;
    float s, c, s1, c1;

    switch (f->eight_way_run_state) {
        case 0:
            break;
        case 1:
            r = fighter_get_run_angle(f);
            if (r < 10.0f) {
                d = -(((short *)span)[2] / 1000.0f);
                fsca((int)(r * 65536.0f), &s1, &c1);
                f->move_velocity_x = d * s1;
                f->move_velocity_z = d * c1;
                f->eight_way_run_time = 9999;
            }
            if (f->eight_way_run_time > 4) {
                f->eight_way_run_state = 2;
                f->eight_way_run_time = 0;
            }
            break;
        case 2:
            r = fighter_get_run_angle(f);
            if (r < 10.0f) {
                x = f->move_velocity_x;
                z = f->move_velocity_z;
                d = math_fixed12_to_float(((short *)span)[3]) / 1000.0f;
                if (sqrt(x * x + z * z) < 0.05f) {
                    fsca((int)(r * 65536.0f), &s, &c);
                    f->move_velocity_x -= d * s;
                    f->move_velocity_z -= d * c;
                }
            }
            break;
    }
    f->eight_way_run_time++;
}

void fighter_stop_eight_way_run(Fighter *f)
{
    f->eight_way_run_state = 0;
    f->eight_way_run_time = 0;
}

void fighter_start_eight_way_run(Fighter *f, int n)
{
    switch (n) {
        case 3:
            f->eight_way_run_state = 1;
            f->span = g_run_table_kind3;
            break;
        case 4:
            f->eight_way_run_state = 1;
            f->span = g_run_table_kind4;
            break;
        default:
            f->eight_way_run_state = n;
            f->span = g_run_table_default;
            break;
    }
    f->eight_way_run_time = 0;
}
