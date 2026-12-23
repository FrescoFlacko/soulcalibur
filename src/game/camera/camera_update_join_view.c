/* @unit 8c0c8180-8c0c8280 -round=zero -speed */
#include "game/opening_scene.h"

extern int g_win_streak_side;

void camera_update_join_view(void)
{
    Fighter *p = &g_fighters[g_win_streak_side];
    Mtx *m = (Mtx *)(p->pose_matrices + 0x100);
    float r, sn, cs;

    if (p->ringout_state == 0) {
        if (g_camera_state.mode_time == 0) {
            g_camera_state.ease_rate = 0.25f;
            g_camera_state.yaw = p->heading - 0.125f;
        }
        r = g_camera_state.mode_time * 0.004f - 0.6f;
        g_camera_state.yaw += 1.0f / 2048.0f;
        fsca((int)(p->heading * 65536.0f), &sn, &cs);
        g_camera_state.target_x = m->m30 + sn * r;
        g_camera_state.target_y = m->m31;
        g_camera_state.target_z = m->m32 + cs * r;
        g_camera_state.distance += (1.5f - g_camera_state.distance) * 0.0625f;
    }
}
