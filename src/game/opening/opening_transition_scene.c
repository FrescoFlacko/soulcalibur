/* @unit 8c0cce00-8c0ccf20 -round=zero -speed */
#include "game/opening_scene.h"

extern char g_opening_transition_camera_task_name[], g_opening_default_scene_task_name[], g_opening_transition_sort_on_task_name[];
extern void opening_transition_camera_init(void);
extern void opening_update_transition_camera_task();
extern void opening_start_sort_on_task();
void opening_update_transition_scene(void);

void opening_init_transition_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t;
    Fighter *p;

    opening_transition_camera_init();
    t = task_create(0, 1, opening_update_transition_camera_task, g_opening_transition_camera_task_name);
    t->wait = 354;
    t->state = 2;
    t->param = s->cur;
    t = task_create(0, 1, opening_update_transition_scene, g_opening_default_scene_task_name);
    t->param = s->cur;
    t->frames = 0;
    p = &g_fighters[S32(s, 0x494)];
    p->px = 0.0f;
    p->py = 0.0f;
    p->pz = 0.0f;
    fade_start(0, 0);
    wind_clear();
}

void opening_update_transition_scene(void)
{
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;

    if (0)                          /* compiled out, but it still reserves FR15 */
        model_set_weapon_color(0, 0.0f, 0.0f, 0.0f);
    if (t->frames == 0)
        task_create(0, 1, opening_start_sort_on_task, g_opening_transition_sort_on_task_name);
    if (t->param != s->cur)
        task_destroy(t, 0);
    t->frames++;
}
