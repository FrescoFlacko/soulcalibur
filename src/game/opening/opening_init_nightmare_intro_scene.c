/* @unit 8c0d1e60-8c0d1f80 -round=zero -speed */
#include "game/opening_scene.h"

extern void demo_night_scene_update();
extern char g_opening_nightmare_intro_task_name[];
extern int opening_nightmare_camera_init(void);

void opening_init_nightmare_intro_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    opening_nightmare_camera_init();
    p = &g_fighters[SEL.fighter];
    p->px = 0.0f;
    p->py = -100.0f;
    p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, demo_night_scene_update, g_opening_nightmare_intro_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 433;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    w->rot_x = 0.0f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    fade_start(0, 0);
    wind_clear();
    camera_reset();
}
