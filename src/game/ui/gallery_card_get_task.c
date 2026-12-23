/* @unit 8c053c60-8c053e00 @fill NOP -round=zero -speed */

typedef struct { char unk_00[32]; float x, y; char unk_28[16]; int state; } Task;
typedef struct { int unk_00; float x, y; int glyph, hide; } Mark;
typedef struct { char unk_000000[0x602220]; int notice_active; } Work;
extern Task *g_task_current;
extern Mark *g_task_current_work;
extern int g_mode_work;
extern Work *g_work_ram;
extern void task_destroy(Task *, int);
extern void gallery_draw_card_thumbnail(int, int, int, int, float, float);

/* Flies a mark to the middle of the screen at double size, holds it and flies it to its place. */
void gallery_card_get_task(void)
{
    Task *t = g_task_current;
    Mark *m = g_task_current_work;
    float y, size, x;
    int n;
    if (g_mode_work == 2) {
        n = t->state++;
        if (n < 15) {
            x = 288.0f;
            if (0) size = 0.0666666627f; /* SHC regalloc barrier */
            x = t->x + (x - t->x) * (float)n / 15.0f;
            y = 216.0f;
            y = t->y + (y - t->y) * (float)n / 15.0f;
            size = 1.0f + (float)n * 0.0666666627f;
        } else if (n < 30) {
            x = 288.0f;
            y = 216.0f;
            size = 2.0f;
        } else if (n < 45) {
            x = 288.0f;
            if (g_work_ram->notice_active) n = --t->state;
            n -= 30;
            y = 216.0f;
            x += (m->x - x) * (float)n / 15.0f;
            y += (m->y - y) * (float)n / 15.0f;
            size = 2.0f - (float)n * 0.0666666627f;
        } else {
            task_destroy(t, 0);
            return;
        }
    } else {
        task_destroy(t, 0);
        return;
    }
    gallery_draw_card_thumbnail((int)x, (int)y, m->glyph, 255, 1100.0f, size);
    if (!m->hide) gallery_draw_card_thumbnail((int)m->x, (int)m->y, -1, 128, 300.0f, 1.0f);
}
