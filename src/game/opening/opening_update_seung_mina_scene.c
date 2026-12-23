/* @unit 8c0d55e0-8c0d5780 -round=zero -speed */
#include "game/opening_scene.h"

extern void wind_init_diagonal_reverse(void);
extern void wind_update_steady(void);
extern void opening_update_light_beams(SceneState *s, Fighter *p);
extern Vec4 g_wind_vector;

void opening_update_seung_mina_scene(void)
{
    register SceneState *s = &g_opening_state;
    register Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    register int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[g_task_current_work->fighter];

    if (frame == 0)
        wind_init_diagonal_reverse();
    wind_update_steady();
    p->wind = g_wind_vector;
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    camera_play_track(p, frame);
    opening_update_light_beams(s, p);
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
