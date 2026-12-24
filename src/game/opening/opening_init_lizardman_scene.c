/* @unit 8c0d5a40-8c0d5b40 -round=zero -speed */
/* Opening: starts Lizardman's scene: places the fighter and creates the task that runs it. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_lizardman_scene();
extern char g_opening_lizardman_scene_task_name[];

void opening_init_lizardman_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    camera_start_track(4);
    fighter = &g_fighters[SEL.fighter];
    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_lizardman_scene,
                       g_opening_lizardman_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SC_OPENING_SCENE_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}
