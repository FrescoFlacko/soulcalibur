/* @unit 8c0df620-8c0df6e0 -round=zero -speed */
/* Opening: puts a fighter at the place of a scene, and runs the camera between scenes. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_transition_camera_step(void);

void opening_place_fighter(Fighter *fighter, SceneState *scene)
{
    fighter->px = scene->fighter_pos.x;
    fighter->py = scene->fighter_pos.y;
    fighter->pz = scene->fighter_pos.z;
    fighter->waist_turn = fighter->heading = 0.0f;
    fighter->rx = scene->fighter_rot.x;
    fighter->ry = scene->fighter_rot.y;
    fighter->rz = scene->fighter_rot.z;
}

void opening_update_transition_camera_task(void)
{
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;

    opening_transition_camera_step();
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END);
}
