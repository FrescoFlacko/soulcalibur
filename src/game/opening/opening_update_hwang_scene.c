/* @unit 8c0d5260-8c0d54c0 -round=zero -speed */
#include "game/opening_scene.h"

extern void wind_init_rotating_strongest(void);
extern void wind_update_turning(void);
extern void opening_draw_hwang_background(void);
extern Vec4 g_wind_vector;

void opening_update_hwang_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    int time = t->frames;
    SceneWork *w = g_task_current_work;
    int mode = w->mode;
    int sel = w->sel;
    int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[w->fighter];
    CameraState *c;
    SceneModel *model;
    SceneCamera *v;
    Mtx *m;
    unsigned int i;
    int step = w->step;

    if (frame == 0)
        wind_init_rotating_strongest();
    wind_update_turning();
    p->wind = g_wind_vector;
    opening_draw_hwang_background();
    if (frame == 0) {
        c = &g_camera_state;
        c->mode = 16;
        c->distance = 2.0f;
        c->target_x = c->target_y = 1.5f;
        c->target_z = 0.0f;
        c->pitch = 0.0f;
        c->roll = 0.0f;
        c->yaw = 0.0f;
    }
    if (frame >= 5) {
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        for (i = 0; i < s->nmtx[0]; i++) {
            math_mtx_rot_zyx(m, 0.0f, 0.0f, 0.0f);
            m->m32 = 0.0f;
            m->m31 = 0.0f;
            m->m30 = 0.0f;
            m->m23 = 1.0f;
            m->m13 = 1.0f;
            m->m03 = 1.0f;
            m->m33 = 1.0f;
            m++;
        }
        model_draw_shape(model, &v->view[1]);
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    camera_play_track(p, frame);
    t->frames++;
    if (frame > 0) {
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
        p->active = 1;
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
    if (frame == 350)
        fade_start(6, 5);
}
