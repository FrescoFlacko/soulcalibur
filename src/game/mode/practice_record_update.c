/* @unit 8c0298e0-8c029c60 -round=zero -speed */
/* Practice mode: records the player's moves and plays them back. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern Drill g_battle_mode_work;
extern int g_practice_replay_count;
extern short g_player_ports[];
extern unsigned char g_system_port_types[];
extern char k_str_practice_record_blank[], k_fmt_record_standby[], k_fmt_record_recording[],
    k_fmt_record_complete[], k_fmt_record_press_c_to_play[], k_fmt_record_press_r_to_play[],
    k_fmt_record_play[];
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

/* States of the recording. */
#define RECORD_DONE 3
#define RECORD_READY 4
#define RECORD_PLAYING 5
#define RECORD_FRAMES 120
#define STOP_BUTTONS 0x8018
#define PLAY_BUTTONS 24
#define BLINK_BIT 8
#define CURSOR_SOUND_FRAMES 40
#define RECORD_COLOR 0xffe80000

/* The text stands under the fighter's side. */
#define TEXT_LEFT 130.0f
#define TEXT_RIGHT 510.0f
#define TEXT_Y 410.0f

/* Records up to 120 frames of the player's buttons and plays them back. States: 0 off, 1 waiting for the first press,
 * 2 recording, 3 done, 4 ready to play, 5 playing. Buttons are stored as if the fighter stood on the left. */
void practice_record_update(Fighter *f)
{
    int now = f->buttons_held.i_7888;
    int hit = f->buttons_pressed.i_7890;
    int raw = g_match.pad[f->side][1];
    char *text = k_str_practice_record_blank;
    int color = SC_COLOR_WHITE;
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
            for (i = 0; i < RECORD_FRAMES; i++) {
                *held++ = 0;
                *pressed++ = 0;
            }
            goto record;
        }
        if (g_battle_mode_work.time & BLINK_BIT)
            text = k_fmt_record_standby;
        break;
    case 2:
        if (g_battle_mode_work.time >= RECORD_FRAMES || (raw & STOP_BUTTONS)) {
            enter(RECORD_DONE);
            sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, 5);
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
            color = RECORD_COLOR;
        else
            color = SC_COLOR_WHITE;
        if (g_battle_mode_work.time % CURSOR_SOUND_FRAMES == 0)
            sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, 3);
        break;
    case RECORD_DONE:
        if (g_battle_mode_work.time >= RECORD_FRAMES) {
            enter(RECORD_READY);
        }
    blink:
        if (g_battle_mode_work.time & BLINK_BIT)
            text = k_fmt_record_complete;
        goto start;
    case RECORD_READY:
        if (g_battle_mode_work.time < RECORD_FRAMES) {
            if (g_system_port_types[g_player_ports[f->side]] & 128)
                text = k_fmt_record_press_c_to_play;
            else
                text = k_fmt_record_press_r_to_play;
        }
    start:
        if (raw & PLAY_BUTTONS) {
            enter(RECORD_PLAYING);
        } else
            break;
    case RECORD_PLAYING:
        f->buttons_held.i_7888 = g_battle_mode_work.held[g_battle_mode_work.time];
        f->buttons_pressed.i_7890 = g_battle_mode_work.pressed[g_battle_mode_work.time];
        if (f->on_right_side) {
            f->buttons_held.i_7888 = input_mirror_left_right(f->buttons_held.i_7888);
            f->buttons_pressed.i_7890 = input_mirror_left_right(f->buttons_pressed.i_7890);
        }
        time = g_battle_mode_work.time;
        if (time & BLINK_BIT) {
            text = k_fmt_record_play;
            if (time & 2)
                color = SC_COLOR_YELLOW;
            else
                color = SC_COLOR_WHITE;
        }
        if (++time >= g_battle_mode_work.count) {
            enter(RECORD_READY);
        }
        break;
    }
    x = f->side == 0 ? TEXT_LEFT : TEXT_RIGHT;
    text_printf_centered(x, TEXT_Y, text, color);
    g_battle_mode_work.time++;
}

void practice_menu_start_replay(Fighter *f)
{
    g_practice_replay_count = 0;
    replay_start_playback(1);
    menu_window_close(f);
}
