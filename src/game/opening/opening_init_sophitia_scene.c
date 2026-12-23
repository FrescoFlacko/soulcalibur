/* @unit 8c0d4ce0-8c0d4e20 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_sophitia_scene();
extern char g_opening_sophitia_scene_task_name[];

void opening_init_sophitia_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    p = &g_fighters[SEL.fighter];
    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_sophitia_scene, g_opening_sophitia_scene_task_name);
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
    w->rot_x = -0.046f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    w->pos_x = 0.0f;
    w->pos_y = 0.3f;
    w->pos_z = 60.0f;
    fade_start(7, 15);
    w->unk_14 = w->unk_18 = w->unk_1C = 1.0f;
    wind_clear();
}
