/* @unit 8c0d1440-8c0d1560 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_kilik_intro_scene();
extern char g_opening_kilik_intro_scene_task_name[];

void opening_init_kilik_intro_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    p = &g_fighters[SEL.fighter];
    p->px = 0.0f;
    p->py = 10.0f;
    p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_kilik_intro_scene, g_opening_kilik_intro_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 207;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    w->pos_x = 0.0f;
    w->pos_y = 0.0f;
    w->pos_z = 0.0f;
    w->rot_x = 0.0f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    wind_clear();
}
