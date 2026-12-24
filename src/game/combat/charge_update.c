/* @unit 8c0122c0-8c012960 -round=zero -speed */
/* Runs the Soul Charge state machine once a frame. */
#include "game/combat.h"
#include "game/sc_gameplay_defs.h"

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern GameState g_match;
extern System g_system;
extern void motion_run_op(Fighter *f, int op, int arg);
extern void replay_record_event(Fighter *f, unsigned int input);
float charge_ease_curve(int n);

/* States 6 to 9 are recorded for the replay: the state in bits 13 to 15, the level below. */
#define RECORDED_STATE_FIRST 6
#define RECORDED_STATE_LAST 9
#define RECORDED_STATE_MASK 7
#define RECORDED_STATE_SHIFT 13
#define RECORD_CHARGE_LEVEL 0xc90000
#define RECORDED_LEVEL_MASK 0x1fff
#define GLOW_FADE 0.8f
#define GOAL_FULL 15
#define DIM_FULL 0x800f
#define DIM_PART 0xb30f
#define CONTACT_SPOT_CHARGE 0x8008
#define EFFECT_SIZE_MASK 63
#define AURA_LINES_GROWING 0x4080
#define AURA_LINES_HOLDING 0x4000
#define AURA_BUTTON_SHIFT 6
#define AURA_BUTTON_MASK 15
#define AURA_COLOR_SHIFT 11
#define AURA_MOTES_GROWING 0x80
#define DIM_END_FRAMES 16
#define FULL_FLASH_LIGHT 25
#define FULL_CONTACT_FLASH 20
#define FULL_BODY_FLAMES 262
#define FULL_SOUND 176
#define HOLD_EFFECT_FRAMES 7
#define MAX_POWER 4095
#define POWER_SHIFT 6
#define LEAST_POWER 32

/* Glow of the body: hue, saturation and value. */
#define GLOW_BASE 0.125f
#define GLOW_VALUE 192
#define GLOW_FULL 255
#define HOLD_LOSS_PER_FRAME 0.0166666657f /* 1/60 */
#define HUE_HOLDING 64
#define HUE_FADING 32
#define FADE_AFTER_FRAMES 30.0f
#define FADE_LOSS_PER_FRAME 0.0111111112f /* 1/90 */

/* Runs the Soul Charge for one frame. A charge winds up, then fills while the buttons are held; reaching the goal or
 * letting go ends it. The aura states make the glow rise, fade or hold for half a second. During a replay the
 * recorded level is used instead. */
void charge_update(Fighter *f)
{
    register int held = g_match.scene == SC_SCENE_REPLAY;

    if (!held) {
        int kind = f->charge_state;

        if (kind >= RECORDED_STATE_FIRST && kind <= RECORDED_STATE_LAST)
            replay_record_event(
                f, RECORD_CHARGE_LEVEL |
                       ((f->charge_state - RECORDED_STATE_FIRST) & RECORDED_STATE_MASK)
                           << RECORDED_STATE_SHIFT |
                       ((unsigned short)(f->charge_level * SC_FIXED_ONE) & RECORDED_LEVEL_MASK));
    }
    switch (f->charge_state) {
    case SC_CHARGE_IDLE:
        f->glow_level = f->glow_level * GLOW_FADE;
        break;
    case SC_CHARGE_WINDUP:
        if (f->charge_buttons != ((unsigned int)f->buttons_held.i_7888 & f->charge_buttons)) {
            f->charge_state = SC_CHARGE_RELEASED;
            break;
        }
        if (f->charge_first_frame - 1.0f <= f->frame)
            f->target_speed = f->charge_speed;
        if (!(f->frame < f->charge_first_frame)) {
            f->charge_state = SC_CHARGE_CHARGING;
            f->charge_time = 0;
            f->target_speed = f->charge_speed;
            motion_run_op(f, SC_OP_SCREEN_DIM_START,
                          f->charge_goal == GOAL_FULL ? DIM_FULL : DIM_PART);
        }
        break;
    case SC_CHARGE_CHARGING: {
        int done = 0;
        int count = f->charge_goal;
        int old = f->charge_power;
        int full;

        if (count >= GOAL_FULL)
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
            motion_run_op(f, SC_OP_CONTACT_SPOT, CONTACT_SPOT_CHARGE);
            if (!full)
                motion_run_op(f, SC_OP_AURA_LINES,
                              ((f->charge_power / 2) & EFFECT_SIZE_MASK) | AURA_LINES_GROWING);
            else
                motion_run_op(
                    f, SC_OP_AURA_MOTES,
                    ((((unsigned int)f->opponent->buttons_held.i_7888 >> AURA_BUTTON_SHIFT) &
                      AURA_BUTTON_MASK)
                         << AURA_COLOR_SHIFT |
                     ((f->charge_power / 2) & EFFECT_SIZE_MASK)) |
                        AURA_MOTES_GROWING);
        }
        if (done || f->charge_power >= count) {
            f->target_speed = 1.0f;
            f->charge_state = SC_CHARGE_IDLE;
            motion_run_op(f, SC_OP_SCREEN_DIM_END, DIM_END_FRAMES);
            motion_run_op(f, SC_OP_CONTACT_SPOT, CONTACT_SPOT_CHARGE);
            motion_run_op(f, SC_OP_FLASH_LIGHT, FULL_FLASH_LIGHT);
            motion_run_op(f, SC_OP_CONTACT_FLASH, FULL_CONTACT_FLASH);
            motion_run_op(f, SC_OP_BODY_FLAMES, FULL_BODY_FLAMES);
            motion_run_op(f, SC_OP_PLAY_SOUND, FULL_SOUND);
        }
        break;
    }
    case SC_CHARGE_RELEASED:
        f->charge_state = SC_CHARGE_IDLE;
        f->target_speed = 1.0f;
        motion_run_op(f, SC_OP_SCREEN_DIM_END, DIM_END_FRAMES);
        break;
    case SC_CHARGE_AURA_RISE:
        f->charge_level = charge_ease_curve(f->charge_time);
        if (held)
            f->charge_level = f->charge_limit;
        if (!(f->charge_time & HOLD_EFFECT_FRAMES)) {
            motion_run_op(f, SC_OP_CONTACT_SPOT, CONTACT_SPOT_CHARGE);
            motion_run_op(f, SC_OP_AURA_LINES,
                          ((MAX(MIN(f->charge_power, MAX_POWER) >> POWER_SHIFT, LEAST_POWER) / 2) &
                           EFFECT_SIZE_MASK) |
                              AURA_LINES_HOLDING);
        }
        f->glow_level = f->charge_level / 2.0f + GLOW_BASE;
        if (g_system.game_frame & 2) {
            f->glow_sat = f->glow_hue = 0;
            f->glow_value = GLOW_VALUE;
        } else {
            f->glow_hue = 0;
            f->glow_value = *(unsigned int *)&f->glow_sat = GLOW_FULL;
        }
        break;
    case SC_CHARGE_AURA_FADE:
        f->charge_level -= HOLD_LOSS_PER_FRAME;
        if (held)
            f->charge_level = f->charge_limit;
        if (f->charge_level < 0.0f) {
            f->charge_state = SC_CHARGE_END;
            f->charge_level = 0.0f;
        }
        f->glow_level = f->charge_level / 2.0f + GLOW_BASE;
        if (g_system.game_frame & 2) {
            f->glow_sat = f->glow_hue = 0;
            f->glow_value = GLOW_VALUE;
        } else {
            f->glow_hue = HUE_HOLDING;
            f->glow_value = *(unsigned int *)&f->glow_sat = GLOW_FULL;
        }
        break;
    case SC_CHARGE_AURA_HOLD:
        if (f->charge_time >= FADE_AFTER_FRAMES) {
            f->charge_level -= FADE_LOSS_PER_FRAME;
            if (held)
                f->charge_level = f->charge_limit;
            if (f->charge_level < 0.0f) {
                f->charge_level = 0.0f;
                f->charge_state = SC_CHARGE_END;
            }
        }
        f->glow_level = f->charge_level / 2.0f + GLOW_BASE;
        if (g_system.game_frame & 2) {
            f->glow_sat = f->glow_hue = 0;
            f->glow_value = GLOW_VALUE;
        } else {
            f->glow_hue = HUE_FADING;
            f->glow_value = *(unsigned int *)&f->glow_sat = GLOW_FULL;
        }
        break;
    case SC_CHARGE_END:
        f->charge_state = SC_CHARGE_IDLE;
        break;
    }
    f->charge_level = f->charge_level < 0.0f ? 0.0f : f->charge_level;
    f->charge_level = f->charge_level > 1.0f ? 1.0f : f->charge_level;
    f->charge_time++;
}

/* The curve of the charge level: two parabolas that meet half way. */
#define CURVE_HALF 25.0f
#define CURVE_LENGTH 50.0f
#define CURVE_HALF_SQUARED 625.0f
#define RELEASE_SHAKE 100
#define RELEASE_TRAIL_COLOR 0x7e38

float charge_ease_curve(int steps)
{
    float time = steps;
    float level;

    if (time <= CURVE_HALF)
        level = time * time * 0.5f / CURVE_HALF_SQUARED;
    else {
        time = CURVE_LENGTH - time;
        level = 1.0f - time * time * 0.5f / CURVE_HALF_SQUARED;
    }
    level = level > 1.0f ? 1.0f : level;
    return level;
}

void charge_set_state(Fighter *f, int state)
{
    f->charge_state = state;
    switch (state) {
    case SC_CHARGE_AURA_RISE:
        motion_run_op(f, SC_OP_CAMERA_SHAKE_Y, RELEASE_SHAKE);
        motion_run_op(f, SC_OP_DUST_BOTH_FEET, 0);
        motion_run_op(f, SC_OP_TRAIL_START_COLOR, RELEASE_TRAIL_COLOR);
        f->charge_level = 0.0f;
        break;
    case SC_CHARGE_AURA_FADE:
        break;
    case SC_CHARGE_AURA_HOLD:
        break;
    }
    f->charge_time = 0;
}
