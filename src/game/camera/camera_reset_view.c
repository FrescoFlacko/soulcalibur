/* @unit 8c0c6580-8c0c66e0 -round=zero -speed */
#include "game/raw_access.h"
/* Better: explicit fields so offset arithmetic matches! */
typedef struct {
    int mode;
    int frame;
    char pad_08[0x48 - 0x08];
    float target_x, target_y, target_z;
    float unk_54, distance, min_distance, max_distance, distance_step, pitch, min_pitch, max_pitch, pitch_step;
    int keep_above_ground;
    float yaw, yaw_step, blend_rate, unk_88, unk_8C;
    float shake_state, shake_x, shake_y, shake_z, shake_decay;
    int previous_mode;
    float roll;
    int unk_AC;
    int pad_index;
    int unk_B4;
    float sway_pitch, sway_yaw, sway_roll;
    char offset_x[0xD4 - 0xC4];
    float distance_offset, smoothed_x, smoothed_y, smoothed_z;
    float unk_E4, smoothed_distance, smoothed_pitch, smoothed_yaw, smoothed_roll;
    float unk_F8, view_pitch, view_yaw, view_roll;
    float unk_108;
    float m00, m01, m02, m03;
    float m10, m11, m12, m13;
    float m20, m21, m22, m23;
    float eye_x, eye_y, eye_z, eye_w;
    int throw_shot_override;
} CameraData;

extern CameraData g_camera_state;
extern float g_camera_orbit_blend;

void camera_reset_view(void)
{
    g_camera_state.frame = 0;
    g_camera_state.yaw = 0.0f;
    g_camera_state.pitch = 0.0f;
    g_camera_state.view_pitch = g_camera_state.view_yaw = g_camera_state.view_roll = 0.0f;
    g_camera_state.distance = 5.0f;
    g_camera_state.min_distance = 1.0f;
    g_camera_state.max_distance = 32.767f;
    g_camera_state.target_x = g_camera_state.target_y = g_camera_state.target_z = g_camera_state.distance_step = g_camera_state.pitch_step = g_camera_state.yaw_step = 0.0f;
    g_camera_state.smoothed_x = g_camera_state.smoothed_y = g_camera_state.smoothed_z = 0.0f;
    g_camera_state.target_y = 1.5f;
    g_camera_state.sway_pitch = g_camera_state.sway_yaw = 0.0f;
    g_camera_state.smoothed_pitch = g_camera_state.smoothed_yaw = g_camera_state.smoothed_roll = 0.0f;
    g_camera_state.blend_rate = g_camera_state.unk_88 = g_camera_state.unk_8C = 0.0f;
    g_camera_state.roll = g_camera_state.sway_roll = g_camera_state.distance_offset = 0.0f;
    g_camera_state.min_pitch = -0.25f;
    g_camera_state.max_pitch = 0.25f;
    g_camera_state.shake_x = g_camera_state.shake_y = g_camera_state.shake_z = 0.0f;
    g_camera_state.keep_above_ground = 0;
    g_camera_state.shake_decay = 0.75f;
    g_camera_orbit_blend = 1.0f;
    g_camera_state.m00 = g_camera_state.m01 = g_camera_state.m02 = g_camera_state.m03 = 0.0f;
    g_camera_state.m10 = g_camera_state.m11 = g_camera_state.m12 = g_camera_state.m13 = 0.0f;
    g_camera_state.m20 = g_camera_state.m21 = g_camera_state.m22 = g_camera_state.m23 = 0.0f;
    g_camera_state.eye_x = 0.0f;
    g_camera_state.eye_y = 1.5f;
    g_camera_state.eye_z = 3.0f;
    g_camera_state.eye_w = 0.0f;
}

void camera_set_eye_pose(float x, float y, float z, float tx, float ty, float tz)
{
    g_camera_state.eye_x = x;
    g_camera_state.eye_y = y;
    g_camera_state.eye_z = z;
    g_camera_state.view_pitch = tx;
    g_camera_state.view_yaw = ty;
    g_camera_state.view_roll = tz;
}
