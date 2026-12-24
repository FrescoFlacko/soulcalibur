/* @unit 8c089c20-8c089c60 -round=zero -speed */
/* Parent task of a group of candles. */

extern void math_load_matrix_and_translate(void *work, void *data);
extern char g_ground_view_matrix[], g_vec4_origin[];

void candle_group_task(void)
{
    math_load_matrix_and_translate(g_ground_view_matrix, g_vec4_origin);
}
