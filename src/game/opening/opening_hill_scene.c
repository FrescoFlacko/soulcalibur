/* @unit 8c0ced60-8c0cf120 -round=zero -speed */
/* Opening: the scene on the hill, with its changing light. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

typedef struct {
    short unk_00;
    short key0_saturation;
    char pad_04[0x2E - 0x04];
    short key5_level;
} StageLightKeys;

extern Vec4 g_wind_vector;
extern char g_opening_hill_scene_task_name[], g_opening_cervantes_background_task_name[];
extern StageLightKeys g_opening_hill_light;
extern char g_stage_light_sets[];

typedef struct {
    int fighter;
    int unk_04;
    int sel;
    int unk_0C;
    int depth;
} CloseUpWork;

extern void opening_spawn_hill_background_task();
extern void wind_init_random_gusts(void);
extern void wind_update_gusting(void);
extern void stage_light_set(StageLightKeys *d);
extern void stage_light_update(void *p);
void opening_update_hill_scene(void);
void opening_update_hill_light(int n);

void opening_init_hill_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    fighter = &g_fighters[SEL.fighter];
    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_hill_scene,
                       g_opening_hill_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = 399;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
    wind_init_random_gusts();
}

void opening_update_hill_light(int frame)
{
    StageLightKeys *keys;
    unsigned int x;

    frame = frame > 199 ? 199 : frame;
    keys = &g_opening_hill_light;
    keys->key0_saturation += 11;
    keys->key5_level = ((unsigned int)frame * 4096 + 50) / 100;
    stage_light_set(keys);
    stage_light_update(g_stage_light_sets);
}

/* Runs the scene on the hill: a slow approach, then from frame 89 the face of the fighter while the light changes,
 * and a fade to black. */
void opening_update_hill_scene(void)
{
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    CloseUpWork *work = (CloseUpWork *)g_task_current_work;
    int sel = work->sel;
    int frame = state->slot[work->sel].frame;
    Fighter *fighter = &g_fighters[work->fighter];
    Task *child;
    StageLightKeys *light;
    int light_time;

    if (frame == 0) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_spawn_hill_background_task,
                            g_opening_cervantes_background_task_name);
        child->param = state->cur;
        child->frames = 0;
        g_camera_state.mode = SC_CAM_MANUAL;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 1.2f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.distance = 2.4f;
        light = &g_opening_hill_light;
        light->key0_saturation = 1992;
    }
    if (frame >= 0 && frame <= 88)
        g_camera_state.distance -= 0.001f;
    if (frame == 89) {
        fade_start(SC_FADE_NONE, 0);
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 1.7f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.distance = 0.6f;
        work->depth = 0;
    }
    if (frame >= 89 && frame <= 254) {
        light_time = work->depth;
        g_camera_state.pitch += 0.0002f;
        g_camera_state.distance -= 0.002f;
        opening_update_hill_light(light_time);
        work->depth += 3;
        if (frame == 220)
            fade_start(SC_FADE_TO_BLACK, 41);
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    wind_update_gusting();
    fighter->wind = g_wind_vector;
    task->frames++;
    if (frame > 0) {
        if (work->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 0);
        else
            opening_pose_fighter_2p(sel, frame, 0);
        fighter->active = 1;
    } else {
        fighter->active = 0;
    }
    state->slot[sel].frame++;
}
