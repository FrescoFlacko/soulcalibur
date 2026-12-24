/* @unit 8c0ce760-8c0ce9c0 -round=zero -speed */
/* Opening: runs Kilik's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_kilik_camera_task();
extern void opening_draw_kilik_background_task();
extern void opening_update_mirror_task();
extern char g_opening_kilik_camera_task_name[];
extern char g_opening_kilik_background_task_name[];
extern char g_opening_mirror_task_name[];

/* Runs Kilik's scene, in which he stands before a mirror; the camera, the background and the mirror are tasks of
 * their own. */
void opening_update_kilik_scene(void)
{
    register SceneState *state = &g_opening_state;
    register Task *task = g_task_current;
    SceneWork *work = g_task_current_work;
    int sel = work->sel;
    register int frame = state->slot[work->sel].frame;
    register Fighter *fighter = &g_fighters[work->fighter];
    Task *child;
    SceneWork *child_work;
    SceneCam *cam;
    char *image;
    CameraState *camera;

    if (frame == 0) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_kilik_camera_task,
                            g_opening_kilik_camera_task_name);
        child->param = state->cur;
        cam = &state->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_kilik_background_task,
                            g_opening_kilik_background_task_name);
        child->param = state->cur;
        child->frames = 0;
        model_set_weapon_flex_enabled(fighter->side, 0);
    }
    if (frame == 0) {
        camera = &g_camera_state;
        camera->mode = 16;
        camera->distance = 2.0f;
        camera->target_y = 1.5f;
        camera->target_x = 1.5f;
        camera->target_z = 0.0f;
        camera->pitch = 0.0f;
        camera->roll = 0.0f;
        camera->yaw = 0.0f;
    }
    if (frame == 1) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_mirror_task,
                            g_opening_mirror_task_name);
        child_work = (SceneWork *)(child + 1);
        child->param = state->cur;
        child->frames = 0;
        child_work->unk_20 = 1.5f;
        child_work->unk_24 = 1.1f;
        child_work->unk_28 = 0.0f;
        child_work->unk_10 = 0.08f;
        child_work->unk_14 = -0.037f;
        child_work->unk_18 = -0.005f;
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    if (frame > 3) {
        if (work->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 1);
        else
            opening_pose_fighter_2p(sel, frame, 1);
        fighter->active = 1;
    } else {
        fighter->active = 0;
    }
    state->slot[sel].frame++;
    if (frame == 340)
        fade_start(SC_FADE_TO_BLACK, 15);
}
