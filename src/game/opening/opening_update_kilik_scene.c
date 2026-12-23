/* @unit 8c0ce760-8c0ce9c0 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_update_kilik_camera_task();
extern void opening_draw_kilik_background_task();
extern void opening_update_mirror_task();
extern char g_opening_kilik_camera_task_name[];
extern char g_opening_kilik_background_task_name[];
extern char g_opening_mirror_task_name[];

void opening_update_kilik_scene(void)
{
    register SceneState *s = &g_opening_state;
    register Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    register int frame = s->slot[w->sel].frame;
    register Fighter *p = &g_fighters[w->fighter];
    Task *n;
    SceneWork *nw;
    SceneCam *cam;
    char *q;
    CameraState *c;

    if (frame == 0) {
        n = task_create(0, 1, opening_update_kilik_camera_task, g_opening_kilik_camera_task_name);
        n->param = s->cur;
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 256, 0x18000);
        n = task_create(0, 1, opening_draw_kilik_background_task, g_opening_kilik_background_task_name);
        n->param = s->cur;
        n->frames = 0;
        model_set_weapon_flex_enabled(p->side, 0);
    }
    if (frame == 0) {
        c = &g_camera_state;
        c->mode = 16;
        c->distance = 2.0f;
        c->target_y = 1.5f;
        c->target_x = 1.5f;
        c->target_z = 0.0f;
        c->pitch = 0.0f;
        c->roll = 0.0f;
        c->yaw = 0.0f;
    }
    if (frame == 1) {
        n = task_create(0, 1, opening_update_mirror_task, g_opening_mirror_task_name);
        nw = (SceneWork *)(n + 1);
        n->param = s->cur;
        n->frames = 0;
        nw->unk_20 = 1.5f;
        nw->unk_24 = 1.1f;
        nw->unk_28 = 0.0f;
        nw->unk_10 = 0.08f;
        nw->unk_14 = -0.037f;
        nw->unk_18 = -0.005f;
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    if (frame > 3) {
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 1);
        else
            opening_pose_fighter_2p(sel, frame, 1);
        p->active = 1;
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
    if (frame == 340)
        fade_start(6, 15);
}
