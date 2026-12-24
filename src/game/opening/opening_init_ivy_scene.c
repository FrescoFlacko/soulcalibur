/* @unit 8c0d0ee0-8c0d0fe0 -round=zero -speed */
/* Opening: starts Ivy's scene: places the fighter and creates the task that runs it. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_ivy_scene();
extern char g_opening_ivy_scene_task_name[];
extern int opening_ivy_camera_init(void);

void opening_init_ivy_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    opening_ivy_camera_init();
    fighter = &g_fighters[SEL.fighter];
    fighter->px = 0.5f;
    fighter->py = 0.0f;
    fighter->pz = 2.2f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_ivy_scene,
                       g_opening_ivy_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SC_OPENING_SCENE_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    w->step = 0;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}
