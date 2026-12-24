/* @unit 8c0ce9c0-8c0ceac0 -round=zero -speed */
/* Opening: starts the lady's scene: places the fighter and creates the task that runs it. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_lady_scene();
extern char g_opening_lady_scene_task_name[];
extern int opening_lady_camera_init(void);

void opening_init_lady_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    opening_lady_camera_init();
    fighter = &g_fighters[SEL.fighter];
    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_lady_scene,
                       g_opening_lady_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = 576;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
}
