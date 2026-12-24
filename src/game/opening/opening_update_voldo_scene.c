/* @unit 8c0d3c60-8c0d3de0 -round=zero -speed */
/* Opening: runs Voldo's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_draw_voldo_background_task();
extern char g_opening_voldo_background_task_name[];

void opening_update_voldo_scene(void)
{
    register SceneState *scene = &g_opening_state;
    register Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = scene->slot[w->sel].frame;
    Fighter *fighter = &g_fighters[w->fighter];
    register Task *new_task;
    SceneCam *cam;
    char *image;

    if (frame == 0) {
        cam = &scene->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
        new_task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_voldo_background_task,
                               g_opening_voldo_background_task_name);
        new_task->param = scene->cur;
        new_task->frames = 0;
    }
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    if (frame <= 335)
        camera_play_track(fighter, frame);
    task->frames++;
    if ((unsigned int)task->frames > 1) {
        fighter->active = 1;
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 0);
        else
            opening_pose_fighter_2p(sel, frame, 0);
    } else {
        fighter->active = 0;
    }
    scene->slot[sel].frame++;
}
