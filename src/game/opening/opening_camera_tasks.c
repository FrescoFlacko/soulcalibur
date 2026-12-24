/* @unit 8c0df780-8c0dff00 -round=zero -speed */
/* Task callbacks that run one pose function each frame and end the task when it reports it is done. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern int opening_flying_weapon_camera_step(Fighter *p, float frame);
extern int opening_tracking_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_mitsurugi_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_nightmare_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_head_orbit_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_astaroth_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_xianghua_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_edge_master_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_kilik_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_lady_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_hill_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_fight_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_faces_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_fire_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_inferno_camera_step(Fighter *p, SceneState *s, float frame);
extern int opening_ivy_camera_step(Fighter *p, float frame);

void opening_update_flying_weapon_camera_task(void)
{
    Task *task = g_task_current;
    SceneState *s = &g_opening_state;

    if (opening_flying_weapon_camera_step(&g_fighters[SEL.fighter], s->camera_frame))
        task_destroy(task, SC_TASK_END);
    if (task->param != s->cur)
        task_destroy(task, SC_TASK_END);
}

void opening_update_tracking_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_tracking_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_mitsurugi_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_mitsurugi_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_nightmare_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_nightmare_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_head_orbit_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_head_orbit_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_astaroth_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_astaroth_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_xianghua_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_xianghua_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_edge_master_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_edge_master_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_kilik_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_kilik_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_lady_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_lady_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_hill_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_hill_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_fight_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_fight_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_faces_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_faces_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_fire_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_fire_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_inferno_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = g_opening_state.frame;
    if (opening_inferno_camera_step(fighter, &g_opening_state, frame))
        task_destroy(task, SC_TASK_END);
}

void opening_update_ivy_camera_task(void)
{
    Task *task = g_task_current;
    Fighter *fighter = &g_fighters[g_opening_state.slot[g_opening_state.cur].fighter];
    float frame;

    frame = (unsigned int)task->frames;
    if (opening_ivy_camera_step(fighter, frame))
        task_destroy(task, SC_TASK_END);
    task->frames++;
}
