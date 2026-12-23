/* @unit 8c0d5b40-8c0d5cc0 -round=zero -speed */
#include "game/opening_scene.h"

extern int g_system_face_detail;
extern char g_opening_lizardman_background_task_name[];
extern void opening_spawn_lizardman_background_task();

void opening_update_lizardman_scene(void)
{
    register SceneState *s = &g_opening_state;
    register Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    register Task *n;
    int frame = s->slot[w->sel].frame;
    int mode = w->mode;
    register Fighter *p = &g_fighters[w->fighter];
    int sel = w->sel;

    if (frame == 0) {
        n = task_create(0, 1, opening_spawn_lizardman_background_task, g_opening_lizardman_background_task_name);
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    g_system_face_detail = 1;
    camera_play_track(p, frame + 1);
    t->frames++;
    if (frame > 1) {
        p->active = 1;
        opening_pose_fighter(p, 29, 14, frame + 1, 1);
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
    if (frame == 350)
        fade_start(6, 5);
}
