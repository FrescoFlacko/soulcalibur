/* @unit 8c010280-8c010380 */
/* Puts a game object's work area back to its idle state. */
#include "game_object.h"

extern void fighter_reset_run_buildup(GameObject *obj);
extern void charge_reset(GameObject *obj);
extern void fighter_reset_screen_dim(GameObject *obj);
extern void noop_stub_fighter_reset(int handle);
extern void noop_stub_move_queue_reset(int handle);
extern void weapon_set_visible_parts(GameObject *obj, int index);
extern void pose_overlay_clear(GameObject *obj);
extern void pose_clear_limb_goals(GameObject *obj);
extern void fighter_ringout_reset(GameObject *obj);

void fighter_reset_move_queue(GameObject *obj)
{
    obj->start_frame = obj->order_count = obj->motion_status = obj->next_move_delay = 0;
    obj->next_move = obj->next_move_on_counter = obj->next_move_on_hit = obj->next_move_on_guard =
        -1;
    obj->pose_blend = 0.0f;
    pose_clear_limb_goals(obj);
    weapon_set_visible_parts(obj, -1);
    noop_stub_move_queue_reset(obj->side);
}

void fighter_clear_buffered_move(GameObject *obj)
{
    obj->alternate_next_move = -1;
    obj->unk_7B54 = 0;
    obj->unk_7B58 = 0;
}

void fighter_reset_action_state(GameObject *obj)
{
    fighter_reset_move_queue(obj);
    fighter_clear_buffered_move(obj);
    fighter_ringout_reset(obj);
    pose_clear_limb_goals(obj);
    pose_overlay_clear(obj);
    charge_reset(obj);
    fighter_reset_run_buildup(obj);
    fighter_reset_screen_dim(obj);
    noop_stub_fighter_reset(obj->side);
    obj->height_offset = 0.0f;
    obj->turn_offset_mode = 0;
    obj->turn_offset = 0.0f;
    obj->mission_glow = 0;
    obj->motion_rate = 1.0f;
}
