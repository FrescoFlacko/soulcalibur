/* @unit 8c0d4ce0-8c0d4e20 -round=zero -speed */
/* Opening: starts Sophitia's scene: places the fighter and creates the task that runs it. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_sophitia_scene();
extern char g_opening_sophitia_scene_task_name[];

void opening_init_sophitia_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    fighter = &g_fighters[SEL.fighter];
    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_sophitia_scene,
                       g_opening_sophitia_scene_task_name);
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
    w->rot_x = -0.046f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    w->pos_x = 0.0f;
    w->pos_y = 0.3f;
    w->pos_z = 60.0f;
    fade_start(SC_FADE_FROM_WHITE, 15);
    w->unk_14 = w->unk_18 = w->unk_1C = 1.0f;
    wind_clear();
}
