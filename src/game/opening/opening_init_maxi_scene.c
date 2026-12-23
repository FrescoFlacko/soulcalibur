/* @unit 8c0d4540-8c0d4660 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_maxi_scene();
extern char g_opening_maxi_scene_task_name[];

void opening_init_maxi_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    p = &g_fighters[SEL.fighter];
    p->px = 0.0f;
    p->py = -0.2f;
    p->pz = -1.0f;
    p->rx = 0.25f;
    p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_maxi_scene, g_opening_maxi_scene_task_name);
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
    w->rot_x = 0.0f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    w->pos_x = 1.0f;
    w->pos_y = 0.0f;
    w->pos_z = 0.0f;
    wind_clear();
}
