/* @unit 8c0d1440-8c0d1560 -round=zero -speed */
/* Opening: starts Kilik's first scene: places the fighter and creates the task that runs it. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_kilik_intro_scene();
extern char g_opening_kilik_intro_scene_task_name[];

void opening_init_kilik_intro_scene(void)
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
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_kilik_intro_scene,
                       g_opening_kilik_intro_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = 207;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    w->pos_x = 0.0f;
    w->pos_y = 0.0f;
    w->pos_z = 0.0f;
    w->rot_x = 0.0f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}
