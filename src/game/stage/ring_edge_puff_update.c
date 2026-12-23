/* @unit 8c088680-8c088780 -round=zero -speed */
#include "game/stage_task.h"
typedef struct {
    int unk_00;
    float unk_04;
    int unk_08[6];
    float width, height;
    int unk_28[4];
    short unk_38, frame;
    int unk_3C[6];
    unsigned char unk_54, unk_55, unk_56, alpha;
    int unk_58[3];
    float speed_x, speed_y, speed_z, frame_time;
    int unk_74;
    int unk_78[8];
    float unk_98;
} Effect;


extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void);
extern void task_destroy(Task *task, int mode);

void ring_edge_puff_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float frame;
    int count;

    frame = work->frame_time;
    frame -= 0.4f + rand_lfsr_unit() * 0.2f;
    count = frame;
    if (frame < 0) {
        task_destroy(task, 0);
        return;
    }
    work->frame_time = frame;
    work->frame = count;
    task->pos.x += work->speed_x;
    task->pos.y += work->speed_y;
    task->pos.z += work->speed_z;
    work->speed_x *= 1.05f;
    work->speed_z *= 1.05f;
    work->speed_y -= 0.0032666661f;
    work->width += 3.0f;
    work->height += 3.0f;
    work->alpha -= 10;
}
