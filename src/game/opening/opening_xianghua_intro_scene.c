/* @unit 8c0d18e0-8c0d1e60 -round=zero -speed */
/* Opening: the first scene of Xianghua, with its own camera places and fades. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define SECOND_SHOT 90
#define SECOND_SHOT_END 131
#define LAST_SHOT 150
#define SCENE_WAIT 207
#define SHOT_FRAMES 89

#define WEAPON_BONE 0x1800 /* offset of the weapon bone in the pose matrices */

extern void opening_update_xianghua_intro_scene();
extern char g_opening_xianghua_intro_scene_task_name[];
void opening_init_xianghua_intro_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;
    fighter = &g_fighters[SEL.fighter];
    fighter->px = 0.0f;
    fighter->py = 10.0f;
    fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_xianghua_intro_scene,
                       g_opening_xianghua_intro_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SCENE_WAIT;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    w->rot_x = 0.0f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}
typedef struct {
    int id;
    float x, y;
    float dx;
    float dy;
} PanelWork;
extern Vec4 g_wind_vector;
extern Vec4 g_opening_xianghua_intro_wind_start, g_opening_xianghua_intro_wind_middle,
    g_opening_xianghua_intro_wind_end;
extern char g_opening_xianghua_speed_lines_task_name[],
    g_opening_xianghua_gradient_bands_task_name[], g_opening_xianghua_blue_gradient_task_name[];
extern void demo_speed_lines_spawn_vertical();
extern void demo_gradient_bands_vertical();
extern void opening_scroll_blue_gradient_task();
extern void wind_init_from_vector(Vec4 *v);
extern void wind_update_steady(void);

/* Runs Xianghua's first scene: until frame 89 she attacks between vertical speed lines, then come three close-ups
 * before a blue background, with short fades to black between them. */
void opening_update_xianghua_intro_scene(void)
{
    SceneWork *work;
    PanelWork *panel;
    Task *task;
    SceneState *state;
    Vec3 *rotation;
    int mode;
    Task *child;
    int frame;
    Mtx *weapon_mtx;
    int blend_mode;
    int sel;
    Fighter *fighter;
    Vec4 v;
    state = &g_opening_state;
    task = g_task_current;
    work = g_task_current_work;
    blend_mode = 6;
    frame = state->slot[work->sel].frame;
    sel = work->sel;
    fighter = &g_fighters[work->fighter];

    if (frame == 0)
        camera_start_track(79);

    /* Speed lines behind the attack. */
    if (frame == 1) {

        child = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_speed_lines_spawn_vertical,
                            g_opening_xianghua_speed_lines_task_name);
        child->wait = SHOT_FRAMES;
        if (0)
            fighter->active = 0;
        child->param = 0; /* SHC regalloc barrier */
        while (0)
            ; /* SHC regalloc barrier */

        child->state = SC_TASK_RUNS_FOR_TIME;
        if (0)
            fighter->active = 0; /* SHC regalloc barrier */

        child = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_gradient_bands_vertical,
                            g_opening_xianghua_gradient_bands_task_name);
        child->wait = SHOT_FRAMES;
        child->state = SC_TASK_RUNS_FOR_TIME;
        if (0)
            blend_mode = 2; /* SHC regalloc barrier */

        if (0)
            task = 0; /* SHC regalloc barrier */
    }

    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    if (0)
        fighter->active = 0; /* SHC regalloc barrier */
    if (0)
        task->frames++; /* SHC regalloc barrier */

    if (frame > 0 && frame < SECOND_SHOT)
        blend_mode = 4;
    if (frame >= SECOND_SHOT)
        blend_mode = 2;
    if (0)
        fighter->active = 0; /* SHC regalloc barrier */
    wind_update_steady();
    fighter->wind = g_wind_vector;
    if (frame > 1) {
        fighter->active = 1;
        opening_pose_fighter(fighter, 10, blend_mode, frame, 0);
    } else {
        fighter->active = 0;
    }
    if (frame > 1 && frame < SECOND_SHOT) {
        weapon_mtx = (Mtx *)(fighter->pose_matrices + WEAPON_BONE);
        rotation = (Vec3 *)&work->rot_x;
        weapon_mtx->m30 = 0.0f;
        weapon_mtx->m31 = 0.0f;
        weapon_mtx->m32 = 0.0f;

        math_mtx_rot_zyx(weapon_mtx, rotation->x, rotation->y, rotation->z);
        camera_play_track(fighter, (float)frame + 1.0f);
        if (frame < 85)
            v = g_opening_xianghua_intro_wind_start;
        else
            v = g_opening_xianghua_intro_wind_middle;
        wind_init_from_vector(&v);
    }
    if (0)
        wind_init_from_vector(&v); /* SHC regalloc barrier */

    /* The blue background. */
    if (frame == SECOND_SHOT) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_scroll_blue_gradient_task,
                            g_opening_xianghua_blue_gradient_task_name);
        panel = (PanelWork *)(child + 1);
        panel->x = 0.0f;
        panel->y = 0.0f;
        panel->dx = 0.0f;
        panel->dy = 2.0f;
        v = g_opening_xianghua_intro_wind_end;
        wind_init_from_vector(&v);
    }
    if (frame >= SECOND_SHOT) {
        weapon_mtx = (Mtx *)(fighter->pose_matrices + WEAPON_BONE);
        weapon_mtx->m30 = 0.0f;
        weapon_mtx->m31 = 100.0f;
        weapon_mtx->m32 = 0.0f;
    }
    if (frame == SECOND_SHOT) {
        fighter->py = 0.0f;
        fighter->px = 0.0f;
        g_camera_state.target_y = 1.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.roll = 0.0f;
    }
    /* The first close-up. */
    if (frame >= SECOND_SHOT && frame <= SECOND_SHOT_END) {
        fighter->py = 0.0f;
        fighter->px = 0.0f;
        g_camera_state.distance = 0.6f;
        g_camera_state.target_y = 1.4f;
        g_camera_state.target_x = 0.1f;
        g_camera_state.pitch = -0.03f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.roll = 0.0f;
        if (frame == 117)
            fade_start(SC_FADE_TO_BLACK, 18);
    }
    /* The second one. */
    if (frame == SECOND_SHOT_END) {
        fade_start(SC_FADE_NONE, 0);
        g_camera_state.distance = 0.83f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 0.35f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.12f;
        g_camera_state.roll = 0.0f;
    }
    if (frame >= SECOND_SHOT_END + 1 && frame <= LAST_SHOT - 1) {
        g_camera_state.distance = 0.83f;
        g_camera_state.target_y -= 0.001f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.12f;
        g_camera_state.roll = 0.0f;
        if (frame == 145)
            fade_start(SC_FADE_TO_BLACK, 8);
    }
    /* The third one. */
    if (frame == LAST_SHOT - 1 || frame == LAST_SHOT - 2) {
        fade_start(SC_FADE_NONE, 0);
        g_camera_state.distance = 0.6f;
        g_camera_state.target_y = 0.8f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.yaw = 0.28f;
        g_camera_state.roll = 0.0f;
    }
    if (frame == LAST_SHOT)
        g_camera_state.target_y = 0.8f;
    if (frame >= LAST_SHOT && frame <= 210) {
        fade_start(SC_FADE_NONE, 0);
        g_camera_state.target_y += 0.001f;
    }

    task->frames++;
    state->slot[sel].frame++;
}
