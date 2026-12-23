/* @unit 8c0d3ee0-8c0d40a0 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_draw_rock_background_task();
extern void opening_start_vibration(int a, int b, int c);
extern char g_opening_rock_background_task_name[];

void opening_update_rock_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[g_task_current_work->fighter];
    Task *n;
    SceneCam *cam;
    char *q;

    if (frame == 0) {
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 256, 0x18000);
        n = task_create(0, 1, opening_draw_rock_background_task, g_opening_rock_background_task_name);
        n->param = s->cur;
        n->frames = 0;
        n->wait = 6;
        n->state = 1;
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    if (frame == 20)
        opening_start_vibration(12, 6, 12);
    if (frame <= 335)
        camera_play_track(p, frame);
    t->frames++;
    if (frame > 5) {
        p->active = 1;
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame - 6, 0);
        else
            opening_pose_fighter_2p(sel, frame - 6, 0);
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
}
