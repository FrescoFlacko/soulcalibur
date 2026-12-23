/* @unit 8c034f40-8c035380 @fill NOP:00 -round=zero -speed */
#include "game/combat.h"

extern Fighter g_fighters[2];
extern Camera g_camera_state;
extern Shot g_camera_shot_table[];
extern int g_camera_shot_id;
extern Fighter *g_camera_shot_fighter;
extern int g_round_winner_side;
extern float math_fixed12_to_float(int angle);
extern float math_wrap_half_turn(float angle);
extern void camera_ease_target(float x, float y, float z, float w);

void camera_shot_begin(int id, int side) {
    int v0;
    Camera *cam;
    Shot *shot;
    Fighter *f;
    Mtx *m;
    register float turn;
    g_camera_shot_id = id;
    cam = &g_camera_state;
    cam->stay_above_floor = 1;
    if ((-1) == id) {
        cam->mode = (cam->last_mode = 5);
        cam->ease_rate = 0.015625f;
        cam->pitch = -0.125f;
        cam->yaw = cam->view_yaw;
        cam->min_pitch = -0.25f;
        cam->max_pitch = 0.25f;
    }
    else
    {
        shot = &g_camera_shot_table[id];
        f = (g_camera_shot_fighter = &g_fighters[side]);
        m = &f->last_pose_matrices[2].cur;
        turn = math_fixed12_to_float(shot->start_yaw);
        if ((f->side != 0) && (id < 20))
            turn = -turn;
        cam->mode = (cam->last_mode = 10);
        cam->ease_rate = 1.0f;
        cam->angle_ease_rate = (cam->position_ease_rate = 0.0f);
        cam->distance = shot->start_distance / 1000.0f;
        cam->target_x = m->x;
        cam->target_y = ((f->last_root_matrix->y > m->y) ? (f->last_root_matrix->y) : (m->y)) + (shot->start_height / 1000.0f);
        cam->target_z = m->z;
        cam->yaw = math_wrap_half_turn(f->angle + turn);
        v0 = shot->start_pitch;
        cam->pitch = math_fixed12_to_float(v0);
        if (g_camera_shot_id >= 20)
            cam->target_x += 0.2f;
    }
}

void camera_shot_select(int id, int side)
{
    Shot *shot = &g_camera_shot_table[id];

    g_camera_shot_fighter = &g_fighters[side];
    g_camera_shot_id = id;
    shot->start_yaw * 1;
}

void camera_shot_update(void) {
    float y;
    float x;
    Shot *shot;
    float turn;
    Fighter *f;
    float old;
    float z;
    Mtx *m;

    f = g_camera_shot_fighter;
    shot = &g_camera_shot_table[g_camera_shot_id];
    m = &f->last_pose_matrices[2].cur;
    turn = math_fixed12_to_float(shot->end_yaw);
    x = m->x;
    y = ((f->last_root_matrix->y > m->y) ? (f->last_root_matrix->y) : (m->y)) + (shot->end_height / 1000.0f);
    z = m->z;
    if (g_camera_state.mode_time < 4)
        camera_shot_begin(g_camera_shot_id, g_round_winner_side);
    old = g_camera_state.yaw;
    if (g_camera_shot_id < 20) {
        if (f->side != 0)
            turn = -turn;
        g_camera_state.yaw += math_wrap_half_turn((f->angle + turn) - old) * math_fixed12_to_float(shot->yaw_ease);
    }
    else
    {
        x = x + 0.3f;
        if (math_wrap_half_turn(old) < 0.1796875f)
            g_camera_state.yaw += (math_wrap_half_turn((f->angle + turn) - g_camera_state.yaw) * math_fixed12_to_float(shot->yaw_ease)) * 1.5f;
        else
            g_camera_state.yaw += 0.000244140625f;
    }
    g_camera_state.pitch += math_wrap_half_turn(math_fixed12_to_float(shot->end_pitch) - g_camera_state.pitch) * math_fixed12_to_float(shot->pitch_ease);
    g_camera_state.distance += ((shot->end_distance / 1000.0f) - g_camera_state.distance) * math_fixed12_to_float(shot->distance_ease);
    if (f->character.i_5C30 == 19)
    {
        float lo = 2.5f;
        float v = g_camera_state.distance;

        g_camera_state.distance = v < lo ? lo : v;
    }
    camera_ease_target(x, y, z, math_fixed12_to_float(shot->target_ease));
}
