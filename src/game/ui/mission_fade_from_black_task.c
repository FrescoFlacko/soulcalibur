/* @unit 8c059720-8c0597c0 -round=zero -speed */

typedef struct { char unk_00[18]; short timer; } Task;
typedef struct { float x0, y0, x1, y1, z; } Quad;
extern Task *g_task_current;
extern void task_destroy(Task *, int);
extern void render_fill_box(Quad *, unsigned, int);

/* Draws a black sheet over the screen that thins out as the task's timer runs down. */
void mission_fade_from_black_task(void)
{
    Quad q;
    unsigned color;
    int n = g_task_current->timer;
    if (n <= 0) {
        task_destroy(g_task_current, 0);
        return;
    }
    q.x0 = 0.0f;
    q.y0 = 0.0f;
    q.x1 = 640.0f;
    q.y1 = 480.0f;
    q.z = 590.0f;
    n >>= 1;
    if (n >= 255) color = 0xff000000;
    else color = n << 24;
    render_fill_box(&q, color, 2);
}
