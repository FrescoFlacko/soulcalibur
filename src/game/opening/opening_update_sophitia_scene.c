/* @unit 8c0d4e20-8c0d5160 -round=zero -speed */
/* Opening: runs Sophitia's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern Vec4 g_wind_vector;
extern char g_opening_sophitia_light_curtain_task_name[];
extern void demo_light_curtain_glow_update();
extern void wind_init_diagonal_reverse(void);
extern void wind_update_steady(void);

/* Runs Sophitia's scene: she moves in a curtain of light, while a large model glides towards the back and slows
 * down. */
void opening_update_sophitia_scene(void)
{
    SceneState *state = &g_opening_state;
    Vec3 *rotation;
    Task *task = g_task_current;
    unsigned int i;
    SceneWork *work = g_task_current_work;
    int time = task->frames;
    int frame = state->slot[work->sel].frame;
    Task *child;
    int sel = work->sel;
    Fighter *fighter = &g_fighters[work->fighter];
    SceneCamera *view;
    SceneModel *model;
    CameraState *camera;
    float *step;
    Vec3 *position;
    Mtx *matrix;

    if (frame == 0) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_light_curtain_glow_update,
                            g_opening_sophitia_light_curtain_task_name);
        child->param = state->cur;
        child->frames = 0;
        wind_init_diagonal_reverse();
    }
    wind_update_steady();
    fighter->wind = g_wind_vector;
    fighter->ground_height = -20.0f;
    if (frame == 0) {
        camera = &g_camera_state;
        camera->mode = 22;
        camera->distance = 8.0f;
        camera->target_z = 0.0f;
        camera->target_y = 0.0f;
        camera->target_x = 0.0f;
        camera->pitch = 0.0f;
        camera->roll = 0.0f;
        camera->yaw = 0.0f;
    }
    /* The model; step is its speed, which shrinks. */
    if (frame >= 5) {
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        position = (Vec3 *)&work->pos_x;
        rotation = (Vec3 *)&work->rot_x;
        step = &work->unk_14;
        for (i = 0; i < state->nmtx[0]; i++, matrix++) {
            math_mtx_rot_zyx(matrix, rotation->x, rotation->y, rotation->z);
            /* debug print, compiled out */
            if (0)
                debug_print_stub(0, view); /* SHC regalloc barrier */
            matrix->m30 = position->x;
            matrix->m31 = position->y;
            matrix->m32 = position->z;
            matrix->m23 = 1.0f;
            matrix->m13 = 1.0f;
            matrix->m03 = 1.0f;
            matrix->m33 = 1.0f;
        }
        model_draw_shape(model, &view->view[1]);
        *step -= 0.0035f;
        if (*step > 0.004f) {
            position->x += *step * 0.0f;
            position->y += *step * 0.0f;
            position->z += -(*step * 0.6122222f);
            rotation->x += -(*step * 6.66666747e-05f);
            rotation->y += *step * 0.0f;
            rotation->z += *step * 0.0f;
        }
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    fighter->pz = 0.0f;
    if (0)
        debug_print_stub(0, model); /* SHC regalloc barrier */
    fighter->py = 0.0f;
    fighter->px = 0.0f;
    fighter->rz = 0.0f;
    fighter->ry = 0.0f;
    fighter->rx = 0.0f;
    if (frame > 0) {
        if (work->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
        fighter->active = 1;
    } else {
        fighter->active = 0;
    }
    task->frames++;
    state->slot[sel].frame++;
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
}
