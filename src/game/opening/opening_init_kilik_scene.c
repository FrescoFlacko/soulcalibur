/* @unit 8c0ce660-8c0ce760 -round=zero -speed */
/* Opening: starts Kilik's scene: places the fighter and creates the task that runs it. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_kilik_scene();
extern char g_opening_kilik_scene_task_name[];

void opening_init_kilik_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    camera_start_track(3);
    fighter = &g_fighters[SEL.fighter];
    fighter->pz = fighter->py = fighter->px = 0.0f;
    fighter->rz = fighter->ry = fighter->rx = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_kilik_scene,
                       g_opening_kilik_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SC_OPENING_SCENE_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    w->pos_x = w->pos_y = w->pos_z = 0.0f;
    w->rot_x = w->rot_y = w->rot_z = 0.0f;
    wind_clear();
}
