/* @unit 8c0ce540-8c0ce660 -round=zero -speed */
#include "game/opening_scene.h"

void opening_update_second_mirror_task(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    SceneCamera *v = &g_render_state;
    SceneModel *o = s->model[1];
    Mtx *m = o->mtx;
    unsigned int i;

    for (i = 0; i < s->nmtx[1]; i++, m++) {
        math_mtx_rot_zyx(m, w->unk_10, w->unk_14, w->unk_18);
        m->m30 = w->unk_20;
        m->m31 = w->unk_24;
        m->m32 = w->unk_28;
        m->m23 = 1.0f;
        m->m13 = 1.0f;
        m->m03 = 1.0f;
        m->m33 = 1.0f;
    }
    w->unk_20 += 0.008f;
    w->unk_10 += 0.004f;
    model_draw_shape(o, &v->view[1]);
    t->frames++;
}
