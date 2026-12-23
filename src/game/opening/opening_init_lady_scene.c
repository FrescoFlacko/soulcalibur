/* @unit 8c0ce9c0-8c0ceac0 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_lady_scene();
extern char g_opening_lady_scene_task_name[];
extern int opening_lady_camera_init(void);

void opening_init_lady_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    opening_lady_camera_init();
    p = &g_fighters[SEL.fighter];
    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_lady_scene, g_opening_lady_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 576;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
}
