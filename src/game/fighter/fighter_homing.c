/* @unit 8c011980-8c011be0 -round=zero -speed */
/* Homing settings of a move, the extra turn of the body, and holding a set distance to the opponent. */
#include "game/battle.h"

extern float g_homing_strength_table[];
extern float math_wrap_half_turn(float x);
extern GameState g_match;

/* The homing parameters of a move, packed in 13 bits. */
#define HOMING_EASE_MASK 3
#define HOMING_FIELD_MASK 7
#define HOMING_STRENGTH_SHIFT 5
#define HOMING_LOCK_SHIFT 12
#define HOMING_WINDOW_SHIFT 8
#define HOMING_WINDOW_MASK 15
#define TURN_OFFSET_FOLLOW 3
#define PERCENT 100.0f
#define LEAST_DISTANCE 0.001f
#define HOLD_EASE 0.125f
#define HOLD_STEP 0.064f

void fighter_set_homing_params(Fighter *obj, int param)
{
    obj->homing_params = param;
    obj->homing_ease = param & HOMING_EASE_MASK;
    obj->homing_split = (param >> 2) & HOMING_FIELD_MASK;
    obj->homing_strength =
        g_homing_strength_table[(param >> HOMING_STRENGTH_SHIFT) & HOMING_FIELD_MASK];
    obj->homing_locks_angle = (param >> HOMING_LOCK_SHIFT) & 1;
    obj->homing_window = (param >> HOMING_WINDOW_SHIFT) & HOMING_WINDOW_MASK;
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
    case TURN_OFFSET_FOLLOW:
        obj->turn_offset +=
            (obj->turn_offset_target - obj->turn_offset) * (float)obj->turn_offset_frames / PERCENT;
        break;
    }
    obj->turn_offset = math_wrap_half_turn(obj->turn_offset);
}

#define ABS_F(x) ((x) < 0.0f ? -(x) : (x))
#define MAX_F(a, b) ((a) > (b) ? (a) : (b))
#define MIN_F(a, b) ((a) < (b) ? (a) : (b))

void fighter_apply_distance_hold(Fighter *obj)
{
    float delta_x, delta_z, distance_sq, distance, scale, excess, k, x, z;
    float base_z;

    if (obj->hold_distance_on == 0)
        return;
    delta_x = obj->tracked_x;
    base_z = obj->tracked_z;
    delta_z = base_z;
    delta_x = delta_x - obj->root_matrix->x;
    delta_z = delta_z - obj->root_matrix->z;
    distance_sq = delta_x * delta_x + delta_z * delta_z;
    distance = MAX_F(sqrt(distance_sq), LEAST_DISTANCE);
    excess = g_match.fighter_distance - obj->min_hold_distance;
    if (excess < 0.0f) {
        obj->hold_distance -= excess * HOLD_EASE;
    } else {
        obj->hold_distance += obj->hold_distance_step;
        obj->hold_distance = MAX_F(obj->min_hold_distance, obj->hold_distance);
    }
    scale = obj->hold_distance / distance;
    x = delta_x * scale;
    z = delta_z * scale;
    k = MIN_F(ABS_F(obj->unk_034C), HOLD_STEP);
    obj->pos.x -= ((x - delta_x) * k) / HOLD_STEP;
    obj->pos.z = obj->pos.z - ((z - delta_z) * k) / HOLD_STEP;
}
