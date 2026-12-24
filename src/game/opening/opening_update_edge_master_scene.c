/* @unit 8c0ce240-8c0ce400 -round=zero -speed */
/* Opening: runs Edge Master's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_edge_master_camera_task();
extern void opening_draw_edge_master_background_task();
extern char g_opening_edge_master_camera_task_name[];
extern char g_opening_edge_master_background_task_name[];
extern void palette_load(char *p, int a, int b, int c);

void opening_update_edge_master_scene(void)
{
    SceneState *scene = &g_opening_state;
    Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = scene->slot[w->sel].frame;
    Fighter *fighter = &g_fighters[w->fighter];
    Task *new_task;
    SceneCam *cam;
    char *image;

    if (frame == 0) {
        new_task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_edge_master_camera_task,
                               g_opening_edge_master_camera_task_name);
        new_task->param = scene->cur;
        cam = &scene->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 16, SC_PALETTE_OPAQUE);
        new_task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_edge_master_background_task,
                               g_opening_edge_master_background_task_name);
        new_task->param = scene->cur;
        new_task->frames = 0;
    }
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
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
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
}
