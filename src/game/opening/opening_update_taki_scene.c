/* @unit 8c0d41c0-8c0d4540 -round=zero -speed */
/* Opening: runs Taki's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

typedef struct {
    char pad_000[0x16C];
    int fighter_alpha[2];
} SystemState;

extern SystemState g_system;
extern Vec4 g_wind_vector;
extern Vec4 g_opening_taki_wind;
extern char g_opening_taki_background_task_name[];
extern Vec4 g_opening_taki_petal_area;
extern char g_opening_taki_petal_spawn_triangle[];
extern void opening_draw_taki_background_task();
extern void wind_init_from_vector(Vec4 *v);
extern void stage_petals_create_in_area(int tex, int a, int b, int c, Vec4 *v, void *d);
extern void wind_update_steady(void);
extern int opening_setup_human_step(int fighter);

/* Runs Taki's scene: from frame 30 to 300 a second fighter stands behind her, half transparent. */
void opening_update_taki_scene(void)
{
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    SceneWork *work = g_task_current_work;
    int frame = state->slot[work->sel].frame;
    int sel = work->sel;
    Fighter *fighter = &g_fighters[work->fighter];
    Fighter *ghost = fighter->opponent;
    Task *child;
    int time = task->frames;
    SceneCam *cam;
    char *image;
    Vec4 color;
    int step = work->step;

    if (frame == 0) {
        camera_start_track(16);
        cam = &state->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
        cam = &state->cam[4];
        image = cam->image_data;
        palette_load(image + 20, 496, 16, SC_PALETTE_OPAQUE);
        color = g_opening_taki_wind;
        wind_init_from_vector(&color);
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_taki_background_task,
                            g_opening_taki_background_task_name);
        child->wait = 352;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = 0;
        child->frames = 0;
    }
    if (frame == 10) {
        color = g_opening_taki_petal_area;
        stage_petals_create_in_area(state->tex[4], 31, 0, 4, &color,
                                    g_opening_taki_petal_spawn_triangle);
    }
    wind_update_steady();
    fighter->wind = g_wind_vector;
    /* Load the second fighter, one step per frame. */
    if (frame >= 4 && work->step == 0) {
        state->setup_current_slot = 1;
        if (opening_setup_human_step(ghost->side) == 0) {
            state->setup_current_slot = 0;
            work->step = 1;
            ghost->px = 0.0f;
            ghost->py = 0.0f;
            ghost->pz = 0.0f;
            ghost->rx = 0.0f;
            ghost->ry = 0.0f;
            ghost->rz = 0.0f;
        }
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
    if (frame > 30 && frame < 300) {
        ghost->active = 1;
        g_system.fighter_alpha[ghost->side] = 128;
        opening_pose_fighter(ghost, 95, 6, frame + 1, 0);
    } else {
        ghost->active = 0;
        g_system.fighter_alpha[ghost->side] = 255;
        state->side_in_use[ghost->side].in_use = 0;
        state->weapon_in_use[ghost->side].in_use = 0;
    }
    if (frame == 300) {
        state->side_in_use[ghost->side].in_use = 0;
        state->weapon_in_use[ghost->side].in_use = 0;
        ghost->active = 0;
    }
    state->motion_1p_stopped = 0;
    if (frame > 4) {
        fighter->active = 1;
        opening_pose_fighter(fighter, 21, 6, frame + 1, 0);
    }
    camera_play_track(fighter, TASK_FRAMES(task));
    state->slot[sel].frame++;
    if (frame == 345)
        fade_start(SC_FADE_TO_BLACK, 10);
}
