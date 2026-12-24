/* @unit 8c018420-8c018cc0 -round=zero -speed */
/* What follows when a move ends: the next move, a pending one, or eight-way run. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern int g_script_opponent_on_left, g_script_opponent_on_right, g_script_facing_side0,
    g_script_facing_side1;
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

/* A cancel rule packs what it needs of the attack buttons: held in bits 0-3, pressed in 4-7, not held in 8-11. */
#define NOT_HELD_SHIFT 8
#define LAST_STICK_DIRECTION 9
#define TEST_BIT_8000 0x8000
#define NEED_PRESSED_MASK 0xf0
#define NEED_HELD_MASK 0xf
#define NEED_NOT_HELD_MASK 0xf00
#define NEXT_MOVE_NEVER 999.0f

/* Chooses what follows when a motion has played to its end. The move's link table is searched for the first entry
 * whose stick, button and script conditions hold; without one the move's own follow-up is used. When that is the move
 * already playing, it loops. */
void fighter_finish_move(Fighter *f)
{
    int stick;
    int stick_now;
    int held_attacks;
    int pressed_attacks;
    int held_forbidden;
    int buttons;
    int count;
    int move;
    register int kind;
    int key;
    register int down_held, up_held;
    int need_held;
    register int down_mask;
    register int up_mask;
    int one;
    register Link *link;

    stick_now = f->stick.i_7898;
    held_attacks = f->attack_held;
    pressed_attacks = f->attack_pressed;
    held_forbidden = held_attacks << NOT_HELD_SHIFT;
    buttons = f->buttons_held.i_7888;
    stick = stick_now;
    if (f->motion_status != 1)
        return;
    f->throw_role = SC_THROW_NONE;
    f->turn_pending = one = 1;
    fighter_apply_move_turn(f);
    link = f->link;
    f->order_count = 0;
    fighter_update_relative_side_flags(f);
    /* Look through the links: first the stick, then the buttons, then the script test. */
    if ((count = f->move_header[22]) != 0) {
        for (; count > 0; count--, link++) {
            kind = link->kind;
            key = link->key;
            down_mask = SC_PAD_DOWN;
            down_held = buttons;
            down_held &= down_mask;
            up_held = buttons;
            up_mask = SC_PAD_UP;
            up_held &= up_mask;
            if (0)
                f->order_count = 0x1000; /* SHC regalloc barrier */
            switch (kind) {
            case SC_STICK_NO_INPUT:
                goto found;
            case SC_STICK_ANY:
                break;
            case SC_STICK_FRESH_PRESS:
                if (f->buttons_pressed.i_7890 & (SC_PAD_DIRECTIONS | SC_BTN_ALL)) {
                    goto found;
                }
                continue;
            case SC_STICK_NOT_NEUTRAL:
                if (stick) {
                    break;
                }
                continue;
            case SC_STICK_NEUTRAL:
                if (!stick) {
                    break;
                }
                continue;
            case SC_STICK_DOWN:
                if (down_held) {
                    break;
                }
                continue;
            case SC_STICK_UP:
                if (up_held) {
                    break;
                }
                continue;
            case SC_STICK_NOT_DOWN:
                if (!down_held) {
                    break;
                }
                continue;
            case SC_STICK_NOT_UP:
                if (!up_held) {
                    break;
                }
                continue;
            case SC_STICK_VERTICAL_A:
                if (0) {
                    f->order_count++;
                } /* SHC regalloc barrier */
                if (kind == f->vertical_stick_a) {
                    break;
                }
                continue;
            case SC_STICK_VERTICAL_B:
                if (0)
                    kind = 0; /* SHC regalloc barrier */
                if (kind == f->vertical_stick_b) {
                    break;
                }
                continue;
            case SC_STICK_VERTICAL_BUTTON_A:
                if (buttons & f->vertical_button_a) {
                    break;
                }
                continue;
            case SC_STICK_VERTICAL_BUTTON_B:
                if (buttons & f->vertical_button_b) {
                    break;
                }
                continue;
            default:
                if (kind > LAST_STICK_DIRECTION || kind == stick) {
                    break;
                }
                continue;
            }
            switch (key) {
            case SC_NEED_ANY:
                break;
            case SC_NEED_NONE_HELD:
                if (held_attacks) {
                    continue;
                }
                break;
            case SC_NEED_NONE_PRESSED:
                if (pressed_attacks) {
                    continue;
                }
                break;
            case SC_NEED_SOME_HELD:
                if (!held_attacks) {
                    continue;
                }
                break;
            case SC_NEED_SOME_PRESSED:
                if (!pressed_attacks) {
                    continue;
                }
                break;
            case SC_NEED_HELD_8000:
                if (!(held_attacks & TEST_BIT_8000)) {
                    continue;
                }
                break;
            case SC_NEED_PRESSED_8000:
                if (!(pressed_attacks & TEST_BIT_8000)) {
                    continue;
                }
                break;
            case SC_NEED_GUARD_HELD:
                if (!(held_attacks & one)) {
                    continue;
                }
                break;
            default:
                if ((key & NEED_PRESSED_MASK) && pressed_attacks != (key & NEED_PRESSED_MASK)) {
                    continue;
                }
                need_held = key;
                need_held &= NEED_HELD_MASK;
                if (need_held && held_attacks != need_held) {
                    continue;
                }
                if ((key & NEED_NOT_HELD_MASK)) {
                    if ((0 && (f->order_count = (unsigned)(key & NEED_NOT_HELD_MASK))) ||
                        (held_forbidden & (unsigned)(key & NEED_NOT_HELD_MASK)))
                        continue;
                }
                break;
            }
        found:
            if (0) {
                stick = 0;
            } /* SHC regalloc barrier */
            f->order_count = 0;
            if (link->test) {
                if (!script_test_conditions(f, link->arg, link->test)) {
                    if (0)
                        f->order_count = down_mask; /* SHC regalloc barrier */
                    continue;
                }
            }
            move = link->next;
            goto change;
        }
    }
    if (0) {
        need_held = f->follow_header;
        f->next_move_on_counter = need_held;
        f->next_move_on_hit = need_held;
        count = f->next_move;
        f->next_move_on_counter = count;
        f->next_move_on_hit = count;
        need_held = f->motion_status;
        f->next_move_on_counter = need_held;
        f->next_move_on_hit = need_held;
        count = f->vertical_button_a;
        f->next_move_on_counter = count;
        f->next_move_on_hit = count;
        need_held = f->vertical_button_b;
        f->next_move_on_counter = need_held;
        f->next_move_on_hit = need_held;
        count = f->next_move_delay;
        f->next_move_on_counter = count;
        f->next_move_on_hit = count;
        f->unk_7A98 = held_attacks;
        f->unk_7A98 = pressed_attacks;
        need_held = f->next_move_on_guard;
        f->next_move_on_counter = need_held;
        f->next_move_on_hit = need_held;
        f->unk_7A98 = stick;
    } /* SHC regalloc barrier */
    move = f->follow_header;
change:
    if (0)
        f->unk_7A98 = stick; /* SHC regalloc barrier */
    /* The same move again: loop without starting it over. */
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
    if (f->opponent_angle < 0.0f || f->opponent_angle_abs < SC_QUARTER_TURN) {
        g_script_opponent_on_left = 0;
    } else {
        g_script_opponent_on_left = 1;
    }
    if (f->opponent_angle > 0.0f || f->opponent_angle_abs < SC_QUARTER_TURN) {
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

/* In next_move, this bit keeps the move for later. */
#define NEXT_MOVE_FLAG 0x800

void fighter_start_pending_move(Fighter *f)
{
    int move;

    if (f->next_move_delay > 0) {
        f->next_move_delay--;
        if (f->next_move_delay == 0) {
            f->next_move_frame = 0.0f;
        } else {
            f->next_move_frame = NEXT_MOVE_NEVER;
        }
    }
    if (f->next_move == -1) {
        return;
    }
    if (f->motion_status != 1 && f->frame < f->next_move_frame) {
        return;
    }
    if (f->next_move_on_counter != -1 && f->opponent->counter_kind != SC_COUNTER_NONE) {
        move = f->next_move_on_counter;
    } else if (f->next_move_on_hit != -1 && (f->opponent->reaction == SC_REACTION_HIT ||
                                             f->opponent->reaction == SC_REACTION_LAUNCHED)) {
        move = f->next_move_on_hit;
    } else if (f->next_move_on_guard != -1 && f->opponent->reaction == SC_REACTION_GUARD) {
        move = f->next_move_on_guard;
    } else {
        move = f->next_move & ~NEXT_MOVE_FLAG;
    }
    if (f->next_move & NEXT_MOVE_FLAG) {
        fighter_load_move_header(f, move, 0);
        if (0) {
            f++;
        } /* SHC regalloc barrier */
    } else {
        fighter_start_move(f, move);
    }
    f->next_move = f->next_move_on_counter = f->next_move_on_hit = f->next_move_on_guard = -1;
}

/* The eight-way run. The table of angles has 10 where the stick points nowhere. */
#define NO_RUN_ANGLE 10.0f
#define RUN_TIME_STOPPED 9999
#define RUN_MIN_TIME 4
#define RUN_LEAST_MOVE 0.05f

float fighter_get_run_angle(Fighter *f)
{
    float x = f->span[f->stick.i_7898].unk_0000;

    if (x < NO_RUN_ANGLE) {
        if (f->on_right_side) {
            x = -x;
        }
        if (f->back_turned) {
            x = 0.5f - x;
        }
        x += -g_fighter_axis_angle - f->side * 0.5f + SC_QUARTER_TURN;
    }
    return x;
}

void fighter_update_eight_way_run(Fighter *f)
{
    Span *span = &f->span[f->stick.i_7898];
    float x, z, step, run_angle;
    float sine, cosine, start_sine, start_cosine;

    switch (f->eight_way_run_state) {
    case 0:
        break;
    case 1:
        run_angle = fighter_get_run_angle(f);
        if (run_angle < NO_RUN_ANGLE) {
            step = -(((short *)span)[2] / SC_MILLI);
            fsca((int)(run_angle * SC_ANGLE_UNITS), &start_sine, &start_cosine);
            f->move_velocity_x = step * start_sine;
            f->move_velocity_z = step * start_cosine;
            f->eight_way_run_time = RUN_TIME_STOPPED;
        }
        if (f->eight_way_run_time > RUN_MIN_TIME) {
            f->eight_way_run_state = 2;
            f->eight_way_run_time = 0;
        }
        break;
    case 2:
        run_angle = fighter_get_run_angle(f);
        if (run_angle < NO_RUN_ANGLE) {
            x = f->move_velocity_x;
            z = f->move_velocity_z;
            step = math_fixed12_to_float(((short *)span)[3]) / SC_MILLI;
            if (sqrt(x * x + z * z) < RUN_LEAST_MOVE) {
                fsca((int)(run_angle * SC_ANGLE_UNITS), &sine, &cosine);
                f->move_velocity_x -= step * sine;
                f->move_velocity_z -= step * cosine;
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

void fighter_start_eight_way_run(Fighter *f, int direction)
{
    switch (direction) {
    case 3:
        f->eight_way_run_state = 1;
        f->span = g_run_table_kind3;
        break;
    case 4:
        f->eight_way_run_state = 1;
        f->span = g_run_table_kind4;
        break;
    default:
        f->eight_way_run_state = direction;
        f->span = g_run_table_default;
        break;
    }
    f->eight_way_run_time = 0;
}
