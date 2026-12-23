/* @unit 8c0298e0-8c029c60 -round=zero -speed */
#include "game/battle.h"

extern GameState g_match;
extern Drill g_battle_mode_work;
extern int g_practice_replay_count;
extern short g_player_ports[];
extern unsigned char g_system_port_types[];
extern char k_str_practice_record_blank[], k_fmt_record_standby[], k_fmt_record_recording[], k_fmt_record_complete[], k_fmt_record_press_c_to_play[], k_fmt_record_press_r_to_play[], k_fmt_record_play[];
extern int input_mirror_left_right(int keys);
extern void sound_play_se(int a, int b, int c, int d);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void replay_start_playback(int n);
extern void menu_window_close(Fighter *f);

#pragma inline(enter)
static void enter(int state)
{
    g_battle_mode_work.state = state;
    g_battle_mode_work.time = 0;
}

void practice_record_update(Fighter *f)
{
    int now = f->buttons_held.i_7888;
    int hit = f->buttons_pressed.i_7890;
    int raw = g_match.pad[f->side][1];
    char *text = k_str_practice_record_blank;
    int color = 0xffe8e8e8;
    int time;
    unsigned short *held;
    unsigned short *pressed;
    int i;
    float x;

    switch (g_battle_mode_work.state) {
        case 0:
            text = k_str_practice_record_blank;
            break;
        case 1:
            if (hit & 0x3fc0) {
                enter(2);
                g_battle_mode_work.count = 0;
                held = g_battle_mode_work.held;
                pressed = g_battle_mode_work.pressed;
                for (i = 0; i < 120; i++) {
                    *held++ = 0;
                    *pressed++ = 0;
                }
                goto record;
            }
            if (g_battle_mode_work.time & 8)
                text = k_fmt_record_standby;
            break;
        case 2:
            if (g_battle_mode_work.time >= 120 || (raw & 0x8018)) {
                enter(3);
                sound_play_se(3, 37, 0, 5);
                goto blink;
            }
record:
            if (f->on_right_side) {
                now = input_mirror_left_right(now);
                hit = input_mirror_left_right(hit);
            }
            g_battle_mode_work.held[g_battle_mode_work.time] = now;
            g_battle_mode_work.pressed[g_battle_mode_work.time] = hit;
            g_battle_mode_work.count++;
            text = k_fmt_record_recording;
            if (g_battle_mode_work.time & 2)
                color = 0xffe80000;
            else
                color = 0xffe8e8e8;
            if (g_battle_mode_work.time % 40 == 0)
                sound_play_se(3, 35, 0, 3);
            break;
        case 3:
            if (g_battle_mode_work.time >= 120) {
                enter(4);
            }
blink:
            if (g_battle_mode_work.time & 8)
                text = k_fmt_record_complete;
            goto start;
        case 4:
            if (g_battle_mode_work.time < 120) {
                if (g_system_port_types[g_player_ports[f->side]] & 128)
                    text = k_fmt_record_press_c_to_play;
                else
                    text = k_fmt_record_press_r_to_play;
            }
start:
            if (raw & 24) {
                enter(5);
            } else
                break;
        case 5:
            f->buttons_held.i_7888 = g_battle_mode_work.held[g_battle_mode_work.time];
            f->buttons_pressed.i_7890 = g_battle_mode_work.pressed[g_battle_mode_work.time];
            if (f->on_right_side) {
                f->buttons_held.i_7888 = input_mirror_left_right(f->buttons_held.i_7888);
                f->buttons_pressed.i_7890 = input_mirror_left_right(f->buttons_pressed.i_7890);
            }
            time = g_battle_mode_work.time;
            if (time & 8) {
                text = k_fmt_record_play;
                if (time & 2)
                    color = 0xffe8e800;
                else
                    color = 0xffe8e8e8;
            }
            if (++time >= g_battle_mode_work.count) {
                enter(4);
            }
            break;
    }
    x = f->side == 0 ? 130.0f : 510.0f;
    text_printf_centered(x, 410.0f, text, color);
    g_battle_mode_work.time++;
}

void practice_menu_start_replay(Fighter *f)
{
    g_practice_replay_count = 0;
    replay_start_playback(1);
    menu_window_close(f);
}
