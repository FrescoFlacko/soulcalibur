/* @unit 8c0731c0-8c073200 -round=zero -speed */
/* Removes a stage object. */

extern int g_task_current, g_ground_view_matrix[], g_vec4_origin[];
extern void task_destroy(int, int);
extern void math_load_matrix_and_translate(int *, int *);
extern void text_reset(void);

void stage_object_remove(void)
{
    task_destroy(g_task_current, 0);
}

void stage_fire_cavern_boss_update(void)
{
    math_load_matrix_and_translate(g_ground_view_matrix, g_vec4_origin);
    text_reset();
}
