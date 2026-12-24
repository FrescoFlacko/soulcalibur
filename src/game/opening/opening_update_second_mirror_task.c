/* @unit 8c0ce540-8c0ce660 -round=zero -speed */
/* Opening: turns and moves the second mirror. */
#include "game/opening_scene.h"

void opening_update_second_mirror_task(void)
{
    SceneState *scene = &g_opening_state;
    Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    SceneCamera *v = &g_render_state;
    SceneModel *model = scene->model[1];
    Mtx *matrix = model->mtx;
    unsigned int i;

    for (i = 0; i < scene->nmtx[1]; i++, matrix++) {
        math_mtx_rot_zyx(matrix, w->unk_10, w->unk_14, w->unk_18);
        matrix->m30 = w->unk_20;
        matrix->m31 = w->unk_24;
        matrix->m32 = w->unk_28;
        matrix->m23 = 1.0f;
        matrix->m13 = 1.0f;
        matrix->m03 = 1.0f;
        matrix->m33 = 1.0f;
    }
    w->unk_20 += 0.008f;
    w->unk_10 += 0.004f;
    model_draw_shape(model, &v->view[1]);
    task->frames++;
}
