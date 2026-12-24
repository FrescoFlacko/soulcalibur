/* @unit 8c0d3ee0-8c0d40a0 -round=zero -speed */
/* Opening: runs Rock's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_draw_rock_background_task();
extern void opening_start_vibration(int a, int b, int c);
extern char g_opening_rock_background_task_name[];

void opening_update_rock_scene(void)
{
    SceneState *scene = &g_opening_state;
    Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = scene->slot[w->sel].frame;
    Fighter *fighter = &g_fighters[g_task_current_work->fighter];
    Task *new_task;
    SceneCam *cam;
    char *image;

    if (frame == 0) {
        cam = &scene->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
        new_task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_rock_background_task,
                               g_opening_rock_background_task_name);
        new_task->param = scene->cur;
        new_task->frames = 0;
        new_task->wait = 6;
        new_task->state = SC_TASK_WAITS;
    }
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    if (frame == 20)
        opening_start_vibration(12, 6, 12);
    if (frame <= 335)
        camera_play_track(fighter, frame);
    task->frames++;
    if (frame > 5) {
        fighter->active = 1;
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame - 6, 0);
        else
            opening_pose_fighter_2p(sel, frame - 6, 0);
    } else {
        fighter->active = 0;
    }
    scene->slot[sel].frame++;
}
