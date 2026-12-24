/* @unit 8c034f40-8c035380 @fill NOP:00 -round=zero -speed */
/* Picks and runs the camera shot of a scripted scene. */
#include "game/combat.h"
#include "game/sc_gameplay_defs.h"

extern Fighter g_fighters[2];
extern Camera g_camera_state;
extern Shot g_camera_shot_table[];
extern int g_camera_shot_id;
extern Fighter *g_camera_shot_fighter;
extern int g_round_winner_side;
extern float math_fixed12_to_float(int angle);
extern float math_wrap_half_turn(float angle);
extern void camera_ease_target(float x, float y, float z, float w);

/* Shots from FIXED_YAW_SHOTS on do not turn with the side the fighter stands on. */
#define FIXED_YAW_SHOTS 20
#define FIXED_YAW_SHOT_SHIFT_X 0.2f
#define SHOT_EASE_RATE 0.015625f
#define SHOT_PITCH (-0.125f)
#define SHOT_SETUP_FRAMES 4 /* the shot is set up again in each of its first frames */
#define FIXED_YAW_SHOT_UPDATE_SHIFT_X 0.3f
#define FIXED_YAW_SHOT_TURN_END 0.1796875f /* after this angle it only drifts on */
#define FIXED_YAW_SHOT_TURN_SCALE 1.5f
#define FIXED_YAW_SHOT_DRIFT 0.000244140625f
#define INFERNO_MIN_DISTANCE 2.5f

void camera_shot_begin(int id, int side)
{
    int pitch_fixed;
    Camera *cam;
    Shot *shot;
    Fighter *f;
    Mtx *head;
    register float turn;
    g_camera_shot_id = id;
    cam = &g_camera_state;
    cam->stay_above_floor = 1;
    if ((-1) == id) {
        cam->mode = (cam->last_mode = SC_CAM_FOLLOW_BOTH);
        cam->ease_rate = SHOT_EASE_RATE;
        cam->pitch = SHOT_PITCH;
        cam->yaw = cam->view_yaw;
        cam->min_pitch = -SC_QUARTER_TURN;
        cam->max_pitch = SC_QUARTER_TURN;
    } else {
        shot = &g_camera_shot_table[id];
        f = (g_camera_shot_fighter = &g_fighters[side]);
        head = &f->last_pose_matrices[2].cur;
        turn = math_fixed12_to_float(shot->start_yaw);
        if ((f->side != 0) && (id < FIXED_YAW_SHOTS))
            turn = -turn;
        cam->mode = (cam->last_mode = SC_CAM_POSE_SHOT);
        cam->ease_rate = 1.0f;
        cam->angle_ease_rate = (cam->position_ease_rate = 0.0f);
        cam->distance = shot->start_distance / SC_MILLI;
        cam->target_x = head->x;
        cam->target_y =
            ((f->last_root_matrix->y > head->y) ? (f->last_root_matrix->y) : (head->y)) +
            (shot->start_height / SC_MILLI);
        cam->target_z = head->z;
        cam->yaw = math_wrap_half_turn(f->angle + turn);
        pitch_fixed = shot->start_pitch;
        cam->pitch = math_fixed12_to_float(pitch_fixed);
        if (g_camera_shot_id >= FIXED_YAW_SHOTS)
            cam->target_x += FIXED_YAW_SHOT_SHIFT_X;
    }
}

void camera_shot_select(int id, int side)
{
    Shot *shot = &g_camera_shot_table[id];

    g_camera_shot_fighter = &g_fighters[side];
    g_camera_shot_id = id;
    shot->start_yaw * 1;
}

void camera_shot_update(void)
{
    float y;
    float x;
    Shot *shot;
    float turn;
    Fighter *f;
    float old;
    float z;
    Mtx *head;

    f = g_camera_shot_fighter;
    shot = &g_camera_shot_table[g_camera_shot_id];
    head = &f->last_pose_matrices[2].cur;
    turn = math_fixed12_to_float(shot->end_yaw);
    x = head->x;
    y = ((f->last_root_matrix->y > head->y) ? (f->last_root_matrix->y) : (head->y)) +
        (shot->end_height / SC_MILLI);
    z = head->z;
    if (g_camera_state.mode_time < SHOT_SETUP_FRAMES)
        camera_shot_begin(g_camera_shot_id, g_round_winner_side);
    old = g_camera_state.yaw;
    if (g_camera_shot_id < FIXED_YAW_SHOTS) {
        if (f->side != 0)
            turn = -turn;
        g_camera_state.yaw +=
            math_wrap_half_turn((f->angle + turn) - old) * math_fixed12_to_float(shot->yaw_ease);
    } else {
        x = x + FIXED_YAW_SHOT_UPDATE_SHIFT_X;
        if (math_wrap_half_turn(old) < FIXED_YAW_SHOT_TURN_END)
            g_camera_state.yaw += (math_wrap_half_turn((f->angle + turn) - g_camera_state.yaw) *
                                   math_fixed12_to_float(shot->yaw_ease)) *
                                  FIXED_YAW_SHOT_TURN_SCALE;
        else
            g_camera_state.yaw += FIXED_YAW_SHOT_DRIFT;
    }
    g_camera_state.pitch +=
        math_wrap_half_turn(math_fixed12_to_float(shot->end_pitch) - g_camera_state.pitch) *
        math_fixed12_to_float(shot->pitch_ease);
    g_camera_state.distance += ((shot->end_distance / SC_MILLI) - g_camera_state.distance) *
                               math_fixed12_to_float(shot->distance_ease);
    if (f->character.i_5C30 == SC_CHAR_INFERNO) {
        float least = INFERNO_MIN_DISTANCE;
        float distance = g_camera_state.distance;

        g_camera_state.distance = distance < least ? least : distance;
    }
    camera_ease_target(x, y, z, math_fixed12_to_float(shot->target_ease));
}
