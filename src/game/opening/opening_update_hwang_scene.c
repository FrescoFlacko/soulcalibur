/* @unit 8c0d5260-8c0d54c0 -round=zero -speed */
/* Opening: runs Hwang's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void wind_init_rotating_strongest(void);
extern void wind_update_turning(void);
extern void opening_draw_hwang_background(void);
extern Vec4 g_wind_vector;

/* Runs Hwang's scene: he moves in front of a model with his own background, for 350 frames. */
void opening_update_hwang_scene(void)
{
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    int time = task->frames;
    SceneWork *work = g_task_current_work;
    int mode = work->mode;
    int sel = work->sel;
    int frame = state->slot[work->sel].frame;
    Fighter *fighter = &g_fighters[work->fighter];
    CameraState *camera;
    SceneModel *model;
    SceneCamera *view;
    Mtx *matrix;
    unsigned int i;
    int step = work->step;

    if (frame == 0)
        wind_init_rotating_strongest();
    wind_update_turning();
    fighter->wind = g_wind_vector;
    opening_draw_hwang_background();
    if (frame == 0) {
        camera = &g_camera_state;
        camera->mode = 16;
        camera->distance = 2.0f;
        camera->target_x = camera->target_y = 1.5f;
        camera->target_z = 0.0f;
        camera->pitch = 0.0f;
        camera->roll = 0.0f;
        camera->yaw = 0.0f;
    }
    if (frame >= 5) {
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        for (i = 0; i < state->nmtx[0]; i++) {
            math_mtx_rot_zyx(matrix, 0.0f, 0.0f, 0.0f);
            matrix->m32 = 0.0f;
            matrix->m31 = 0.0f;
            matrix->m30 = 0.0f;
            matrix->m23 = 1.0f;
            matrix->m13 = 1.0f;
            matrix->m03 = 1.0f;
            matrix->m33 = 1.0f;
            matrix++;
        }
        model_draw_shape(model, &view->view[1]);
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    camera_play_track(fighter, frame);
    task->frames++;
    if (frame > 0) {
        if (work->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
        fighter->active = 1;
    } else {
        fighter->active = 0;
    }
    state->slot[sel].frame++;
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
}
