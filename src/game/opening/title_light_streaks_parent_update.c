/* @unit 8c094140-8c094200 -round=zero -speed */
#include "game/stage_task.h"

extern Task *g_task_current;
extern char g_view_matrix[];
extern void task_destroy(Task *task, int arg);
extern void math_mtx_rot_zyx(float *m, float x, float y, float z);
extern void math_mtx_mul(float *a, void *b, float *dst);

void title_light_streaks_parent_update(void)
{
    Mtx m;
    Task *task = g_task_current;

    if (!task->children)
        task_destroy(task, 0);
    task->param += 0x16c;
    math_mtx_rot_zyx((float *)&m, 0.0f, 0.0f, (float)task->param * (1.0f / 65536.0f));
    m.f[12] = task->pos.x;
    m.f[13] = task->pos.y;
    m.f[14] = task->pos.z;
    math_mtx_mul((float *)&m, g_view_matrix, (float *)&m);
    ld_ext((float *)&m);
}
