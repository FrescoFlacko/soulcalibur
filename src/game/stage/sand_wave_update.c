/* @unit 8c07cba0-8c07cdc0 -round=zero -speed */
/* A wave of sand that blows over the ground. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[32];
    Vec3 pos;
} Task;
typedef struct {
    char unk_00[27];
    unsigned char alpha;
    char unk_1C[20];
    Vec4 corner[4];
    int unk_70;
    int frame;
    Vec3 speed;
    int unk_84, unk_88;
    float time, step;
} Sheet;
extern Task *g_task_current;
extern Sheet *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_sin_turns(float);
extern void task_destroy(Task *, int);

#define SLOWING_FRAME 21
#define WAVE_FRAMES 32
#define ALPHA_SWAY 48.0f
#define ALPHA_MIDDLE 159.0f
#define ALPHA_LEAST 12.0f
#define FULL_ALPHA_F 255.0f
#define STEP_KEEP 0.98f
#define CORNER_COUNT 4

/* A drifting wave of sand: its corners move apart a little each frame. */
void sand_wave_update(void)
{
    float speed_y, y;
    long n, i;
    Sheet *sheet;
    Task *task;
    float dx, dy, dz, time, a, k;
    task = g_task_current;
    sheet = g_task_current_work;
    time = sheet->time + sheet->step;
    n = (int)time;
    if (SLOWING_FRAME < n)
        sheet->step *= STEP_KEEP;
    if (n >= WAVE_FRAMES) {
    last: /* SHC regalloc barrier */
        task_destroy(task, 0);
        return;
    }
    sheet->time = time;
    sheet->frame = n;
    a = math_sin_turns(0.03125f * time) * ALPHA_SWAY - (task->pos.z + 10.0f) * 8.0f + ALPHA_MIDDLE;
    if (a < ALPHA_LEAST)
        a = ALPHA_LEAST;
    else if (a > FULL_ALPHA_F)
        a = FULL_ALPHA_F;
    sheet->alpha = (int)a;
    dx = sheet->speed.x;
    speed_y = sheet->speed.y;
    y = speed_y;
    dy = y;
    dz = sheet->speed.z;
    for (i = 0; CORNER_COUNT > i; i++) {
        k = (float)(rand() & SC_RAND_MAX) * 3.0518507e-07f + 0.995f;
        sheet->corner[i].x += k * dx;
        sheet->corner[i].y += dy * k;
        sheet->corner[i].z += dz * k;
    }
    dx *= rand_lfsr_unit() * 0.06f + 0.95f;
    sheet->speed.x = dx;
    dz *= (rand_lfsr_unit() * 0.06f + 0.95f);
    sheet->speed.z = dz;
}
