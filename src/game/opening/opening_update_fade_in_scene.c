/* @unit 8c0cd1e0-8c0cd480 -round=zero -speed */
/* Opening: runs the scene that fades the fighter in; also starts the scene with the following
   camera. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

typedef struct {
    char pad_000[0x16C];
    int fighter_alpha[2];
    char pad_174[0x17C - 0x174];
    int face_detail;
} GameState;

extern GameState g_system;
extern Vec4 g_wind_vector;
extern int g_opening_fade_in_motions[];
extern char g_opening_default_scene_task_name[], g_opening_tracking_camera_task_name[];
extern void wind_update_steady(void);
extern void camera_set_opening_tracks(int a, int b);
extern void opening_tracking_camera_init(void);
extern void opening_update_tracking_camera_task();
extern void opening_update_tracking_scene();

void opening_update_fade_in_scene(void)
{
    Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    Fighter *fighter = &g_fighters[0];
    SceneState *scene = &g_opening_state;
    int frame = scene->slot[w->sel].frame;
    int sel = w->sel;
    int character;
    int alpha;

    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    wind_update_steady();
    if (0) /* compiled out, but it still reserves FR15 */
        math_mtx_rot_zyx(0, frame, 0.0f, 0.0f);
    fighter->wind = g_wind_vector;
    if (frame == 0)
        g_system.face_detail = 1;
    if (0) /* compiled out: shifts the scratch registers */
        debug_print_stub(0);
    character = fighter->character;
    fighter->character = SC_CHAR_MITSURUGI;
    camera_play_track(fighter, (float)(scene->camera_frame + -180));
    fighter->character = character;
    if (w->sel != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (frame > 0) {
        fighter->active = 1;
        opening_pose_fighter(fighter, g_opening_fade_in_motions[fighter->character], 14, frame + 1,
                             1);
        alpha = frame * 4;
        if (alpha > SC_COLOR_MAX)
            alpha = SC_COLOR_MAX;
        g_system.fighter_alpha[fighter->side] = alpha;
    } else {
        fighter->active = 0;
        g_system.fighter_alpha[fighter->side] = 0;
    }
    scene->slot[sel].frame++;
}

void opening_init_tracking_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *task;
    SceneWork *w;
    Fighter *p;

    camera_set_opening_tracks(s->camera_track_data, s->camera_track_data_2);
    opening_tracking_camera_init();
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_tracking_camera_task,
                       g_opening_tracking_camera_task_name);
    task->wait = SC_OPENING_SCENE_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_tracking_scene,
                       g_opening_default_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SC_OPENING_SCENE_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    p->px = 0.0f;
    p->py = 0.0f;
    p->pz = 0.0f;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    wind_clear();
}
