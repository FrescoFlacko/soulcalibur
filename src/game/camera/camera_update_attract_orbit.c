/* @unit 8c0c8020-8c0c8180 -round=zero -speed */
extern int rand(void);

typedef struct {
    int mode;
    int pad_04[17];
    float target_x;
    float target_y;
    float target_z;
    float unk_54;
    float distance;
    int pad_5C[3];
    float pitch;
    int pad_6C[3];
    int keep_above_ground;
    float yaw;
    float yaw_step;
    float blend_rate;
    int pad_88[7];
    int previous_mode;
} CameraData;

typedef struct {
    unsigned char pad_00[0x5db0];
    float *hip_matrix;
    unsigned char pad_5db4[0x7908 - 0x5db4];
    float facing_yaw;
} AttractFighter;

extern CameraData g_camera_state;
extern AttractFighter g_fighters;
extern int g_match_scene_time;
extern int g_system_mode_time;

void camera_update_attract_orbit(int flag)
{
    if (flag != 0) {
        AttractFighter *b = &g_fighters;
        g_camera_state.mode = 23;
        g_camera_state.yaw = b->facing_yaw + (float)g_match_scene_time * 0.001f - 0.0625f;
        g_camera_state.pitch = 0.0625f;
        g_camera_state.target_x = b->hip_matrix[12];
        g_camera_state.target_y = 1.0f;
        g_camera_state.target_z = b->hip_matrix[14];
        g_camera_state.distance = 2.5f;
        g_camera_state.blend_rate = 1.0f;
    } else if (g_system_mode_time % 180 == 0) {
        g_camera_state.mode = g_camera_state.previous_mode = rand() % 3 + 5;
        g_camera_state.pitch = -((float)rand() / 32768.0f) / 4.0f + 0.03125f;
        g_camera_state.pitch = (g_camera_state.pitch < 0.03125f) ? 0.03125f : g_camera_state.pitch;
        g_camera_state.yaw = (float)rand() / 32768.0f;
        g_camera_state.distance = (float)rand() / 16384.0f + 2.0f;
        g_camera_state.blend_rate = 0.1f;
    }
    g_camera_state.keep_above_ground = 1;
}
