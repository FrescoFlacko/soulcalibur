/* @unit 8c074d20-8c074fe0 -round=zero -speed */
/* A lava bubble and a lava burst. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    char unk_14[12];
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
    char work[188];
    int index;
} Task;
typedef struct {
    char unk_00[32];
    float u, v, sx, sy;
    char unk_30[10];
    short frame;
    char unk_3C[40];
    float *ground, time, rate, sway;
} Leaf;
typedef struct {
    char unk_00[32];
    float u, v, sx, sy;
    char unk_30[10];
    short frame;
    char unk_3C[8];
    float *ground, time, rate;
} Splash;
extern Task *g_task_current;
extern void *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_get_last_cos(void),
    math_hypot_2d(float, float);
extern void task_destroy(Task *, int);

#define BURST_FRAMES 32
#define SPLASH_FRAMES 45
#define GROUND_SLOPE 0.04f
#define SPIN_STEP 0.005f
#define FALL_SHARE 0.04f
#define SIDE_SHARE 0.025f
#define SPLASH_LAST_FRAME 31.499999f
#define SPLASH_RATE_KEEP 0.98f
#define SPLASH_GROWTH 1.005f
#define WIDTH_RANGE 1.2207403e-06f
#define WIDTH_LEAST 0.98f
#define HEIGHT_RANGE 1.2207403e-06f
#define HEIGHT_LEAST 0.98f

/* A small bubble that drifts on the lava; every other one goes the other way. */
void lava_small_bubble_update(void)
{
    register Task *task = g_task_current;
    register Leaf *leaf = g_task_current_work;
    float a, b, sine, c;
    int n, odd;
    task->y = *leaf->ground - math_hypot_2d(task->x, task->z) * GROUND_SLOPE + -0.8f;
    a = leaf->time;
    a += leaf->rate + rand_lfsr_unit() * 0.05f;
    n = (int)a;
    if (n >= BURST_FRAMES) {
        task_destroy(task, 0);
        return;
    }
    leaf->frame = n;
    leaf->time = a;
    leaf->sx = (float)(rand() & SC_RAND_MAX) * WIDTH_RANGE + WIDTH_LEAST;
    leaf->sy = (float)(rand() & SC_RAND_MAX) * HEIGHT_RANGE + HEIGHT_LEAST;
    b = leaf->sway;
    odd = task->index & 1;
    if (odd)
        b += SPIN_STEP;
    else
        b -= SPIN_STEP;
    leaf->sway = b;
    sine = math_sin_turns(b);
    c = math_get_last_cos();
    if (odd)
        task->y -= sine * FALL_SHARE;
    else
        task->y -= c * FALL_SHARE;
    task->x += sine * SIDE_SHARE;
    task->z += c * SIDE_SHARE;
}

/* A burst on the lava, which slows down and spreads towards its end. */
void lava_burst_update(void)
{
    Task *task = g_task_current;
    Splash *p = g_task_current_work;
    float a;
    int n;
    task->y = *p->ground - math_hypot_2d(task->x, task->z) * GROUND_SLOPE;
    a = p->time;
    a += p->rate + rand_lfsr_unit() * 0.05f;
    if (a > SPLASH_LAST_FRAME) {
        p->rate *= SPLASH_RATE_KEEP;
        p->u *= SPLASH_GROWTH;
        p->v *= SPLASH_GROWTH;
    }
    n = (int)a;
    if (n >= SPLASH_FRAMES) {
        task_destroy(task, 0);
        return;
    }
    p->frame = n;
    p->time = a;
    p->sx = (float)(rand() & SC_RAND_MAX) * WIDTH_RANGE + WIDTH_LEAST;
    p->sy = (float)(rand() & SC_RAND_MAX) * HEIGHT_RANGE + HEIGHT_LEAST;
}
