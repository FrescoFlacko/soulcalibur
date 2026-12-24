/* @unit 8c0d49c0-8c0d4ce0 -round=zero -speed */
/* Opening: runs Siegfried's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern Vec4 g_wind_vector;
extern char g_opening_siegfried_background_task_name[];
extern void opening_draw_siegfried_background_task();
extern void opening_start_vibration(int a, int b, int c);
extern int opening_setup_human_step(int fighter);
extern void wind_init_rotating_strongest(void);
extern void wind_update_turning(void);

/* Runs Siegfried's scene: he sinks slowly, while a second fighter, which is loaded during the scene, shows from
 * frame 10 behind him. */
void opening_update_siegfried_scene(void)
{
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    SceneWork *work = g_task_current_work;
    int time = task->frames;
    float *unused_pos = &work->pos_x;
    CameraState *camera;
    int frame = state->slot[work->sel].frame;
    register int mode = work->mode;
    Fighter *fighter = &g_fighters[work->fighter];
    int sel = work->sel;
    Fighter *other = fighter->opponent;
    Task *child;

    if (frame == 0)
        wind_init_rotating_strongest();
    wind_update_turning();
    fighter->wind = g_wind_vector;
    /* Load the second fighter, one step per frame. */
    if (frame >= 4 && work->step == 0) {
        state->setup_current_slot = 1;
        if (opening_setup_human_step(other->side) == 0) {
            state->setup_current_slot = 0;
            work->step = 1;
            other->px = -0.88f;
            other->py = 0.54f;
            other->pz = -0.85f;
            other->rx = 0.0f;
            other->ry = 0.0f;
            other->rz = 0.0f;
        }
    }
    if (frame == 4) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_siegfried_background_task,
                            g_opening_siegfried_background_task_name);
        TASK_FRAMES(child) = 0;
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    /* The two poses. */
    if (frame < 349) {
        if (frame > 4) {
            if (frame < 240)
                fighter->py += -0.0081702117f;
            fighter->active = 1;
            opening_pose_fighter(fighter, 26, 10, frame, 0);
        }
        if (frame == 235)
            opening_start_vibration(12, -6, 20);
    } else {
        fighter->active = 0;
    }
    if (frame == 349) {
        state->side_in_use[other->side].in_use = 0;
        state->weapon_in_use[other->side].in_use = 0;
        other->active = 0;
    }
    state->motion_1p_stopped = 0;
    if (frame > 10 && frame < 348) {
        other->active = 1;
        opening_pose_fighter(other, 25, 14, frame, 0);
        state->side_in_use[fighter->side].in_use = 1;
        state->weapon_in_use[fighter->side].in_use = 1;
    } else {
        other->active = 0;
        state->side_in_use[other->side].in_use = 0;
        state->weapon_in_use[other->side].in_use = 0;
    }
    if (frame == 343)
        fade_start(SC_FADE_TO_BLACK, 12);
    camera = &g_camera_state;
    camera->distance = 2.0f;
    camera->target_x = 0.0f;
    camera->target_y = 1.5f;
    camera->target_z = 0.0f;
    camera->roll = 0.0f;
    camera->yaw = 0.0f;
    camera->pitch = 0.0f;
    state->slot[sel].frame++;
}
