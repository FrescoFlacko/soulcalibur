/* @unit 8c0d49c0-8c0d4ce0 -round=zero -speed */
#include "game/opening_scene.h"

extern Vec4 g_wind_vector;
extern char g_opening_siegfried_background_task_name[];
extern void opening_draw_siegfried_background_task();
extern void opening_start_vibration(int a, int b, int c);
extern int opening_setup_human_step(int fighter);
extern void wind_init_rotating_strongest(void);
extern void wind_update_turning(void);

void opening_update_siegfried_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int time = t->frames;
    float *v = &w->pos_x;
    CameraState *c;
    int frame = s->slot[w->sel].frame;
    register int mode = w->mode;
    Fighter *p = &g_fighters[w->fighter];
    int sel = w->sel;
    Fighter *o = p->opponent;
    Task *n;

    if (frame == 0)
        wind_init_rotating_strongest();
    wind_update_turning();
    p->wind = g_wind_vector;
    if (frame >= 4 && w->step == 0) {
        s->setup_current_slot = 1;
        if (opening_setup_human_step(o->side) == 0) {
            s->setup_current_slot = 0;
            w->step = 1;
            o->px = -0.88f;
            o->py = 0.54f;
            o->pz = -0.85f;
            o->rx = 0.0f;
            o->ry = 0.0f;
            o->rz = 0.0f;
        }
    }
    if (frame == 4) {
        n = task_create(0, 1, opening_draw_siegfried_background_task, g_opening_siegfried_background_task_name);
        TASK_FRAMES(n) = 0;
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    if (frame < 349) {
        if (frame > 4) {
            if (frame < 240)
                p->py += -0.0081702117f;
            p->active = 1;
            opening_pose_fighter(p, 26, 10, frame, 0);
        }
        if (frame == 235)
            opening_start_vibration(12, -6, 20);
    } else {
        p->active = 0;
    }
    if (frame == 349) {
        s->side_in_use[o->side].in_use = 0;
        s->weapon_in_use[o->side].in_use = 0;
        o->active = 0;
    }
    s->motion_1p_stopped = 0;
    if (frame > 10 && frame < 348) {
        o->active = 1;
        opening_pose_fighter(o, 25, 14, frame, 0);
        s->side_in_use[p->side].in_use = 1;
        s->weapon_in_use[p->side].in_use = 1;
    } else {
        o->active = 0;
        s->side_in_use[o->side].in_use = 0;
        s->weapon_in_use[o->side].in_use = 0;
    }
    if (frame == 343)
        fade_start(6, 12);
    c = &g_camera_state;
    c->distance = 2.0f;
    c->target_x = 0.0f;
    c->target_y = 1.5f;
    c->target_z = 0.0f;
    c->roll = 0.0f;
    c->yaw = 0.0f;
    c->pitch = 0.0f;
    s->slot[sel].frame++;
}
