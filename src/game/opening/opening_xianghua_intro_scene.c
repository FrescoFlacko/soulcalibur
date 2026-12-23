/* @unit 8c0d18e0-8c0d1e60 -round=zero -speed */
#include "game/opening_scene.h"
extern void opening_update_xianghua_intro_scene();
extern char g_opening_xianghua_intro_scene_task_name[];
void opening_init_xianghua_intro_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;
    p = &g_fighters[SEL.fighter];
    p->px = 0.0f;
    p->py = 10.0f;
    p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_xianghua_intro_scene, g_opening_xianghua_intro_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 207;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    w->rot_x = 0.0f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    wind_clear();
}
typedef struct {
    int id;
    float x, y;
    float dx;
    float dy;
} PanelWork;
extern Vec4 g_wind_vector;
extern Vec4 g_opening_xianghua_intro_wind_start, g_opening_xianghua_intro_wind_middle, g_opening_xianghua_intro_wind_end;
extern char g_opening_xianghua_speed_lines_task_name[], g_opening_xianghua_gradient_bands_task_name[], g_opening_xianghua_blue_gradient_task_name[];
extern void demo_speed_lines_spawn_vertical();
extern void demo_gradient_bands_vertical();
extern void opening_scroll_blue_gradient_task();
extern void wind_init_from_vector(Vec4 *v);
extern void wind_update_steady(void);
void opening_update_xianghua_intro_scene(void)
{
    SceneWork *w;
    PanelWork *pw;
    Task *t;
    SceneState *s;
    Vec3 *ang;
    int mode;
    Task *n;
    int frame;
    Mtx *m;
    int k;
    int sel;
    Fighter *p;
    Vec4 v;
    s = &g_opening_state;
    t = g_task_current;
    w = g_task_current_work;
    k = 6;
    frame = s->slot[w->sel].frame;
    sel = w->sel;
    p = &g_fighters[w->fighter];

    if (frame == 0)
        camera_start_track(79);

    if (frame == 1) {

        n = task_create(0, 1, demo_speed_lines_spawn_vertical, g_opening_xianghua_speed_lines_task_name);
        n->wait = 89;
        if (0) p->active = 0; n->param = 0; /* SHC regalloc barrier */
    while (0); /* SHC regalloc barrier */

        n->state = 2;
    if (0) p->active = 0; /* SHC regalloc barrier */

        n = task_create(0, 1, demo_gradient_bands_vertical, g_opening_xianghua_gradient_bands_task_name);
        n->wait = 89;
        n->state = 2;
    if (0) k = 2; /* SHC regalloc barrier */

    if (0) t = 0; /* SHC regalloc barrier */

    }

    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    if (0) p->active = 0; /* SHC regalloc barrier */
    if (0) t->frames++; /* SHC regalloc barrier */

    if (frame > 0 && frame < 90)
        k = 4;
    if (frame >= 90)
        k = 2;
    if (0) p->active = 0; /* SHC regalloc barrier */
    wind_update_steady();
    p->wind = g_wind_vector;
    if (frame > 1) {
        p->active = 1;
        opening_pose_fighter(p, 10, k, frame, 0);
    } else {
        p->active = 0;
    }
    if (frame > 1 && frame < 90) {
        m = (Mtx *)(p->pose_matrices + 0x1800);
        ang = (Vec3 *)&w->rot_x;
        m->m30 = 0.0f;
        m->m31 = 0.0f;
        m->m32 = 0.0f;

        math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
        camera_play_track(p, (float)frame + 1.0f);
        if (frame < 85)
            v = g_opening_xianghua_intro_wind_start;
        else
            v = g_opening_xianghua_intro_wind_middle;
        wind_init_from_vector(&v);
    }
    if (0) wind_init_from_vector(&v); /* SHC regalloc barrier */

    if (frame == 90) {
        n = task_create(0, 1, opening_scroll_blue_gradient_task, g_opening_xianghua_blue_gradient_task_name);
        pw = (PanelWork *)(n + 1);
        pw->x = 0.0f;
        pw->y = 0.0f;
        pw->dx = 0.0f;
        pw->dy = 2.0f;
        v = g_opening_xianghua_intro_wind_end;
        wind_init_from_vector(&v);
    }
    if (frame >= 90) {
        m = (Mtx *)(p->pose_matrices + 0x1800);
        m->m30 = 0.0f;
        m->m31 = 100.0f;
        m->m32 = 0.0f;
    }
    if (frame == 90) {
        p->py = 0.0f;
        p->px = 0.0f;
        g_camera_state.target_y = 1.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.roll = 0.0f;
    }
    if (frame >= 90 && frame <= 131) {
        p->py = 0.0f;
        p->px = 0.0f;
        g_camera_state.distance = 0.6f;
        g_camera_state.target_y = 1.4f;
        g_camera_state.target_x = 0.1f;
        g_camera_state.pitch = -0.03f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.roll = 0.0f;
        if (frame == 117)
            fade_start(6, 18);
    }
    if (frame == 131) {
        fade_start(0, 0);
        g_camera_state.distance = 0.83f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 0.35f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.12f;
        g_camera_state.roll = 0.0f;
    }
    if (frame >= 132 && frame <= 149) {
        g_camera_state.distance = 0.83f;
        g_camera_state.target_y -= 0.001f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.12f;
        g_camera_state.roll = 0.0f;
        if (frame == 145)
            fade_start(6, 8);
    }
    if (frame == 149 || frame == 148) {
        fade_start(0, 0);
        g_camera_state.distance = 0.6f;
        g_camera_state.target_y = 0.8f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.28f;
        g_camera_state.roll = 0.0f;
    }
    if (frame == 150)
        g_camera_state.target_y = 0.8f;
    if (frame >= 150 && frame <= 210) {
        fade_start(0, 0);
        g_camera_state.target_y += 0.001f;
    }

    t->frames++;
    s->slot[sel].frame++;
}
