/* @unit 8c0d1e60-8c0d1f80 -round=zero -speed */
/* Opening: starts Nightmare's first scene: places the fighter and creates the task that runs it. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void demo_night_scene_update();
extern char g_opening_nightmare_intro_task_name[];
extern int opening_nightmare_camera_init(void);

void opening_init_nightmare_intro_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    opening_nightmare_camera_init();
    fighter = &g_fighters[SEL.fighter];
    fighter->px = 0.0f;
    fighter->py = -100.0f;
    fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_night_scene_update,
                       g_opening_nightmare_intro_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = 433;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    w->rot_x = 0.0f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
    camera_reset();
}
