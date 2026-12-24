/* @unit 8c012020-8c012200 -round=zero -speed */
/* Run build-up, and resets and settings of a Soul Charge. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern float g_run_buildup_rate_table[];
extern float g_run_slowdown_table[];

#define RUN_BUILDUP_RATE 0.04f
#define RUN_BUILDUP_DECAY 0.04f
#define RUN_SPEED_SHARE 0.3f
#define SLOW_STEP 0.01f
#define SLOW_SHARE 0.2f

void fighter_update_run_buildup(Fighter *obj)
{
    float step;

    if (obj->is_running) {
        step = g_run_buildup_rate_table[obj->stick] * RUN_BUILDUP_RATE;
        obj->run_buildup_step = step;
        obj->run_buildup += step;
        obj->run_buildup = obj->run_buildup > 1.0f ? 1.0f : obj->run_buildup;
        obj->run_speed_scale = obj->run_buildup * RUN_SPEED_SHARE;
        obj->run_speed_scale = obj->run_speed_scale * g_run_slowdown_table[obj->stick];
        obj->run_speed_scale = 1.0f - obj->run_speed_scale;
    } else {
        obj->run_buildup -= RUN_BUILDUP_DECAY;
        obj->run_buildup = obj->run_buildup < 0.0f ? 0.0f : obj->run_buildup;
        obj->run_speed_scale = 1.0f;
    }
    if (obj->reaction == 6) {
        obj->unk_7ED0 += SLOW_STEP;
        obj->unk_7ED0 = obj->unk_7ED0 > 1.0f ? 1.0f : obj->unk_7ED0;
        obj->unk_7ED4 = 1.0f - obj->unk_7ED0 * SLOW_SHARE;
    } else {
        obj->unk_7ED0 -= RUN_BUILDUP_DECAY;
        obj->unk_7ED0 = obj->unk_7ED0 < 0.0f ? 0.0f : obj->unk_7ED0;
        obj->unk_7ED4 = 1.0f;
    }
    obj->movement_buildup = obj->run_buildup > obj->unk_7ED0 ? obj->run_buildup : obj->unk_7ED0;
}

void charge_reset(Fighter *obj)
{
    if (obj->charge_state)
        obj->charge_state = SC_CHARGE_END;
    else
        obj->charge_state = SC_CHARGE_IDLE;
    obj->charge_level = obj->charge_power = 0;
    obj->glow_level = 0.0f;
}

/* Move words give the fight buttons in two groups of bits. */
#define HORIZONTAL_VERTICAL_SHIFT 5
#define KICK_GUARD_SHIFT 2
#define FIRST_FRAME_SHIFT 8
#define LAST_FRAME_MASK 0xFF

void charge_set_hold_buttons(Fighter *obj, unsigned short *p)
{
    obj->charge_buttons =
        ((p[1] << HORIZONTAL_VERTICAL_SHIFT) | (p[1] << KICK_GUARD_SHIFT)) & SC_BTN_ALL;
}

void charge_set_frame_window(Fighter *obj, unsigned short window)
{
    obj->charge_first_frame = window >> FIRST_FRAME_SHIFT;
    obj->charge_last_frame = window & LAST_FRAME_MASK;
}
