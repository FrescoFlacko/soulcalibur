/* @unit 8c0cdfc0-8c0ce140 -round=zero -speed */
#include "game/opening_scene.h"

extern int g_system_face_detail;
extern char g_opening_xianghua_scene_cut_msg[];
extern void opening_update_flip_tiles(SceneState *s);

void opening_update_xianghua_scene(void)
{
    register SceneState *s = &g_opening_state;
    register Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int time = t->frames;
    int frame = s->slot[w->sel].frame;
    int sel = w->sel;
    register Fighter *p = &g_fighters[w->fighter];

    if (frame == 0)
        g_system_face_detail = 1;
    opening_update_flip_tiles(s);
    if (t->param != s->cur) {
        debug_print_stub(g_opening_xianghua_scene_cut_msg);
        task_destroy(t, 1);
    }
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    camera_play_track(p, frame);
    t->frames++;
    if ((unsigned int)t->frames > 1) {
        p->active = 1;
        opening_pose_fighter(p, 13, 6, frame + 1, 1);
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
    if (frame == 350)
        fade_start(6, 5);
}
