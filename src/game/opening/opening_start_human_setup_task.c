/* @unit 8c0d80e0-8c0d81c0 -round=zero -speed */
/* Opening: starts the preparation of a scene's fighters and weapons, and sets its light. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

extern char g_opening_human_setup_task_name[];
extern char g_opening_weapon_setup_task_name[];
extern char g_stage_light_sets[];
extern void opening_setup_human_task(void);
extern void opening_setup_weapon_task(void);
extern void stage_light_set(char *p);
extern void stage_light_update(char *p);

void opening_start_human_setup_task(int delay)
{
    SceneState *scene = &g_opening_state;
    SceneDef *scene_def =
        &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[scene->next_slot]]];

    if (scene_def->human_count > 0) {
        Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_setup_human_task,
                                 g_opening_human_setup_task_name);
        task->wait = delay;
        task->state = SC_TASK_RUNS_FOR_TIME;
    }
}

void opening_start_weapon_setup_task(void)
{
    Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_setup_weapon_task,
                             g_opening_weapon_setup_task_name);
}

void opening_cue_set_light(void)
{
    SceneState *scene = &g_opening_state;

    SceneDef *scene_def =
        &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[scene->cur]]];
    char *light_set = (char *)&scene_def->light_set;

    scene->scene_lights[scene->cur] = light_set;
    stage_light_set(light_set);
    stage_light_update(g_stage_light_sets);
}
