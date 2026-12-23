/* @unit 8c0d5de0-8c0d5f80 @fill NOP:00 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_draw_yoshimitsu_background(SceneState *s, Fighter *p);

void opening_update_yoshimitsu_scene(void)
{
    register SceneState *s = &g_opening_state;
    CameraState *c;
    register Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    register int sel = w->sel;
    register int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[w->fighter];

    if (frame == 0) {
        c = &g_camera_state;
        c->target_x = 0.0f;
        c->target_y = 1.07f;
        c->target_z = 0.0f;
        c->distance = 4.4f;
        c->pitch = 0.006f;
        c->roll = 0.0f;
        c->yaw = 0.0f;
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    opening_draw_yoshimitsu_background(s, p);
    t->frames = t->frames + 1;
    if (frame > 0) {
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 0);
        else
            opening_pose_fighter_2p(sel, frame, 0);
        p->active = 1;
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
    if (frame == 350)
        fade_start(6, 5);
}
