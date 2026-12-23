/* @unit 8c0d80e0-8c0d81c0 -round=zero -speed */
#include "game/opening_setup.h"

extern char g_opening_human_setup_task_name[];
extern char g_opening_weapon_setup_task_name[];
extern char g_stage_light_sets[];
extern void opening_setup_human_task(void);
extern void opening_setup_weapon_task(void);
extern void stage_light_set(char *p);
extern void stage_light_update(char *p);

void opening_start_human_setup_task(int n)
{
    SceneState *s = &g_opening_state;
    SceneDef *d = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[s->next_slot]]];

    if (d->human_count > 0) {
        Task *t = task_create(0, 1, opening_setup_human_task, g_opening_human_setup_task_name);
        t->wait = n;
        t->state = 2;
    }
}

void opening_start_weapon_setup_task(void)
{
    Task *t = task_create(0, 1, opening_setup_weapon_task, g_opening_weapon_setup_task_name);
}

void opening_cue_set_light(void)
{
    SceneState *s = &g_opening_state;

    SceneDef *d = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[s->cur]]];
    char *p = (char *)&d->light_set;

    s->scene_lights[s->cur] = p;
    stage_light_set(p);
    stage_light_update(g_stage_light_sets);
}
