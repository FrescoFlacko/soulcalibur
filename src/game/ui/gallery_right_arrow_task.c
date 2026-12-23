/* @unit 8c053ac0-8c053c60 @data 8c1247fc-8c124838 @fill NOP -round=zero -speed */

typedef struct { char unk_00[56]; int time; } Task;
typedef struct { float x, y, z, w; } Point;
typedef struct { int state; char unk_04[88]; int top, row_count; } Scene;
typedef struct { char unk_000000[0x602e04]; int at, unk_602E08, count; } Stage;
extern Task *g_task_current;
extern Scene g_mode_work;
extern Stage *g_work_ram;
extern void task_destroy(Task *, int);
extern void render_fill_polygon(int, Point *, unsigned *, int, unsigned);

/* Moves the other arrow while it fades out, unless there is nowhere further to go. */
void gallery_right_arrow_task(void)
{
    Task *t = g_task_current;
    Point pts[3] = {
        { 590.0f, 240.0f, 500.0f, 0.0f },
        { 560.0f, 220.0f, 500.0f, 0.0f },
        { 560.0f, 260.0f, 500.0f, 0.0f }
    };
    unsigned col[3] = { 0xe80000, 0xe80000, 0xe80000 };
    int n;
    n = t->time++;
    if (n >= 50) {
        task_destroy(t, 0);
    } else {
        pts[0].x += n;
        pts[1].x += n;
        pts[2].x += n;
        pts[0].z -= n;
        pts[1].z -= n;
        pts[2].z -= n;
        col[0] |= (255 - n * 255 / 50) << 24;
        col[1] |= (255 - n * 255 / 50) << 24;
        col[2] |= (255 - n * 255 / 50) << 24;
        if ((g_mode_work.state == 1 && g_mode_work.top + 5 < g_mode_work.row_count)
            || (g_mode_work.state == 6 && g_work_ram->at < g_work_ram->count - 1))
            render_fill_polygon(3, pts, col, 2, 0x94000000);
    }
}
