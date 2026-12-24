/* @unit 8c0c6420-8c0c6580 -round=zero -speed */
/* Puts every field of the camera back to its start value. */
#include "game/raw_access.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int mode;
    int mode_time;
    char pad_08[0x48 - 0x08];
    float target_x, target_y, target_z;
    float unk_54, distance, min_distance, max_distance, distance_speed, pitch, min_pitch, max_pitch,
        pitch_speed;
    int stay_above_floor;
    float yaw, yaw_speed, ease_rate, angle_ease_rate, position_ease_rate;
    float shake_state, shake_offset_x, shake_offset_y, shake_offset_z, shake_decay;
    int last_mode;
    float roll;
    int unk_AC;
    int pad_index;
    int input_locked;
    float pitch_offset, yaw_offset, roll_offset;
    char pad_C4[0xD4 - 0xC4];
    float distance_offset, smoothed_x, smoothed_y, smoothed_z;
    float unk_E4, smoothed_distance, smooth_pitch, smooth_yaw, smooth_roll;
    float unk_F8, view_pitch, view_yaw, view_roll;
    float unk_108;
    float m00, m01, m02, m03;
    float m10, m11, m12, m13;
    float m20, m21, m22, m23;
    float eye_x, eye_y, eye_z, eye_w;
    int throw_shot_override, last_throw_shot_override;
} CameraData;

extern CameraData g_camera_state;
extern float g_camera_orbit_blend;
extern float g_camera_turn_speed_limit;

#define RESET_DISTANCE 5.0f
#define RESET_MAX_DISTANCE 32.767f
#define RESET_TARGET_HEIGHT 1.5f
#define RESET_TURN_SPEED_LIMIT (1.0f / 360.0f) /* one degree */
#define RESET_SHAKE_DECAY 0.75f

void camera_reset(void)
{
    g_camera_state.mode_time = 0;
    g_camera_state.yaw = 0.0f;
    g_camera_state.pitch = 0.0f;
    g_camera_state.view_pitch = g_camera_state.view_yaw = g_camera_state.view_roll = 0.0f;
    g_camera_state.distance = RESET_DISTANCE;
    g_camera_state.min_distance = 1.0f;
    g_camera_state.max_distance = RESET_MAX_DISTANCE;
    g_camera_state.target_x = g_camera_state.target_y = g_camera_state.target_z =
        g_camera_state.distance_speed = g_camera_state.pitch_speed = g_camera_state.yaw_speed =
            0.0f;
    g_camera_state.smoothed_x = g_camera_state.smoothed_y = g_camera_state.smoothed_z = 0.0f;
    g_camera_state.target_y = RESET_TARGET_HEIGHT;
    g_camera_state.input_locked = 1;
    g_camera_turn_speed_limit = RESET_TURN_SPEED_LIMIT;
    g_camera_state.pitch_offset = g_camera_state.yaw_offset = 0.0f;
    g_camera_state.smooth_pitch = g_camera_state.smooth_yaw = g_camera_state.smooth_roll = 0.0f;
    g_camera_state.ease_rate = g_camera_state.angle_ease_rate = g_camera_state.position_ease_rate =
        0.0f;
    g_camera_state.roll = g_camera_state.roll_offset = g_camera_state.distance_offset = 0.0f;
    g_camera_state.min_pitch = -SC_QUARTER_TURN;
    g_camera_state.max_pitch = SC_QUARTER_TURN;
    g_camera_state.shake_offset_x = g_camera_state.shake_offset_y = g_camera_state.shake_offset_z =
        0.0f;
    g_camera_state.stay_above_floor = 0;
    g_camera_state.unk_AC = 1;
    g_camera_state.shake_decay = RESET_SHAKE_DECAY;
    g_camera_orbit_blend = 1.0f;
    g_camera_state.m00 = g_camera_state.m01 = g_camera_state.m02 = g_camera_state.m03 = 0.0f;
    g_camera_state.m10 = g_camera_state.m11 = g_camera_state.m12 = g_camera_state.m13 = 0.0f;
    g_camera_state.m20 = g_camera_state.m21 = g_camera_state.m22 = g_camera_state.m23 = 0.0f;
    g_camera_state.eye_x = g_camera_state.eye_y = g_camera_state.eye_z = g_camera_state.eye_w =
        0.0f;
    g_camera_state.ease_rate = 1.0f;
    g_camera_state.mode = SC_CAM_OFF;
    g_camera_state.throw_shot_override = 0;
    g_camera_state.last_throw_shot_override = 0;
}
