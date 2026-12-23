/* @unit 8c0d0fe0-8c0d1320 -round=zero -speed */
#include "game/opening_scene.h"

extern Vec4 g_wind_vector;
extern char g_opening_ivy_camera_task_name[], g_opening_ivy_background_task_name[];
extern void opening_update_ivy_camera_task();
extern void opening_draw_ivy_background_task();
extern void wind_init_diagonal(void);
extern void wind_update_steady(void);
extern int opening_setup_human_step(int fighter);

void opening_update_ivy_scene(void)
{
    SceneCam *cam;
    Task *n;
    char *q;
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    int time = t->frames;
    SceneWork *w = g_task_current_work;
    int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[w->fighter];
    int sel = w->sel;
    Fighter *o = p->opponent;

    if (!frame) {
        cam = &s->cam[1];
        q = cam->image_data;
        palette_load(q + 20, 256, 256, 0x18000);
        n = task_create(0, 1, opening_update_ivy_camera_task, g_opening_ivy_camera_task_name);
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        n = task_create(0, 1, opening_draw_ivy_background_task, g_opening_ivy_background_task_name);
        n->wait = 353;
        n->state = 2;
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        wind_init_diagonal();
    }
    wind_update_steady();
    p->wind = g_wind_vector;
    if (frame >= 4 && !w->step) {
        s->setup_current_slot = 1;
        if (opening_setup_human_step(o->side) == 0) {
            s->setup_current_slot = 0;
            w->step = 1;
            o->px = -0.62f;
            o->py = 0.35f;
            o->pz = 3.5f;
            o->rx = 0.0f;
            o->ry = 0.0f;
            o->rz = 0.0f;
        }
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        /* debug print, compiled out */
        if (0) debug_print_stub(0, t);
        if (0) debug_print_stub(0, q, t); /* SHC regalloc barrier */
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    if (frame < 345 && frame > 0) {
        p->active = 1;
        opening_pose_fighter(p, 15, 54, frame, 0);
    } else {
        p->active = 0;
        s->side_in_use[p->side].in_use = 0;
        s->weapon_in_use[p->side].in_use = 0;
    }
    if (frame == 345) {
        s->side_in_use[p->side].in_use = 0;
        s->weapon_in_use[p->side].in_use = 0;
        p->active = 0;
    }
    s->motion_1p_stopped = 0;
    if (frame > 10) {
        o->active = 1;
        opening_pose_fighter(o, 16, 6, frame, 0);
        s->motion_2p_stopped = 0;
        o->px += 0.0017647056f;
        o->py += -0.0021470586f;
        o->pz += 0.0f;
        s->side_in_use[o->side].in_use = 1;
        s->weapon_in_use[o->side].in_use = 1;
    } else {
        o->active = 0;
    }
    s->slot[sel].frame++;
    if (frame == 345)
        fade_start(6, 10);
}
