/* @unit 8c0d1560-8c0d18e0 -round=zero -speed */
/* Opening: runs Kilik's first scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define WEAPON_BONE 0x1800 /* offset of the weapon bone in the pose matrices */

typedef struct {
    int id;
    float x, y;
    float dx;
    float dy;
} PanelWork;

extern Vec4 g_wind_vector;
extern char g_opening_kilik_speed_lines_task_name[], g_opening_kilik_gradient_bands_task_name[],
    g_opening_kilik_red_gradient_task_name[];
extern void demo_speed_lines_spawn_horizontal();
extern void demo_gradient_bands_horizontal();
extern void opening_scroll_red_gradient_task();
extern void wind_init_random_gusts(void);
extern void wind_update_gusting(void);

/* Runs Kilik's first scene: until frame 89 he attacks between horizontal speed lines, then come two close-ups of
 * his face before a red background, each with a fade to black. */
void opening_update_kilik_intro_scene(void)
{
    Mtx *weapon_mtx;
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    SceneWork *work = g_task_current_work;
    int sel = work->sel;
    int frame = state->slot[work->sel].frame;
    Task *child;
    int step = work->step;
    int mode = work->mode;
    int time = task->frames;
    Fighter *fighter = &g_fighters[work->fighter];
    PanelWork *panel;

    model_set_weapon_flex_enabled(fighter->side, 0);
    if (frame == 0) {
        g_camera_state.mode = SC_CAM_MANUAL;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.distance = 3.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        wind_init_random_gusts();
        camera_start_track(81);
    }
    wind_update_gusting();
    fighter->wind = g_wind_vector;
    /* Speed lines behind the attack. */
    if (frame == 1) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_speed_lines_spawn_horizontal,
                            g_opening_kilik_speed_lines_task_name);
        child->wait = 89;
        child->param = 0;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_gradient_bands_horizontal,
                            g_opening_kilik_gradient_bands_task_name);
        child->wait = 89;
        child->state = SC_TASK_RUNS_FOR_TIME;
    }
    if (frame > 0) {
        fighter->active = 1;
        if (work->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
    }
    if (frame > 0 && frame < 90)
        camera_play_track(fighter, (float)frame + 1.0f);
    if (frame > 2 && frame < 90) {
        weapon_mtx = (Mtx *)(fighter->pose_matrices + WEAPON_BONE);
        weapon_mtx->m30 = 0.0f;
        weapon_mtx->m31 = 0.0f;
        weapon_mtx->m32 = 0.0f;
        math_mtx_rot_zyx(weapon_mtx, 0.0f, 0.0f, 0.0f);
    }
    /* The first close-up; the weapon goes out of the picture. */
    if (frame == 90) {
        weapon_mtx = (Mtx *)(fighter->pose_matrices + WEAPON_BONE);
        weapon_mtx->m30 = 0.0f;
        weapon_mtx->m31 = 100.0f;
        weapon_mtx->m32 = 0.0f;
        fighter->py = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 1.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.distance = 3.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.roll = 0.0f;
    }
    if (frame >= 90 && frame < 134) {
        if (frame == 90)
            fade_start(SC_FADE_NONE, 0);
        g_camera_state.distance = 0.6f;
        g_camera_state.target_y += 0.002525f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.roll = 0.0f;
        if (frame == 110)
            fade_start(SC_FADE_TO_BLACK, 24);
    }
    if (frame == 90) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_scroll_red_gradient_task,
                            g_opening_kilik_red_gradient_task_name);
        panel = (PanelWork *)(child + 1);
        panel->x = 0.0f;
        panel->y = 0.0f;
        panel->dx = 0.0f;
        panel->dy = 3.0f;
    }
    /* The second close-up. */
    if (frame >= 133 && frame < 208) {
        if (frame == 134)
            fade_start(SC_FADE_NONE, 0);
        g_camera_state.target_y = 1.55f;
        g_camera_state.distance = 0.63f;
        g_camera_state.pitch = 0.005f;
        g_camera_state.yaw = 0.11f;
        g_camera_state.roll = 0.0f;
        if (frame == 180)
            fade_start(SC_FADE_TO_BLACK, 27);
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    state->slot[sel].frame++;
}
