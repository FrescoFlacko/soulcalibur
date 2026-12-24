/* @unit 8c0df6e0-8c0df780 -round=zero -speed */
/* Opening: runs the camera of the name logo until the scene changes. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern int opening_name_logo_camera_step(Fighter *p, float x);

void opening_update_name_logo_camera_task(void)
{
    Task *task = g_task_current;
    SceneState *s = &g_opening_state;
    Fighter *fighter;

    fighter = &g_fighters[SEL.fighter];
    if (opening_name_logo_camera_step(fighter, s->camera_frame))
        task_destroy(task, SC_TASK_END);
    if (task->param != s->cur)
        task_destroy(task, SC_TASK_END);
}
