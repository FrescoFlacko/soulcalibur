/* @unit 8c0ce240-8c0ce400 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_edge_master_camera_task();
extern void opening_draw_edge_master_background_task();
extern char g_opening_edge_master_camera_task_name[];
extern char g_opening_edge_master_background_task_name[];
extern void palette_load(char *p, int a, int b, int c);

void opening_update_edge_master_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[w->fighter];
    Task *n;
    SceneCam *cam;
    char *q;

    if (frame == 0) {
        n = task_create(0, 1, opening_update_edge_master_camera_task, g_opening_edge_master_camera_task_name);
        n->param = s->cur;
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 16, 0x18000);
        n = task_create(0, 1, opening_draw_edge_master_background_task, g_opening_edge_master_background_task_name);
        n->param = s->cur;
        n->frames = 0;
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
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
    if (frame == 350)
        fade_start(6, 5);
}
