/* @unit 8c0d5880-8c0d5a40 -round=zero -speed */
/* Opening: runs Cervantes' scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_draw_cervantes_background_task();
extern void wind_init_rotating_strongest(void);
extern void wind_update_turning(void);
extern Vec4 g_wind_vector;
extern char g_opening_cervantes_background_task_name[];

void opening_update_cervantes_scene(void)
{
    register SceneState *scene = &g_opening_state;
    register Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    register int sel = w->sel;
    register int frame = scene->slot[w->sel].frame;
    register Fighter *fighter = &g_fighters[w->fighter];
    register Task *new_task;
    register SceneCam *cam;
    char *image;

    if (frame == 0) {
        cam = &scene->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
        new_task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_cervantes_background_task,
                               g_opening_cervantes_background_task_name);
        new_task->param = scene->cur;
        new_task->frames = 0;
        wind_init_rotating_strongest();
    }
    wind_update_turning();
    fighter->wind = g_wind_vector;
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    camera_play_track(fighter, frame);
    task->frames++;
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
