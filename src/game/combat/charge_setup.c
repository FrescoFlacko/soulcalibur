/* @unit 8c012020-8c012200 -round=zero -speed */
#include "game/fighter.h"

extern float g_run_buildup_rate_table[];
extern float g_run_slowdown_table[];

void fighter_update_run_buildup(Fighter *obj)
{
    float t;

    if (obj->is_running) {
        t = g_run_buildup_rate_table[obj->stick] * 0.04f;
        obj->run_buildup_step = t;
        obj->run_buildup += t;
        obj->run_buildup = obj->run_buildup > 1.0f ? 1.0f : obj->run_buildup;
        obj->run_speed_scale = obj->run_buildup * 0.3f;
        obj->run_speed_scale = obj->run_speed_scale * g_run_slowdown_table[obj->stick];
        obj->run_speed_scale = 1.0f - obj->run_speed_scale;
    } else {
        obj->run_buildup -= 0.04f;
        obj->run_buildup = obj->run_buildup < 0.0f ? 0.0f : obj->run_buildup;
        obj->run_speed_scale = 1.0f;
    }
    if (obj->reaction == 6) {
        obj->unk_7ED0 += 0.01f;
        obj->unk_7ED0 = obj->unk_7ED0 > 1.0f ? 1.0f : obj->unk_7ED0;
        obj->unk_7ED4 = 1.0f - obj->unk_7ED0 * 0.2f;
    } else {
        obj->unk_7ED0 -= 0.04f;
        obj->unk_7ED0 = obj->unk_7ED0 < 0.0f ? 0.0f : obj->unk_7ED0;
        obj->unk_7ED4 = 1.0f;
    }
    obj->movement_buildup = obj->run_buildup > obj->unk_7ED0 ? obj->run_buildup : obj->unk_7ED0;
}

void charge_reset(Fighter *obj)
{
    if (obj->charge_state)
        obj->charge_state = 9;
    else
        obj->charge_state = 0;
    obj->charge_level = obj->charge_power = 0;
    obj->glow_level = 0.0f;
}

void charge_set_hold_buttons(Fighter *obj, unsigned short *p)
{
    obj->charge_buttons = ((p[1] << 5) | (p[1] << 2)) & 0x3C0;
}

void charge_set_frame_window(Fighter *obj, unsigned short v)
{
    obj->charge_first_frame = v >> 8;
    obj->charge_last_frame = v & 0xFF;
}
