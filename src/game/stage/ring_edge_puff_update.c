/* @unit 8c088680-8c088780 -round=zero -speed */
/* Runs the puff at the ring's edge. */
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

#define FRAME_STEP_LEAST 0.4f
#define FRAME_STEP_RANGE 0.2f
#define SPEED_X_GROWTH 1.05f
#define SPEED_Z_GROWTH 1.05f
#define SPEED_Y_STEP 0.0032666661f
#define WIDTH_STEP 3.0f
#define HEIGHT_STEP 3.0f
#define ALPHA_STEP 10

void ring_edge_puff_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float frame;
    int count;

    frame = work->frame_time;
    frame -= FRAME_STEP_LEAST + rand_lfsr_unit() * FRAME_STEP_RANGE;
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
    work->speed_x *= SPEED_X_GROWTH;
    work->speed_z *= SPEED_Z_GROWTH;
    work->speed_y -= SPEED_Y_STEP;
    work->width += WIDTH_STEP;
    work->height += HEIGHT_STEP;
    work->alpha -= ALPHA_STEP;
}
