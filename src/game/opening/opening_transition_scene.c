/* @unit 8c0cce00-8c0ccf20 -round=zero -speed */
/* Opening: the short scene between two others. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern char g_opening_transition_camera_task_name[], g_opening_default_scene_task_name[],
    g_opening_transition_sort_on_task_name[];
extern void opening_transition_camera_init(void);
extern void opening_update_transition_camera_task();
extern void opening_start_sort_on_task();
void opening_update_transition_scene(void);

void opening_init_transition_scene(void)
{
    SceneState *scene = &g_opening_state;
    Task *task;
    Fighter *fighter;

    opening_transition_camera_init();
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_transition_camera_task,
                       g_opening_transition_camera_task_name);
    task->wait = 354;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = scene->cur;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_transition_scene,
                       g_opening_default_scene_task_name);
    task->param = scene->cur;
    task->frames = 0;
    fighter = &g_fighters[S32(scene, 0x494)];
    fighter->px = 0.0f;
    fighter->py = 0.0f;
    fighter->pz = 0.0f;
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}

void opening_update_transition_scene(void)
{
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;

    if (0) /* compiled out, but it still reserves FR15 */
        model_set_weapon_color(0, 0.0f, 0.0f, 0.0f);
    if (task->frames == 0)
        task_create(SC_TASK_KIND_NO_DRAW, 1, opening_start_sort_on_task,
                    g_opening_transition_sort_on_task_name);
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END);
    task->frames++;
}
