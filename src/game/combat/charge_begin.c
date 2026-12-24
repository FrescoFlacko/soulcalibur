/* @unit 8c012200-8c0122c0 -round=zero -speed */
/* Starts a Soul Charge and sets its rate. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern float math_fixed12_to_float(int v);

void charge_set_rate(Fighter *obj, unsigned short rate)
{
    obj->charge_rate = math_fixed12_to_float(rate * 2);
}

/* The argument of the charge command: the goal in the low bits, or one of two special values. */
#define CHARGE_SPECIAL_STATE 0x1234
#define CHARGE_KIND_MASK 0xFF
#define CHARGE_KIND_CLEAR 5
#define CHARGE_GOAL_MASK 15
#define SLOW_SCALE 1.5f

void charge_begin(Fighter *f, unsigned short params)
{
    float frames;
    float window;
    float unused;
    register float slow_frames;
    int goal;
    register float rate;
    if (params == CHARGE_SPECIAL_STATE) {
        f->charge_state = CHARGE_SPECIAL_STATE;
        return;
    }
    if ((params & CHARGE_KIND_MASK) == CHARGE_KIND_CLEAR) {
        f->charge_state = SC_CHARGE_CLEARED;
        return;
    }
    f->charge_state = SC_CHARGE_WINDUP;
    f->charge_time = 0;
    f->charge_level = 0.0f;
    f->charge_params = params;
    f->charge_goal = CHARGE_GOAL_MASK & params;
    goal = f->charge_goal;
    if (f->attack)
        goal -= ((unsigned char *)f->attack)[5];
    rate = f->charge_rate;
    frames = goal / rate;
    slow_frames = frames * SLOW_SCALE;
    window = f->charge_last_frame - f->charge_first_frame;
    f->charge_speed = window / slow_frames;
}
