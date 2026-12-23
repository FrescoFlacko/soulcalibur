/* @unit 8c0cdaa0-8c0cdd20 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_nightmare_camera_task();
extern void opening_update_astaroth_scene();
extern char g_opening_nightmare_camera_task_name[];
extern char g_opening_scene_change_end_msg[];
extern char g_opening_astaroth_scene_task_name[];
extern void opening_create_nightmare_glow(void);

void opening_update_nightmare_scene(void)
{
    SceneState *s = &g_opening_state;
    register Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[w->fighter];
    Task *n;

    if (frame == 0) {
        n = task_create(0, 1, opening_update_nightmare_camera_task, g_opening_nightmare_camera_task_name);
        n->param = s->cur;
        opening_create_nightmare_glow();
    }
    model_set_weapon_color(p->side, 0.0f, 0.0f, 0.0f);
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
        debug_print_stub(g_opening_scene_change_end_msg);
    }
    t->frames++;
    if ((unsigned int)t->frames > 1) {
        p->active = 1;
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
    } else {
        p->active = 0;
    }
    if (frame == 350)
        fade_start(6, 5);
    s->slot[sel].frame++;
}

void opening_init_astaroth_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    camera_start_track(11);
    p = &g_fighters[SEL.fighter];
    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_astaroth_scene, g_opening_astaroth_scene_task_name);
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
