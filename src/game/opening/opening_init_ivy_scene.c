/* @unit 8c0d0ee0-8c0d0fe0 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_ivy_scene();
extern char g_opening_ivy_scene_task_name[];
extern int opening_ivy_camera_init(void);

void opening_init_ivy_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    opening_ivy_camera_init();
    p = &g_fighters[SEL.fighter];
    p->px = 0.5f;
    p->py = 0.0f;
    p->pz = 2.2f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_ivy_scene, g_opening_ivy_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 355;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    w->step = 0;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    wind_clear();
}
