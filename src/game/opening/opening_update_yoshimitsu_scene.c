/* @unit 8c0d5de0-8c0d5f80 @fill NOP:00 -round=zero -speed */
/* Opening: runs Yoshimitsu's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_draw_yoshimitsu_background(SceneState *s, Fighter *p);

void opening_update_yoshimitsu_scene(void)
{
    register SceneState *scene = &g_opening_state;
    CameraState *camera;
    register Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    register int sel = w->sel;
    register int frame = scene->slot[w->sel].frame;
    Fighter *fighter = &g_fighters[w->fighter];

    if (frame == 0) {
        camera = &g_camera_state;
        camera->target_x = 0.0f;
        camera->target_y = 1.07f;
        camera->target_z = 0.0f;
        camera->distance = 4.4f;
        camera->pitch = 0.006f;
        camera->roll = 0.0f;
        camera->yaw = 0.0f;
    }
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    opening_draw_yoshimitsu_background(scene, fighter);
    task->frames = task->frames + 1;
    if (frame > 0) {
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 0);
        else
            opening_pose_fighter_2p(sel, frame, 0);
        fighter->active = 1;
    } else {
        fighter->active = 0;
    }
    scene->slot[sel].frame++;
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
}
