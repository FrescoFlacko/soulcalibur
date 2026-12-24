/* @unit 8c0c7a40-8c0c7e60 -round=zero -speed */
/* Camera for win poses. */
#include "game/opening_scene.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    unsigned short target_rate;
    unsigned short distance_rate;
    unsigned short yaw_rate;
    unsigned short pitch_rate;
    unsigned short start_distance;
    unsigned short end_distance;
    short start_height;
    short end_height;
    short start_yaw;
    short end_yaw;
    short start_pitch;
    short end_pitch;
} CameraShot;

extern CameraShot g_camera_pose_shots[];
extern int g_camera_pose_shot_number;
extern Fighter *g_camera_pose_shot_fighter;
extern int g_round_winner_side;
extern float math_wrap_half_turn(float x);
extern float math_scale_clamp_step(float d, float rate, float max, float min);
extern void camera_ease_target(float x, float y, float z, float t);

/* Shots from FIXED_YAW_SHOTS on do not turn with the side the fighter stands on. */
#define FIXED_YAW_SHOTS 20
#define FIXED_YAW_SHOT_SHIFT_X 0.2f
#define POSE_SHOT_EASE_RATE 0.015625f
#define POSE_SHOT_PITCH (-0.125f)
#define HEAD_MATRIX 0x100 /* the fifth of a row of 64-byte matrices */
#define POSE_SHOT_SETUP_FRAMES 4 /* the shot is set up again in each of its first frames */
#define YAW_MIN_STEP_SCALE_64THS 64.0f
#define YAW_MIN_STEP_SCALE 11.0f
#define YAW_LEAST_STEP 0.00048828125f
#define PITCH_MAX_STEP 0.002685546875f
#define INFERNO_MIN_DISTANCE 2.5f

void camera_setup_pose_shot(int shot_no, int side)
{
    CameraShot *camera_shot;
    Fighter *p;
    Mtx *head;
    float pitch, yaw;

    g_camera_pose_shot_number = shot_no;
    g_camera_state.stay_above_floor = 1;
    if (shot_no == -1) {
        g_camera_state.mode = g_camera_state.last_mode = SC_CAM_FOLLOW_BOTH;
        g_camera_state.ease_rate = POSE_SHOT_EASE_RATE;
        g_camera_state.pitch = POSE_SHOT_PITCH;
        g_camera_state.yaw = g_camera_state.view_yaw;
        g_camera_state.min_pitch = -SC_QUARTER_TURN;
        g_camera_state.max_pitch = SC_QUARTER_TURN;
    } else {
        camera_shot = &g_camera_pose_shots[shot_no];
        p = g_camera_pose_shot_fighter = &g_fighters[side];
        head = (Mtx *)(p->last_pose_matrices + HEAD_MATRIX);
        pitch = camera_shot->start_pitch / SC_FIXED_ONE;
        yaw = camera_shot->start_yaw / SC_FIXED_ONE;
        if (p->side && shot_no < FIXED_YAW_SHOTS)
            yaw = -yaw;
        g_camera_state.mode = g_camera_state.last_mode = SC_CAM_POSE_SHOT;
        g_camera_state.ease_rate = 1.0f;
        g_camera_state.angle_ease_rate = g_camera_state.position_ease_rate = 0.0f;
        g_camera_state.distance = camera_shot->start_distance / SC_MILLI;
        g_camera_state.target_x = head->m30;
        g_camera_state.target_y =
            (((Mtx *)p->last_root_matrix)->m31 > head->m31 ? ((Mtx *)p->last_root_matrix)->m31
                                                           : head->m31) +
            camera_shot->start_height / SC_MILLI;
        g_camera_state.target_z = head->m32;
        g_camera_state.yaw = math_wrap_half_turn(p->ry + yaw);
        g_camera_state.pitch = pitch;
        if (g_camera_pose_shot_number >= FIXED_YAW_SHOTS)
            g_camera_state.target_x += FIXED_YAW_SHOT_SHIFT_X;
    }
}

void camera_set_pose_shot(int shot_no, int who)
{
    CameraShot *camera_shot;

    camera_shot = &g_camera_pose_shots[shot_no];
    g_camera_pose_shot_fighter = &g_fighters[who];
    g_camera_pose_shot_number = shot_no;
    camera_shot->start_distance;
}

void camera_update_pose_shot(void)
{
    int shot_no;
    CameraShot *camera_shot;
    Fighter *p;
    Mtx *head;
    float yaw, yaw_rate, yaw_step, x, y, z;

    p = g_camera_pose_shot_fighter;
    shot_no = g_camera_pose_shot_number;
    camera_shot = &g_camera_pose_shots[shot_no];
    head = (Mtx *)(p->last_pose_matrices + HEAD_MATRIX);
    yaw = camera_shot->end_yaw / SC_FIXED_ONE;
    x = head->m30;
    y = ((((Mtx *)p->last_root_matrix)->m31, ((Mtx *)p->last_root_matrix)->m31) > head->m31
             ? ((Mtx *)p->last_root_matrix)->m31
             : head->m31) +
        camera_shot->end_height / SC_MILLI;
    z = head->m32;
    if (g_camera_state.mode_time < POSE_SHOT_SETUP_FRAMES) {
        camera_setup_pose_shot(shot_no, g_round_winner_side);
        return;
    }
    if (0)
        g_camera_state.ease_rate = g_camera_state.angle_ease_rate; /* SHC regalloc barrier */
    if (shot_no < FIXED_YAW_SHOTS) {
        if (p->side)
            yaw = -yaw;
        yaw_rate = camera_shot->yaw_rate / SC_FIXED_ONE;
        yaw_step = yaw_rate / YAW_MIN_STEP_SCALE_64THS * YAW_MIN_STEP_SCALE;
        g_camera_state.yaw +=
            math_scale_clamp_step(math_wrap_half_turn(p->ry + yaw - g_camera_state.yaw), yaw_rate,
                                  YAW_LEAST_STEP > yaw_step ? YAW_LEAST_STEP : yaw_step, 0.0f);
    }
    g_camera_state.pitch += math_scale_clamp_step(
        math_wrap_half_turn(camera_shot->end_pitch / SC_FIXED_ONE - g_camera_state.pitch),
        camera_shot->pitch_rate / SC_FIXED_ONE, PITCH_MAX_STEP, 0.0f);
    g_camera_state.distance += (camera_shot->end_distance / SC_MILLI - g_camera_state.distance) *
                               (camera_shot->distance_rate / SC_FIXED_ONE);
    if (p->character == SC_CHAR_INFERNO)
        g_camera_state.distance = INFERNO_MIN_DISTANCE > g_camera_state.distance
                                      ? INFERNO_MIN_DISTANCE
                                      : g_camera_state.distance;
    camera_ease_target(x, y, z, camera_shot->target_rate / SC_FIXED_ONE);
}
