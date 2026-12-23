/* @unit 8c0ce660-8c0ce760 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_kilik_scene();
extern char g_opening_kilik_scene_task_name[];

void opening_init_kilik_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    camera_start_track(3);
    p = &g_fighters[SEL.fighter];
    p->pz = p->py = p->px = 0.0f;
    p->rz = p->ry = p->rx = 0.0f;
    t = task_create(0, 1, opening_update_kilik_scene, g_opening_kilik_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 355;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    w->pos_x = w->pos_y = w->pos_z = 0.0f;
    w->rot_x = w->rot_y = w->rot_z = 0.0f;
    wind_clear();
}
