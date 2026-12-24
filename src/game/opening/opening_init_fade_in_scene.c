/* @unit 8c0cd100-8c0cd1e0 -round=zero -speed */
/* Opening: starts the scene that fades the fighter in, with wind and moving ground. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_fade_in_scene();
extern void wind_init_from_vector(Vec4 *v);
extern char g_opening_fade_in_scene_task_name[];
extern Vec4 g_opening_fade_in_wind;

void opening_init_fade_in_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *task;
    SceneWork *w;
    Vec4 v;

    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_fade_in_scene,
                       g_opening_fade_in_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = 185;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    s->ground_scroll_speed = 4.0f;
    SEL.frame = 0;
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
    v = g_opening_fade_in_wind;
    wind_init_from_vector(&v);
}
