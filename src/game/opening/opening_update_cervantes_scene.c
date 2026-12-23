/* @unit 8c0d5880-8c0d5a40 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_draw_cervantes_background_task();
extern void wind_init_rotating_strongest(void);
extern void wind_update_turning(void);
extern Vec4 g_wind_vector;
extern char g_opening_cervantes_background_task_name[];

void opening_update_cervantes_scene(void)
{
    register SceneState *s = &g_opening_state;
    register Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    register int sel = w->sel;
    register int frame = s->slot[w->sel].frame;
    register Fighter *p = &g_fighters[w->fighter];
    register Task *n;
    register SceneCam *cam;
    char *q;

    if (frame == 0) {
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 256, 0x18000);
        n = task_create(0, 1, opening_draw_cervantes_background_task, g_opening_cervantes_background_task_name);
        n->param = s->cur;
        n->frames = 0;
        wind_init_rotating_strongest();
    }
    wind_update_turning();
    p->wind = g_wind_vector;
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    camera_play_track(p, frame);
    t->frames++;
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
