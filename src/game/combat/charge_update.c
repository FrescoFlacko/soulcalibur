/* @unit 8c0122c0-8c012960 -round=zero -speed */
#include "game/combat.h"

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern GameState g_match;
extern System g_system;
extern void motion_run_op(Fighter *f, int op, int arg);
extern void replay_record_event(Fighter *f, unsigned int input);
float charge_ease_curve(int n);

void charge_update(Fighter *f)
{
    register int held = g_match.scene == 23;

    if (!held) {
        int kind = f->charge_state;

        if (kind >= 6 && kind <= 9)
            replay_record_event(f, 0xc90000 | ((f->charge_state - 6) & 7) << 13 | ((unsigned short)(f->charge_level * 4096.0f) & 0x1fff));
    }
    switch (f->charge_state) {
    case 0:
        f->glow_level = f->glow_level * 0.8f;
        break;
    case 1:
        if (f->charge_buttons != ((unsigned int)f->buttons_held.i_7888 & f->charge_buttons)) {
            f->charge_state = 3;
            break;
        }
        if (f->charge_first_frame - 1.0f <= f->frame)
            f->target_speed = f->charge_speed;
        if (!(f->frame < f->charge_first_frame)) {
        f->charge_state = 2;
        f->charge_time = 0;
        f->target_speed = f->charge_speed;
        motion_run_op(f, 0x8083, f->charge_goal == 15 ? 0x800f : 0xb30f);
        }
        break;
    case 2: {
        int done = 0;
        int count = f->charge_goal;
        int old = f->charge_power;
        int full;

        if (count >= 15)
            full = 1;
        else
            full = 0;
        if (f->attack)
            count -= (unsigned char)f->attack[5];
        if (f->charge_buttons != ((unsigned int)f->buttons_held.i_7888 & f->charge_buttons))
            done = 1;
        else
            f->charge_level += f->charge_rate;
        if (held)
            f->charge_level = f->charge_limit;
        f->charge_power = f->charge_level;
        if (f->charge_power > old) {
            motion_run_op(f, 0x8040, 0x8008);
            if (!full)
                motion_run_op(f, 0x80a0, ((f->charge_power / 2) & 63) | 0x4080);
            else
                motion_run_op(f, 0x80a5, ((((unsigned int)f->opponent->buttons_held.i_7888 >> 6) & 15) << 11 | ((f->charge_power / 2) & 63)) | 0x80);
        }
        if (done || f->charge_power >= count) {
        f->target_speed = 1.0f;
        f->charge_state = 0;
        motion_run_op(f, 0x8084, 16);
        motion_run_op(f, 0x8040, 0x8008);
        motion_run_op(f, 0x8082, 25);
        motion_run_op(f, 0x8081, 20);
        motion_run_op(f, 0x809f, 262);
        motion_run_op(f, 0x807a, 176);
        }
        break;
    }
    case 3:
        f->charge_state = 0;
        f->target_speed = 1.0f;
        motion_run_op(f, 0x8084, 16);
        break;
    case 6:
        f->charge_level = charge_ease_curve(f->charge_time);
        if (held)
            f->charge_level = f->charge_limit;
        if (!(f->charge_time & 7)) {
            motion_run_op(f, 0x8040, 0x8008);
            motion_run_op(f, 0x80a0, ((MAX(MIN(f->charge_power, 4095) >> 6, 32) / 2) & 63) | 0x4000);
        }
        f->glow_level = f->charge_level / 2.0f + 0.125f;
        if (g_system.game_frame & 2) {
            f->glow_sat = f->glow_hue = 0;
            f->glow_value = 192;
        } else {
            f->glow_hue = 0;
            f->glow_value = *(unsigned int *)&f->glow_sat = 255;
        }
        break;
    case 7:
        f->charge_level -= 0.0166666657f;
        if (held)
            f->charge_level = f->charge_limit;
        if (f->charge_level < 0.0f) {
            f->charge_state = 9;
            f->charge_level = 0.0f;
        }
        f->glow_level = f->charge_level / 2.0f + 0.125f;
        if (g_system.game_frame & 2) {
            f->glow_sat = f->glow_hue = 0;
            f->glow_value = 192;
        } else {
            f->glow_hue = 64;
            f->glow_value = *(unsigned int *)&f->glow_sat = 255;
        }
        break;
    case 8:
        if (f->charge_time >= 30.0f) {
            f->charge_level -= 0.0111111112f;
            if (held)
                f->charge_level = f->charge_limit;
            if (f->charge_level < 0.0f) {
                f->charge_level = 0.0f;
                f->charge_state = 9;
            }
        }
        f->glow_level = f->charge_level / 2.0f + 0.125f;
        if (g_system.game_frame & 2) {
            f->glow_sat = f->glow_hue = 0;
            f->glow_value = 192;
        } else {
            f->glow_hue = 32;
            f->glow_value = *(unsigned int *)&f->glow_sat = 255;
        }
        break;
    case 9:
        f->charge_state = 0;
        break;
    }
    f->charge_level = f->charge_level < 0.0f ? 0.0f : f->charge_level;
    f->charge_level = f->charge_level > 1.0f ? 1.0f : f->charge_level;
    f->charge_time++;
}

float charge_ease_curve(int n)
{
    float t = n;
    float r;

    if (t <= 25.0f)
        r = t * t * 0.5f / 625.0f;
    else {
        t = 50.0f - t;
        r = 1.0f - t * t * 0.5f / 625.0f;
    }
    r = r > 1.0f ? 1.0f : r;
    return r;
}

void charge_set_state(Fighter *f, int kind)
{
    f->charge_state = kind;
    switch (kind) {
    case 6:
        motion_run_op(f, 0x807b, 100);
        motion_run_op(f, 0x8080, 0);
        motion_run_op(f, 0x8060, 0x7e38);
        f->charge_level = 0.0f;
        break;
    case 7:
        break;
    case 8:
        break;
    }
    f->charge_time = 0;
}
