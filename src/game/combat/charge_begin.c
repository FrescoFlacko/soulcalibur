/* @unit 8c012200-8c0122c0 -round=zero -speed */
#include "game/fighter.h"

extern float math_fixed12_to_float(int v);

void charge_set_rate(Fighter *obj, unsigned short v)
{
    obj->charge_rate = math_fixed12_to_float(v * 2);
}

void charge_begin(Fighter *obj, unsigned short v) {
    float v0;
    float v2;
    float v1;
    register float t;
    int n;
    register float u;
    if (v == 0x1234) {
        obj->charge_state = 0x1234;
        return;
    }
    if ((v & 0xFF) == 5) {
        obj->charge_state = 5;
        return;
    }
    obj->charge_state = 1;
    obj->charge_time = 0;
    obj->charge_level = 0.0f;
    obj->charge_params = v;
    obj->charge_goal = 15 & v;
    n = obj->charge_goal;
    if (obj->attack)
        n -= ((unsigned char *) obj->attack)[5];
    u = obj->charge_rate;
    v0 = n / u;
    t = v0 * 1.5f;
    v2 = obj->charge_last_frame - obj->charge_first_frame;
    obj->charge_speed = v2 / t;
}
