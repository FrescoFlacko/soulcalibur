/* @unit 8c0c7a40-8c0c7e60 -round=zero -speed */
#include "game/opening_scene.h"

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

void camera_setup_pose_shot(int n, int who)
{
    CameraShot *e;
    Fighter *p;
    Mtx *m;
    float a, b;

    g_camera_pose_shot_number = n;
    g_camera_state.stay_above_floor = 1;
    if (n == -1) {
        g_camera_state.mode = g_camera_state.last_mode = 5;
        g_camera_state.ease_rate = 0.015625f;
        g_camera_state.pitch = -0.125f;
        g_camera_state.yaw = g_camera_state.view_yaw;
        g_camera_state.min_pitch = -0.25f;
        g_camera_state.max_pitch = 0.25f;
    } else {
        e = &g_camera_pose_shots[n];
        p = g_camera_pose_shot_fighter = &g_fighters[who];
        m = (Mtx *)(p->last_pose_matrices + 0x100);
        a = e->start_pitch / 4096.0f;
        b = e->start_yaw / 4096.0f;
        if (p->side && n < 20)
            b = -b;
        g_camera_state.mode = g_camera_state.last_mode = 10;
        g_camera_state.ease_rate = 1.0f;
        g_camera_state.angle_ease_rate = g_camera_state.position_ease_rate = 0.0f;
        g_camera_state.distance = e->start_distance / 1000.0f;
        g_camera_state.target_x = m->m30;
        g_camera_state.target_y = (((Mtx *)p->last_root_matrix)->m31 > m->m31 ? ((Mtx *)p->last_root_matrix)->m31 : m->m31) + e->start_height / 1000.0f;
        g_camera_state.target_z = m->m32;
        g_camera_state.yaw = math_wrap_half_turn(p->ry + b);
        g_camera_state.pitch = a;
        if (g_camera_pose_shot_number >= 20)
            g_camera_state.target_x += 0.2f;
    }
}

void camera_set_pose_shot(int n, int who)
{
    CameraShot *e;

    e = &g_camera_pose_shots[n];
    g_camera_pose_shot_fighter = &g_fighters[who];
    g_camera_pose_shot_number = n;
    e->start_distance;
}

void camera_update_pose_shot(void)
{
    int n;
    CameraShot *e;
    Fighter *p;
    Mtx *m;
    float a, b, c, x, y, z;

    p = g_camera_pose_shot_fighter;
    n = g_camera_pose_shot_number;
    e = &g_camera_pose_shots[n];
    m = (Mtx *)(p->last_pose_matrices + 0x100);
    a = e->end_yaw / 4096.0f;
    x = m->m30;
    y = ((((Mtx *)p->last_root_matrix)->m31, ((Mtx *)p->last_root_matrix)->m31) > m->m31 ? ((Mtx *)p->last_root_matrix)->m31 : m->m31) + e->end_height / 1000.0f;
    z = m->m32;
    if (g_camera_state.mode_time < 4) {
        camera_setup_pose_shot(n, g_round_winner_side);
        return;
    }
    if (0) g_camera_state.ease_rate = g_camera_state.angle_ease_rate; /* SHC regalloc barrier */
    if (n < 20) {
        if (p->side)
            a = -a;
        b = e->yaw_rate / 4096.0f;
        c = b / 64.0f * 11.0f;
        g_camera_state.yaw += math_scale_clamp_step(math_wrap_half_turn(p->ry + a - g_camera_state.yaw), b, 0.00048828125f > c ? 0.00048828125f : c, 0.0f);
    }
    g_camera_state.pitch += math_scale_clamp_step(math_wrap_half_turn(e->end_pitch / 4096.0f - g_camera_state.pitch), e->pitch_rate / 4096.0f, 0.002685546875f, 0.0f);
    g_camera_state.distance += (e->end_distance / 1000.0f - g_camera_state.distance) * (e->distance_rate / 4096.0f);
    if (p->character == 19)
        g_camera_state.distance = 2.5f > g_camera_state.distance ? 2.5f : g_camera_state.distance;
    camera_ease_target(x, y, z, e->target_rate / 4096.0f);
}
