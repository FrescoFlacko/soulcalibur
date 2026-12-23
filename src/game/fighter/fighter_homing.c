/* @unit 8c011980-8c011be0 -round=zero -speed */
/* Fighter camera shake state: unpacks a packed parameter word, steps the shake, applies it to the position. */
#include "game/battle.h"

extern float g_homing_strength_table[];
extern float math_wrap_half_turn(float x);
extern GameState g_match;

void fighter_set_homing_params(Fighter *obj, int param)
{
    obj->homing_params = param;
    obj->homing_ease = param & 3;
    obj->homing_split = (param >> 2) & 7;
    obj->homing_strength = g_homing_strength_table[(param >> 5) & 7];
    obj->homing_locks_angle = (param >> 12) & 1;
    obj->homing_window = (param >> 8) & 15;
}

void fighter_update_turn_offset(Fighter *obj)
{
    switch (obj->turn_offset_mode) {
    case 0:
        obj->turn_offset = obj->turn_offset * 0.5f;
        break;
    case 1:
        obj->turn_offset = obj->turn_offset_target;
        break;
    case 2:
        if (obj->turn_offset_frames-- > 0)
            obj->turn_offset += obj->turn_offset_step;
        break;
    case 3:
        obj->turn_offset += (obj->turn_offset_target - obj->turn_offset) * (float)obj->turn_offset_frames / 100.0f;
        break;
    }
    obj->turn_offset = math_wrap_half_turn(obj->turn_offset);
}

#define ABS_F(x) ((x) < 0.0f ? -(x) : (x))
#define MAX_F(a, b) ((a) > (b) ? (a) : (b))
#define MIN_F(a, b) ((a) < (b) ? (a) : (b))

void fighter_apply_distance_hold(Fighter *obj)
{
    float dx, dz, d2, d, t, u, k, x, z;
    float base_z;

    if (obj->hold_distance_on == 0)
        return;
    dx = obj->tracked_x;
    base_z = obj->tracked_z;
    dz = base_z;
    dx = dx - obj->root_matrix->x;
    dz = dz - obj->root_matrix->z;
    d2 = dx * dx + dz * dz;
    d = MAX_F(sqrt(d2), 0.001f);
    u = g_match.fighter_distance - obj->min_hold_distance;
    if (u < 0.0f) {
        obj->hold_distance -= u * 0.125f;
    } else {
        obj->hold_distance += obj->hold_distance_step;
        obj->hold_distance = MAX_F(obj->min_hold_distance, obj->hold_distance);
    }
    t = obj->hold_distance / d;
    x = dx * t;
    z = dz * t;
    k = MIN_F(ABS_F(obj->unk_034C), 0.064f);
    obj->pos.x -= ((x - dx) * k) / 0.064f;
    obj->pos.z = obj->pos.z - ((z - dz) * k) / 0.064f;
}
