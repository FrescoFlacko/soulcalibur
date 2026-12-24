/* @unit 8c0ccf20-8c0cd100 -round=zero -speed */
/* Opening: the scene with the name logo; also starts the flying weapon scene. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_name_logo_camera_init(void);
extern void opening_update_name_logo_scene();
extern void opening_update_name_logo_task();
extern void demo_ripple_sheet_update();
extern void demo_backdrop_update();
extern void opening_request_weapon_pack(void);
extern char g_opening_name_logo_scene_task_name[];
extern char g_opening_name_logo_task_name[];
extern char g_opening_ground_task_name[];
extern char g_opening_ground_backdrop_task_name[];
extern char g_opening_flying_weapon_scene_task_name[];
extern int opening_flying_weapon_camera_init(void);
extern void demo_weapon_sequence_update(void);

void opening_init_name_logo_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *task;
    SceneWork *w;

    opening_name_logo_camera_init();
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_name_logo_scene,
                       g_opening_name_logo_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = 480;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->sel = s->cur;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_name_logo_task,
                       g_opening_name_logo_task_name);
    task->param = s->cur;
    task =
        task_create(SC_TASK_KIND_NO_DRAW, 1, demo_ripple_sheet_update, g_opening_ground_task_name);
    task->wait = 200;
    task->state = SC_TASK_WAITS;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_backdrop_update,
                       g_opening_ground_backdrop_task_name);
    task->wait = 200;
    task->state = SC_TASK_WAITS;
    opening_request_weapon_pack();
    SEL.frame = 0;
}

void opening_update_name_logo_scene(void)
{
    Task *task = g_task_current;
    register SceneWork *w = g_task_current_work;
    Fighter *fighter = g_fighters;
    register SceneState *scene = &g_opening_state;
    int mode = w->mode;
    int sel = w->sel;
    int time = task->frames;
    register int frame = scene->slot[w->sel].frame;

    if (frame == 4)
        camera_start_track(14);
    if (frame > 180 && frame < 1980)
        camera_play_track(fighter, frame - 180);
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END);
    scene->slot[sel].frame++;
}

void opening_init_flying_weapon_scene(void)
{
    SceneState *scene = &g_opening_state;
    Task *task;

    opening_flying_weapon_camera_init();
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_weapon_sequence_update,
                       g_opening_flying_weapon_scene_task_name);
    task->param = scene->cur;
    task->frames = 0;
    wind_clear();
}
