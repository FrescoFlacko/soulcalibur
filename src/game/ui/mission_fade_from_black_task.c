/* @unit 8c059720-8c0597c0 -round=zero -speed */
/* Mission mode: the fade at the start of the map. */
#include "game/sc_ui_defs.h"

typedef struct {
    char unk_00[18];
    short timer;
} Task;
typedef struct {
    float x0, y0, x1, y1, z;
} Quad;
extern Task *g_task_current;
extern void task_destroy(Task *, int);
extern void render_fill_box(Quad *, unsigned, int);

/* Draws a black sheet over the screen that thins out as the task's timer runs down. */
void mission_fade_from_black_task(void)
{
    Quad quad;
    unsigned color;
    int level = g_task_current->timer;
    if (level <= 0) {
        task_destroy(g_task_current, SC_TASK_END);
        return;
    }
    quad.x0 = 0.0f;
    quad.y0 = 0.0f;
    quad.x1 = SC_SCREEN_WIDTH_F;
    quad.y1 = SC_SCREEN_HEIGHT_F;
    quad.z = 590.0f;
    level >>= 1;
    if (level >= SC_COLOR_MAX)
        color = SC_COLOR_BLACK;
    else
        color = level << 24;
    render_fill_box(&quad, color, SC_LIST_TRANSLUCENT);
}
