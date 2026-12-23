/* @unit 8c0d3c60-8c0d3de0 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_draw_voldo_background_task();
extern char g_opening_voldo_background_task_name[];

void opening_update_voldo_scene(void)
{
    register SceneState *s = &g_opening_state;
    register Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[w->fighter];
    register Task *n;
    SceneCam *cam;
    char *q;

    if (frame == 0) {
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 256, 0x18000);
        n = task_create(0, 1, opening_draw_voldo_background_task, g_opening_voldo_background_task_name);
        n->param = s->cur;
        n->frames = 0;
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    if (frame <= 335)
        camera_play_track(p, frame);
    t->frames++;
    if ((unsigned int)t->frames > 1) {
        p->active = 1;
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 0);
        else
            opening_pose_fighter_2p(sel, frame, 0);
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
}
