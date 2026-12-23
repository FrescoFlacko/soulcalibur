/* @unit 8c0df620-8c0df6e0 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_transition_camera_step(void);

void opening_place_fighter(Fighter *p, SceneState *s)
{
    p->px = s->fighter_pos.x;
    p->py = s->fighter_pos.y;
    p->pz = s->fighter_pos.z;
    p->waist_turn = p->heading = 0.0f;
    p->rx = s->fighter_rot.x;
    p->ry = s->fighter_rot.y;
    p->rz = s->fighter_rot.z;
}

void opening_update_transition_camera_task(void)
{
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;

    opening_transition_camera_step();
    if (t->param != s->cur)
        task_destroy(t, 0);
}
