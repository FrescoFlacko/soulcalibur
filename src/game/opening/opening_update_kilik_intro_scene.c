/* @unit 8c0d1560-8c0d18e0 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    int id;
    float x, y;
    float dx;
    float dy;
} PanelWork;

extern Vec4 g_wind_vector;
extern char g_opening_kilik_speed_lines_task_name[], g_opening_kilik_gradient_bands_task_name[], g_opening_kilik_red_gradient_task_name[];
extern void demo_speed_lines_spawn_horizontal();
extern void demo_gradient_bands_horizontal();
extern void opening_scroll_red_gradient_task();
extern void wind_init_random_gusts(void);
extern void wind_update_gusting(void);

void opening_update_kilik_intro_scene(void)
{
    Mtx *m;
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = s->slot[w->sel].frame;
    Task *n;
    int step = w->step;
    int mode = w->mode;
    int time = t->frames;
    Fighter *p = &g_fighters[w->fighter];
    PanelWork *pw;

    model_set_weapon_flex_enabled(p->side, 0);
    if (frame == 0) {
        g_camera_state.mode = 23;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.distance = 3.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        wind_init_random_gusts();
        camera_start_track(81);
    }
    wind_update_gusting();
    p->wind = g_wind_vector;
    if (frame == 1) {
        n = task_create(0, 1, demo_speed_lines_spawn_horizontal, g_opening_kilik_speed_lines_task_name);
        n->wait = 89;
        n->param = 0;
        n->state = 2;
        n = task_create(0, 1, demo_gradient_bands_horizontal, g_opening_kilik_gradient_bands_task_name);
        n->wait = 89;
        n->state = 2;
    }
    if (frame > 0) {
        p->active = 1;
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
    }
    if (frame > 0 && frame < 90)
        camera_play_track(p, (float)frame + 1.0f);
    if (frame > 2 && frame < 90) {
        m = (Mtx *)(p->pose_matrices + 0x1800);
        m->m30 = 0.0f;
        m->m31 = 0.0f;
        m->m32 = 0.0f;
        math_mtx_rot_zyx(m, 0.0f, 0.0f, 0.0f);
    }
    if (frame == 90) {
        m = (Mtx *)(p->pose_matrices + 0x1800);
        m->m30 = 0.0f;
        m->m31 = 100.0f;
        m->m32 = 0.0f;
        p->py = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 1.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.distance = 3.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.roll = 0.0f;
    }
    if (frame >= 90 && frame < 134) {
        if (frame == 90)
            fade_start(0, 0);
        g_camera_state.distance = 0.6f;
        g_camera_state.target_y += 0.002525f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.roll = 0.0f;
        if (frame == 110)
            fade_start(6, 24);
    }
    if (frame == 90) {
        n = task_create(0, 1, opening_scroll_red_gradient_task, g_opening_kilik_red_gradient_task_name);
        pw = (PanelWork *)(n + 1);
        pw->x = 0.0f;
        pw->y = 0.0f;
        pw->dx = 0.0f;
        pw->dy = 3.0f;
    }
    if (frame >= 133 && frame < 208) {
        if (frame == 134)
            fade_start(0, 0);
        g_camera_state.target_y = 1.55f;
        g_camera_state.distance = 0.63f;
        g_camera_state.pitch = 0.005f;
        g_camera_state.yaw = 0.11f;
        g_camera_state.roll = 0.0f;
        if (frame == 180)
            fade_start(6, 27);
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    s->slot[sel].frame++;
}
