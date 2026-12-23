/* @unit 8c0d54c0-8c0d55e0 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_seung_mina_scene();
extern char g_opening_sophitia_scene_task_name[];

void opening_init_seung_mina_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    camera_start_track(15);
    p = &g_fighters[SEL.fighter];
    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_seung_mina_scene, g_opening_sophitia_scene_task_name);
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
    s->next_work_top = opening_init_light_beams(s, p) + s->work_top;
    wind_clear();
}
