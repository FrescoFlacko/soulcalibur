/* @unit 8c0ce140-8c0ce240 -round=zero -speed */
/* Opening: starts Edge Master's scene: places the fighter and creates the task that runs it. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_edge_master_scene();
extern char g_opening_edge_master_scene_task_name[];
extern int opening_edge_master_camera_init(void);

void opening_init_edge_master_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    opening_edge_master_camera_init();
    fighter = &g_fighters[SEL.fighter];
    fighter->pz = fighter->py = fighter->px = 0.0f;
    fighter->rz = fighter->ry = fighter->rx = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_edge_master_scene,
                       g_opening_edge_master_scene_task_name);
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
