/* @unit 8c0d0fe0-8c0d1320 -round=zero -speed */
/* Opening: runs Ivy's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern Vec4 g_wind_vector;
extern char g_opening_ivy_camera_task_name[], g_opening_ivy_background_task_name[];
extern void opening_update_ivy_camera_task();
extern void opening_draw_ivy_background_task();
extern void wind_init_diagonal(void);
extern void wind_update_steady(void);
extern int opening_setup_human_step(int fighter);

/* Runs Ivy's scene. A second fighter, which is loaded while the scene is already running, drifts past from frame
 * 10. */
void opening_update_ivy_scene(void)
{
    SceneCam *cam;
    Task *child;
    char *image;
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    int time = task->frames;
    SceneWork *work = g_task_current_work;
    int frame = state->slot[work->sel].frame;
    Fighter *fighter = &g_fighters[work->fighter];
    int sel = work->sel;
    Fighter *other = fighter->opponent;

    if (!frame) {
        cam = &state->cam[1];
        image = cam->image_data;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_ivy_camera_task,
                            g_opening_ivy_camera_task_name);
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_ivy_background_task,
                            g_opening_ivy_background_task_name);
        child->wait = 353;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        wind_init_diagonal();
    }
    wind_update_steady();
    fighter->wind = g_wind_vector;
    /* Load the second fighter, one step per frame. */
    if (frame >= 4 && !work->step) {
        state->setup_current_slot = 1;
        if (opening_setup_human_step(other->side) == 0) {
            state->setup_current_slot = 0;
            work->step = 1;
            other->px = -0.62f;
            other->py = 0.35f;
            other->pz = 3.5f;
            other->rx = 0.0f;
            other->ry = 0.0f;
            other->rz = 0.0f;
        }
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        /* debug print, compiled out */
        if (0)
            debug_print_stub(0, task); /* SHC regalloc barrier */
        if (0)
            debug_print_stub(0, image, task); /* SHC regalloc barrier */
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    /* The two poses. */
    if (frame < 345 && frame > 0) {
        fighter->active = 1;
        opening_pose_fighter(fighter, 15, 54, frame, 0);
    } else {
        fighter->active = 0;
        state->side_in_use[fighter->side].in_use = 0;
        state->weapon_in_use[fighter->side].in_use = 0;
    }
    if (frame == 345) {
        state->side_in_use[fighter->side].in_use = 0;
        state->weapon_in_use[fighter->side].in_use = 0;
        fighter->active = 0;
    }
    state->motion_1p_stopped = 0;
    if (frame > 10) {
        other->active = 1;
        opening_pose_fighter(other, 16, 6, frame, 0);
        state->motion_2p_stopped = 0;
        other->px += 0.0017647056f;
        other->py += -0.0021470586f;
        other->pz += 0.0f;
        state->side_in_use[other->side].in_use = 1;
        state->weapon_in_use[other->side].in_use = 1;
    } else {
        other->active = 0;
    }
    state->slot[sel].frame++;
    if (frame == 345)
        fade_start(SC_FADE_TO_BLACK, 10);
}
