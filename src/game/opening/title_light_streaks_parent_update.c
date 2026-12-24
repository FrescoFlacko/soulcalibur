/* @unit 8c094140-8c094200 -round=zero -speed */
/* Title: turns the streaks of light around the logo; ends when the last one is gone. */
#include "game/stage_task.h"
#include "game/sc_ui_defs.h"

extern Task *g_task_current;
extern char g_view_matrix[];
extern void task_destroy(Task *task, int arg);
extern void math_mtx_rot_zyx(float *m, float x, float y, float z);
extern void math_mtx_mul(float *a, void *b, float *dst);

void title_light_streaks_parent_update(void)
{
    Mtx matrix;
    Task *task = g_task_current;

    if (!task->children)
        task_destroy(task, SC_TASK_END);
    task->param += 0x16c;
    math_mtx_rot_zyx((float *)&matrix, 0.0f, 0.0f, (float)task->param * (1.0f / SC_ANGLE_UNITS));
    matrix.f[12] = task->pos.x;
    matrix.f[13] = task->pos.y;
    matrix.f[14] = task->pos.z;
    math_mtx_mul((float *)&matrix, g_view_matrix, (float *)&matrix);
    ld_ext((float *)&matrix);
}
