/* @unit 8c0c8020-8c0c8180 -round=zero -speed */
/* Circles the camera around the fighters in the attract mode. */
#include "game/sc_gameplay_defs.h"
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
    int stay_above_floor;
    float yaw;
    float yaw_speed;
    float ease_rate;
    int pad_88[7];
    int last_mode;
} CameraData;

typedef struct {
    unsigned char pad_00[0x5db0];
    float *root_matrix;
    unsigned char pad_5db4[0x7908 - 0x5db4];
    float heading;
} AttractFighter;

extern CameraData g_camera_state;
extern AttractFighter g_fighters;
extern int g_match_scene_time;
extern int g_system_mode_time;

/* The slow circle around one fighter. */
#define ORBIT_YAW_STEP 0.001f
#define ORBIT_START_YAW 0.0625f
#define ORBIT_PITCH 0.0625f
#define ORBIT_DISTANCE 2.5f

/* Every three seconds a new random view of one or both fighters. */
#define VIEW_FRAMES 180
#define VIEW_CAMERA_MODES 3
#define RAND_RANGE 32768.0f
#define VIEW_MIN_PITCH 0.03125f
#define VIEW_PITCH_DIVISOR 4.0f
#define VIEW_DISTANCE_DIVISOR 16384.0f
#define VIEW_EASE_RATE 0.1f

void camera_update_attract_orbit(int flag)
{
    if (flag != 0) {
        AttractFighter *attract_fighter = &g_fighters;
        g_camera_state.mode = SC_CAM_MANUAL;
        g_camera_state.yaw =
            attract_fighter->heading + (float)g_match_scene_time * ORBIT_YAW_STEP - ORBIT_START_YAW;
        g_camera_state.pitch = ORBIT_PITCH;
        g_camera_state.target_x = attract_fighter->root_matrix[12];
        g_camera_state.target_y = 1.0f;
        g_camera_state.target_z = attract_fighter->root_matrix[14];
        g_camera_state.distance = ORBIT_DISTANCE;
        g_camera_state.ease_rate = 1.0f;
    } else if (g_system_mode_time % VIEW_FRAMES == 0) {
        g_camera_state.mode = g_camera_state.last_mode =
            rand() % VIEW_CAMERA_MODES + SC_CAM_FOLLOW_BOTH;
        g_camera_state.pitch = -((float)rand() / RAND_RANGE) / VIEW_PITCH_DIVISOR + VIEW_MIN_PITCH;
        g_camera_state.pitch =
            (g_camera_state.pitch < VIEW_MIN_PITCH) ? VIEW_MIN_PITCH : g_camera_state.pitch;
        g_camera_state.yaw = (float)rand() / RAND_RANGE;
        g_camera_state.distance = (float)rand() / VIEW_DISTANCE_DIVISOR + 2.0f;
        g_camera_state.ease_rate = VIEW_EASE_RATE;
    }
    g_camera_state.stay_above_floor = 1;
}
