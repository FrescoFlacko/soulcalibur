/* @unit 8c0df6e0-8c0df780 -round=zero -speed */
#include "game/opening_scene.h"

extern int opening_name_logo_camera_step(Fighter *p, float x);

void opening_update_name_logo_camera_task(void)
{
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    Fighter *p;

    p = &g_fighters[SEL.fighter];
    if (opening_name_logo_camera_step(p, s->camera_frame))
        task_destroy(t, 0);
    if (t->param != s->cur)
        task_destroy(t, 0);
}
