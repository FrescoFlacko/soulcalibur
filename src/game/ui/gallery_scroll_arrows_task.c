/* @unit 8c0538c0-8c053ac0 @data 8c1247c0-8c1247fc @fill NOP -round=zero -speed */
/* Art gallery: the arrows at both sides of the card view. */
#include "game/sc_ui_defs.h"

typedef struct {
    char unk_00[56];
    int state;
} Task;
typedef struct {
    float x, y, z, w;
} Point;
typedef struct {
    Point p[3];
} Points;
typedef struct {
    unsigned c[3];
} Colors;
typedef struct {
    int mode;
    char unk_04[88];
    int top;
} State;
extern Task *g_task_current;
extern State g_mode_work;
extern unsigned g_system_tick;
typedef struct {
    char unk_000000[0x602e04];
    int at;
} Work;
extern Work *g_work_ram;
extern char k_task_name_gallery_right_arrow[], k_task_name_gallery_left_arrow[];
extern void task_destroy(Task *, int);
extern void task_create(int, int, void (*)(void), void *);
extern void gallery_right_arrow_task(void);
extern void render_fill_polygon(int, Point *, unsigned *, int, unsigned);
void gallery_left_arrow_task(void);

/* Starts a pair of arrows every 16 frames. */
void gallery_scroll_arrows_task(void)
{
    Task *task = g_task_current;
    int mode = g_mode_work.mode;
    if (mode != 1 && mode != 6) {
        task_destroy(task, SC_TASK_END_TREE);
        return;
    }
    if (!(g_system_tick & 15)) {
        task_create(SC_TASK_KIND_SELF_DRAWN, 1, gallery_right_arrow_task,
                    k_task_name_gallery_right_arrow);
        task_create(SC_TASK_KIND_SELF_DRAWN, 1, gallery_left_arrow_task,
                    k_task_name_gallery_left_arrow);
    }
}

/* Moves an arrow while it fades out over 50 frames. */
void gallery_left_arrow_task(void)
{
    Task *task = g_task_current;
    Point points[3] = {{50.0f, 240.0f, 500.0f, 0.0f},
                       {80.0f, 220.0f, 500.0f, 0.0f},
                       {80.0f, 260.0f, 500.0f, 0.0f}};
    unsigned colors[3] = {0xe80000, 0xe80000, 0xe80000};
    int time;
    time = task->state++;
    if (time >= 50) {
        task_destroy(task, SC_TASK_END);
    } else {
        points[0].x -= time;
        points[1].x -= time;
        points[2].x -= time;
        points[0].z -= time;
        points[1].z -= time;
        points[2].z -= time;
        colors[0] |= (255 - time * 255 / 50) << 24;
        colors[1] |= (255 - time * 255 / 50) << 24;
        colors[2] |= (255 - time * 255 / 50) << 24;
        if ((g_mode_work.mode == 1 && g_mode_work.top > 0) ||
            (g_mode_work.mode == 6 && g_work_ram->at > 0))
            render_fill_polygon(3, points, colors, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
    }
}
