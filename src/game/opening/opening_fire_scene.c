/* @unit 8c0d02c0-8c0d0ee0 -round=zero -speed */
/* Opening: the scene in the fire. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

/* The scene is cut by its own clock: each shot starts at one of these frames. */
#define FIRST_SHOT 24
#define JUMP_SHOT 60
#define JUMP_END 81
#define TRACK_SHOT 104
#define SECOND_SHOT 138
#define THIRD_SHOT 196
#define FOURTH_SHOT 211
#define FIFTH_SHOT 224
#define LAST_SHOT 232
#define SCENE_WAIT 278
#define CLOSE_DISTANCE 0.48f
#define AWAY -100.0f /* moves the fighter out of sight */

extern void opening_update_fire_scene();
extern char g_opening_fire_scene_task_name[];
void opening_init_fire_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    CameraState *camera;
    SceneState *s = &g_opening_state;
    fighter = &g_fighters[SEL.fighter];
    fighter->pz = fighter->py = fighter->px = 0.0f;
    camera = &g_camera_state;
    camera->mode = 16;
    camera->distance = 2.0f;
    camera->roll = 0.0f;
    camera->yaw = 0.0f;
    camera->pitch = 0.0f;
    camera->target_z = 0.0f;
    camera->target_y = 0.0f;
    camera->target_x = 0.0f;
    camera->distance = CLOSE_DISTANCE;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_fire_scene,
                       g_opening_fire_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SCENE_WAIT;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    w->rot_x = 0.25f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    w->pos_x = 0.0f;
    w->pos_y = 0.0f;
    w->pos_z = 0.0f;
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}
extern int g_opening_fight_motions_b[];
extern char g_opening_fire_spawner_task_name[];
extern void opening_create_fire_task();

/* Runs the scene in the fire: shots of the weapon alternate with shots of the fighter, faster and faster, and a
 * wall of fire covers every change. ang and position place the weapon in front of the camera. */
void opening_update_fire_scene(void)
{
    Task *fire;
    Task *task;
    SceneWork *work;
    SceneState *state;
    int sel;
    SceneModel *model;
    Vec3 *position;
    int frame;
    SceneCam *cam;
    SceneCamera *view;
    Fighter *fighter;
    Vec3 *ang;
    char *image;
    Mtx *matrix;
    int step;
    float unused_frame;
    int u, y;
    state = &g_opening_state;
    task = g_task_current;
    work = g_task_current_work;
    sel = work->sel;
    frame = state->slot[sel].frame;
    fighter = &g_fighters[work->fighter];
    step = work->step;
    if (frame == 0) {
        cam = &state->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 16, SC_PALETTE_OPAQUE);
    }
    if (frame == 0) {
        fire = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_create_fire_task,
                           g_opening_fire_spawner_task_name);
        fire->wait = 24;
        fire->state = SC_TASK_RUNS_FOR_TIME;
    }
    /* The weapon, first time. */
    if (frame == FIRST_SHOT) {
        position = (Vec3 *)&work->pos_x;
        ang = (Vec3 *)&work->rot_x;

        ang->x = 0.18f;

        ang->y = 0.0f;
        ang->z = 0.11f;
        position->x = -0.35f;
        position->y = -0.3f;

        position->z = 0.0f;
    }
    if (frame >= FIRST_SHOT && frame <= JUMP_SHOT - 1) {
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        position = (Vec3 *)&work->pos_x;
        ang = (Vec3 *)&work->rot_x;
        math_mtx_rot_zyx(matrix, ang->x, ang->y, ang->z);
        matrix->m30 = position->x;
        matrix->m31 = position->y;
        matrix->m32 = position->z;
        matrix->m23 = 1.0f;
        matrix->m13 = 1.0f;
        matrix->m03 = 1.0f;
        matrix->m33 = 1.0f;
        position->x += 0.00375f;
        position->y += 0.002f;
        ang->x += 0.0018f;

        if (0)
            fighter->px = fighter->py; /* SHC regalloc barrier */

        model_draw_shape(model, &view->view[1]);
    }
    if (0)
        fighter->px = fighter->py + fighter->pz; /* SHC regalloc barrier */

    /* The fighter. */
    if (frame == JUMP_SHOT - 1) {
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 1.7f;
        g_camera_state.distance = 5.0f;
        g_camera_state.pitch = -0.08f;
        g_camera_state.yaw = 0.41f;
        g_camera_state.roll = 0.0f;
    }
    if (frame == JUMP_SHOT) {
        fade_start(SC_FADE_NONE, 0);
        task->frames = 0;
        fighter->px = fighter->py = fighter->pz = 0.0f;
        fighter->rx = fighter->ry = fighter->rz = 0.0f;
    }
    if (frame >= JUMP_SHOT && frame <= JUMP_END) {
        fighter->active = 1;
        opening_pose_fighter(fighter, g_opening_fight_motions_b[fighter->character], 6,
                             task->frames + 1, 1);
        state->motion_1p_stopped = 0;
        g_camera_state.distance -= 0.05f;
    }
    /* Out of the picture, behind fire, until frame 102. */
    if (frame == JUMP_END + 1) {
        fighter->py = AWAY;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        fire = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_create_fire_task,
                           g_opening_fire_spawner_task_name);
        fire->wait = 23;
        fire->state = SC_TASK_RUNS_FOR_TIME;
    }
    if (frame == 102) {
        camera_start_track(18);
        camera_play_track(fighter, 1.0f);
    }
    if (frame == TRACK_SHOT) {
        fighter->px = fighter->py = fighter->pz = 0.0f;
        fighter->rx = fighter->ry = fighter->rz = 0.0f;
        task->frames = 0;
    }
    if (frame >= TRACK_SHOT && frame <= SECOND_SHOT - 1) {
        fighter->active = 1;
        opening_pose_fighter(fighter, 44, 2, TASK_FRAMES(task) + 1, 1);
        state->motion_1p_stopped = 0;
        camera_play_track(fighter, TASK_FRAMES(task) + 2.0f);
    }
    /* The weapon, second time. */
    if (frame == SECOND_SHOT - 1) {
        ang = (Vec3 *)&work->rot_x;
        position = (Vec3 *)&work->pos_x;
        ang->x = 0.165f;
        ang->y = 0.0f;
        ang->z = 0.25f;
        position->x = 0.04f;
        position->y = -0.25f;
        position->z = 0.165f;
        g_camera_state.mode = SC_CAM_FREE_LOOK;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
    }
    if (frame >= SECOND_SHOT && frame <= 171) {
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        position = (Vec3 *)&work->pos_x;
        ang = (Vec3 *)&work->rot_x;
        math_mtx_rot_zyx(matrix, ang->x, ang->y, ang->z);
        matrix->m30 = position->x;
        matrix->m31 = position->y;
        matrix->m32 = position->z;
        matrix->m03 = matrix->m13 = matrix->m23 = 1.0f;
        matrix->m33 = 1.0f;
        position->y += 0.00275f;
        model_draw_shape(model, &view->view[1]);
    }
    if (frame == 170) {
        fighter->py = AWAY;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
        fire = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_create_fire_task,
                           g_opening_fire_spawner_task_name);
        fire->wait = 26;
        fire->state = SC_TASK_RUNS_FOR_TIME;
    }
    /* Third time. */
    if (frame == THIRD_SHOT) {
        ang = (Vec3 *)&work->rot_x;
        position = (Vec3 *)&work->pos_x;
        ang->x = 0.38f;
        ang->y = -0.005f;
        ang->z = 0.354f;
        position->x = 0.025f;
        position->y = -0.055f;
        position->z = 0.075f;
        g_camera_state.mode = SC_CAM_FREE_LOOK;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
    }
    if (frame >= THIRD_SHOT && frame <= 203) {
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        position = (Vec3 *)&work->pos_x;
        ang = (Vec3 *)&work->rot_x;
        math_mtx_rot_zyx(matrix, ang->x, ang->y, ang->z);
        matrix->m30 = position->x;
        matrix->m31 = position->y;
        matrix->m32 = position->z;
        matrix->m23 = 1.0f;
        matrix->m13 = 1.0f;
        matrix->m03 = 1.0f;
        matrix->m33 = 1.0f;
        model_draw_shape(model, &view->view[1]);
    }
    if (frame == 202) {
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
        fire = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_create_fire_task,
                           g_opening_fire_spawner_task_name);
        fire->wait = 9;
        fire->state = SC_TASK_RUNS_FOR_TIME;
    }
    /* Fourth time. */
    if (frame == FOURTH_SHOT) {
        ang = (Vec3 *)&work->rot_x;
        position = (Vec3 *)&work->pos_x;
        ang->x = 0.15f;
        ang->y = -0.005f;
        ang->z = 0.55f;
        position->x = -0.11f;
        position->y = -0.02f;
        position->z = 0.075f;
        g_camera_state.mode = SC_CAM_FREE_LOOK;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
    }
    if (frame >= FOURTH_SHOT && frame <= 217) {
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        position = (Vec3 *)&work->pos_x;
        ang = (Vec3 *)&work->rot_x;
        math_mtx_rot_zyx(matrix, ang->x, ang->y, ang->z);
        matrix->m30 = position->x;
        matrix->m31 = position->y;
        matrix->m32 = position->z;
        matrix->m23 = 1.0f;
        matrix->m13 = 1.0f;
        matrix->m03 = 1.0f;
        matrix->m33 = 1.0f;
        if (0)
            ang->x = 0.0f; /* SHC regalloc barrier */
        model_draw_shape(model, &view->view[1]);
    }
    if (frame == 216) {
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
        fire = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_create_fire_task,
                           g_opening_fire_spawner_task_name);
        fire->wait = 8;
        fire->state = SC_TASK_RUNS_FOR_TIME;
    }
    /* Fifth time. */
    if (frame == FIFTH_SHOT) {
        ang = (Vec3 *)&work->rot_x;
        position = (Vec3 *)&work->pos_x;
        ang->x = 0.345f;
        ang->y = -0.005f;
        ang->z = 0.645f;
        position->x = -0.195f;
        position->y = -0.255f;
        position->z = 0.075f;
        g_camera_state.mode = SC_CAM_FREE_LOOK;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
    }
    if (frame >= FIFTH_SHOT && frame <= 228) {
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        position = (Vec3 *)&work->pos_x;
        ang = (Vec3 *)&work->rot_x;
        math_mtx_rot_zyx(matrix, ang->x, ang->y, ang->z);
        matrix->m30 = position->x;
        matrix->m31 = position->y;
        matrix->m32 = position->z;
        matrix->m23 = 1.0f;
        matrix->m13 = 1.0f;
        matrix->m03 = 1.0f;
        matrix->m33 = 1.0f;
        model_draw_shape(model, &view->view[1]);
    }
    if (frame == 227) {
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
        fire = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_create_fire_task,
                           g_opening_fire_spawner_task_name);
        fire->wait = 5;
        fire->state = SC_TASK_RUNS_FOR_TIME;
    }
    /* The last look at the weapon. */
    if (frame == LAST_SHOT) {
        ang = (Vec3 *)&work->rot_x;
        position = (Vec3 *)&work->pos_x;
        if (0)
            ang++; /* SHC regalloc barrier */
        ang->x = 0.15f;
        ang->y = 0.0f;
        ang->z = -0.14f;
        position->x = 0.3f;
        position->y = -0.37f;
        position->z = -0.105f;
        g_camera_state.mode = SC_CAM_MANUAL;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = CLOSE_DISTANCE;
    }
    if (frame >= LAST_SHOT && frame <= 244) {
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        position = (Vec3 *)&work->pos_x;
        ang = (Vec3 *)&work->rot_x;
        math_mtx_rot_zyx(matrix, ang->x, ang->y, ang->z);
        matrix->m30 = position->x;
        matrix->m31 = position->y;
        matrix->m32 = position->z;
        matrix->m23 = 1.0f;
        matrix->m13 = 1.0f;
        matrix->m03 = 1.0f;
        matrix->m33 = 1.0f;
        model_draw_shape(model, &view->view[1]);
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    if (0)
        if (frame > 3)
            step = 1; /* SHC regalloc barrier */
    task->frames++;
    state->slot[sel].frame++;
}
