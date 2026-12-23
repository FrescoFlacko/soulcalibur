/* @unit 8c0d4e20-8c0d5160 -round=zero -speed */
#include "game/opening_scene.h"

extern Vec4 g_wind_vector;
extern char g_opening_sophitia_light_curtain_task_name[];
extern void demo_light_curtain_glow_update();
extern void wind_init_diagonal_reverse(void);
extern void wind_update_steady(void);

void opening_update_sophitia_scene(void)
{
    SceneState *s = &g_opening_state;
    Vec3 *ang;
    Task *t = g_task_current;
    unsigned int i;
    SceneWork *w = g_task_current_work;
    int time = t->frames;
    int frame = s->slot[w->sel].frame;
    Task *n;
    int sel = w->sel;
    Fighter *p = &g_fighters[w->fighter];
    SceneCamera *v;
    SceneModel *model;
    CameraState *c;
    float *step;
    Vec3 *pos;
    Mtx *m;

    if (frame == 0) {
        n = task_create(0, 1, demo_light_curtain_glow_update, g_opening_sophitia_light_curtain_task_name);
        n->param = s->cur;
        n->frames = 0;
        wind_init_diagonal_reverse();
    }
    wind_update_steady();
    p->wind = g_wind_vector;
    p->ground_height = -20.0f;
    if (frame == 0) {
        c = &g_camera_state;
        c->mode = 22;
        c->distance = 8.0f;
        c->target_z = 0.0f;
        c->target_y = 0.0f;
        c->target_x = 0.0f;
        c->pitch = 0.0f;
        c->roll = 0.0f;
        c->yaw = 0.0f;
    }
    if (frame >= 5) {
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        pos = (Vec3 *)&w->pos_x;
        ang = (Vec3 *)&w->rot_x;
        step = &w->unk_14;
        for (i = 0; i < s->nmtx[0]; i++, m++) {
            math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
            /* debug print, compiled out */
            if (0) debug_print_stub(0, v);
            m->m30 = pos->x;
            m->m31 = pos->y;
            m->m32 = pos->z;
            m->m23 = 1.0f;
            m->m13 = 1.0f;
            m->m03 = 1.0f;
            m->m33 = 1.0f;
        }
        model_draw_shape(model, &v->view[1]);
        *step -= 0.0035f;
        if (*step > 0.004f) {
            pos->x += *step * 0.0f;
            pos->y += *step * 0.0f;
            pos->z += -(*step * 0.6122222f);
            ang->x += -(*step * 6.66666747e-05f);
            ang->y += *step * 0.0f;
            ang->z += *step * 0.0f;
        }
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    p->pz = 0.0f;
    if (0) debug_print_stub(0, model); /* SHC regalloc barrier */
    p->py = 0.0f;
    p->px = 0.0f;
    p->rz = 0.0f;
    p->ry = 0.0f;
    p->rx = 0.0f;
    if (frame > 0) {
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
        p->active = 1;
    } else {
        p->active = 0;
    }
    t->frames++;
    s->slot[sel].frame++;
    if (frame == 350)
        fade_start(6, 5);
}
