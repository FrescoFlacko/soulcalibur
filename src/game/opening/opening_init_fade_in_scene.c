/* @unit 8c0cd100-8c0cd1e0 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_fade_in_scene();
extern void wind_init_from_vector(Vec4 *v);
extern char g_opening_fade_in_scene_task_name[];
extern Vec4 g_opening_fade_in_wind;

void opening_init_fade_in_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t;
    SceneWork *w;
    Vec4 v;

    t = task_create(0, 1, opening_update_fade_in_scene, g_opening_fade_in_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 185;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    s->ground_scroll_speed = 4.0f;
    SEL.frame = 0;
    fade_start(0, 0);
    wind_clear();
    v = g_opening_fade_in_wind;
    wind_init_from_vector(&v);
}
