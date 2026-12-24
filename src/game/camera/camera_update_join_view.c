/* @unit 8c0c8180-8c0c8280 -round=zero -speed */
/* Camera for a new challenger. */
#include "game/opening_scene.h"
#include "game/sc_gameplay_defs.h"

extern int g_win_streak_side;

#define HEAD_MATRIX 0x100
#define JOIN_EASE_RATE 0.25f
#define JOIN_START_YAW 0.125f
#define JOIN_SHIFT_STEP 0.004f /* slides along the fighter's facing, from behind to the front */
#define JOIN_START_SHIFT 0.6f
#define JOIN_YAW_STEP (1.0f / 2048.0f)
#define JOIN_DISTANCE 1.5f
#define JOIN_DISTANCE_RATE 0.0625f

void camera_update_join_view(void)
{
    Fighter *p = &g_fighters[g_win_streak_side];
    Mtx *head = (Mtx *)(p->pose_matrices + HEAD_MATRIX);
    float shift, sine, cosine;

    if (p->ringout_state == 0) {
        if (g_camera_state.mode_time == 0) {
            g_camera_state.ease_rate = JOIN_EASE_RATE;
            g_camera_state.yaw = p->heading - JOIN_START_YAW;
        }
        shift = g_camera_state.mode_time * JOIN_SHIFT_STEP - JOIN_START_SHIFT;
        g_camera_state.yaw += JOIN_YAW_STEP;
        fsca((int)(p->heading * SC_ANGLE_UNITS), &sine, &cosine);
        g_camera_state.target_x = head->m30 + sine * shift;
        g_camera_state.target_y = head->m31;
        g_camera_state.target_z = head->m32 + cosine * shift;
        g_camera_state.distance += (JOIN_DISTANCE - g_camera_state.distance) * JOIN_DISTANCE_RATE;
    }
}
