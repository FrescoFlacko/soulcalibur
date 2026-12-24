/* @unit 8c0d5b40-8c0d5cc0 -round=zero -speed */
/* Opening: runs Lizardman's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern int g_system_face_detail;
extern char g_opening_lizardman_background_task_name[];
extern void opening_spawn_lizardman_background_task();

void opening_update_lizardman_scene(void)
{
    register SceneState *scene = &g_opening_state;
    register Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    register Task *new_task;
    int frame = scene->slot[w->sel].frame;
    int mode = w->mode;
    register Fighter *fighter = &g_fighters[w->fighter];
    int sel = w->sel;

    if (frame == 0) {
        new_task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_spawn_lizardman_background_task,
                               g_opening_lizardman_background_task_name);
        new_task->param = scene->cur;
        TASK_FRAMES(new_task) = 0;
    }
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    g_system_face_detail = 1;
    camera_play_track(fighter, frame + 1);
    task->frames++;
    if (frame > 1) {
        fighter->active = 1;
        opening_pose_fighter(fighter, 29, 14, frame + 1, 1);
    } else {
        fighter->active = 0;
    }
    scene->slot[sel].frame++;
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
}
