/* @unit 8c06b380-8c06b700 -round=zero -speed */
/* The splashes and ripples of the rain. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[32];
    Vec3 pos;
} Task;
typedef struct {
    char unk_00[19];
    unsigned char alpha;
} Quad;
typedef struct {
    int unk_00;
    float rot_y, strength;
    char unk_0C[12];
    unsigned char b, g, r, a;
    char unk_1C[12];
    float sx, sy;
    char unk_30[10];
    short frame;
    Quad *quad;
    char unk_40[80];
    float time;
} Spark;
extern Task *g_task_current;
extern Spark *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_sin_turns(float);
extern void task_destroy(Task *, int);

#define SPLASH_FRAMES 9
#define SPLASH_ALPHA 255.0f
#define SPLASH_ALPHA_LEAST 80.0f
#define SPLASH_ALPHA_MOST 155
#define SHINE 199.0f
#define POS_Z_STEP_RANGE 1.2207403e-06f
#define POS_Z_STEP_LEAST 0.03f
#define POS_X_STEP_RANGE 0.005f
#define POS_Y_STEP_RANGE 0.005f
#define POS_Y_LIMIT 0.05f
#define POS_Y_STEP 0.01f

/* A spark: falls away below the floor and sinks above it. */
void rain_splash_update(void)
{
    Task *task = g_task_current;
    Spark *spark = g_task_current_work;
    float a, level;
    int n, v;
    Quad *q;
    a = spark->time;
    a += (float)(rand() & SC_RAND_MAX) * 9.1555528e-06f + 0.6f;
    n = (int)a;
    if (n >= SPLASH_FRAMES) {
        task_destroy(task, 0);
        return;
    }
    spark->time = a;
    spark->frame = n;
    level = spark->strength;
    v = (int)(level * SPLASH_ALPHA + SPLASH_ALPHA_LEAST);
    if (v > SPLASH_ALPHA_MOST)
        v = SPLASH_ALPHA_MOST;
    q = spark->quad;
    q->alpha = v;
    if (task->pos.y < 0.0f) {
        task->pos.z -= (float)(rand() & SC_RAND_MAX) * POS_Z_STEP_RANGE + POS_Z_STEP_LEAST;
        task->pos.x += math_sin_turns(rand_lfsr_unit()) * POS_X_STEP_RANGE;
        task->pos.y += math_sin_turns(rand_lfsr_unit()) * POS_Y_STEP_RANGE;
    } else if (task->pos.y > POS_Y_LIMIT) {
        task->pos.y -= POS_Y_STEP;
    }
}

#define WIDTH_WAVE_RATE 0.03125f
#define WIDTH_MIDDLE 0.2f
#define POS_Y_WAVE_RATE 0.025f
#define POS_Y_STEP_SWAY 0.02f

/* The same running backwards, growing and shrinking. */
void rain_body_splash_update(void)
{
    Task *task = g_task_current;
    Spark *spark = g_task_current_work;
    float a;
    int n;
    a = spark->time;
    a -= (float)(rand() & SC_RAND_MAX) * 9.1555528e-06f + 0.6f;
    n = (int)a;
    if (n < 0) {
        task_destroy(task, 0);
        return;
    }
    spark->time = a;
    spark->frame = n;
    spark->sx = spark->sy = math_sin_turns(a * WIDTH_WAVE_RATE) + WIDTH_MIDDLE;
    if (task->pos.y > POS_Y_LIMIT)
        task->pos.y += math_sin_turns(a * POS_Y_WAVE_RATE - 0.17f) * POS_Y_STEP_SWAY - 0.005f;
}

#define ROT_Y_STEP_RANGE 6.714072e-07f

/* A flash that brightens for half a wave. */
void rain_ripple_update(void)
{
    Task *task = g_task_current;
    Spark *spark = g_task_current_work;
    float a;
    a = spark->time;
    if (a < 0.25f) {
        a += rand_lfsr_unit() * 0.03f + 0.04f;
    } else {
        a += rand_lfsr_unit() * 0.008f + 0.004f;
        if (a > 0.5f) {
            task_destroy(task, 0);
            return;
        }
    }
    spark->time = a;
    spark->r = spark->g = spark->b = (int)(math_sin_turns(a) * SHINE);
    spark->rot_y -= (float)(rand() & SC_RAND_MAX) * ROT_Y_STEP_RANGE;
}
