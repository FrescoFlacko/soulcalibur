/* @unit 8c0ce140-8c0ce240 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_edge_master_scene();
extern char g_opening_edge_master_scene_task_name[];
extern int opening_edge_master_camera_init(void);

void opening_init_edge_master_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    opening_edge_master_camera_init();
    p = &g_fighters[SEL.fighter];
    p->pz = p->py = p->px = 0.0f;
    p->rz = p->ry = p->rx = 0.0f;
    t = task_create(0, 1, opening_update_edge_master_scene, g_opening_edge_master_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 355;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    wind_clear();
}
