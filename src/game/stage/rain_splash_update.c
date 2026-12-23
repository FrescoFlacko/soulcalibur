/* @unit 8c06b380-8c06b700 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[32]; Vec3 pos; } Task;
typedef struct { char unk_00[19]; unsigned char alpha; } Quad;
typedef struct {
    int unk_00; float rot_y, strength; char unk_0C[12]; unsigned char b, g, r, a; char unk_1C[12]; float sx, sy;
    char unk_30[10]; short frame; Quad *quad; char unk_40[80]; float time;
} Spark;
extern Task *g_task_current;
extern Spark *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_sin_turns(float);
extern void task_destroy(Task *, int);

/* A spark: falls away below the floor and sinks above it. */
void rain_splash_update(void)
{
    Task *t = g_task_current;
    Spark *s = g_task_current_work;
    float a, level;
    int n, v;
    Quad *q;
    a = s->time;
    a += (float)(rand() & 0x7fff) * 9.1555528e-06f + 0.6f;
    n = (int)a;
    if (n >= 9) {
        task_destroy(t, 0);
        return;
    }
    s->time = a;
    s->frame = n;
    level = s->strength;
    v = (int)(level * 255.0f + 80.0f);
    if (v > 155) v = 155;
    q = s->quad;
    q->alpha = v;
    if (t->pos.y < 0.0f) {
        t->pos.z -= (float)(rand() & 0x7fff) * 1.2207403e-06f + 0.03f;
        t->pos.x += math_sin_turns(rand_lfsr_unit()) * 0.005f;
        t->pos.y += math_sin_turns(rand_lfsr_unit()) * 0.005f;
    } else if (t->pos.y > 0.05f) {
        t->pos.y -= 0.01f;
    }
}

/* The same running backwards, growing and shrinking. */
void rain_body_splash_update(void)
{
    Task *t = g_task_current;
    Spark *s = g_task_current_work;
    float a;
    int n;
    a = s->time;
    a -= (float)(rand() & 0x7fff) * 9.1555528e-06f + 0.6f;
    n = (int)a;
    if (n < 0) {
        task_destroy(t, 0);
        return;
    }
    s->time = a;
    s->frame = n;
    s->sx = s->sy = math_sin_turns(a * 0.03125f) + 0.2f;
    if (t->pos.y > 0.05f) t->pos.y += math_sin_turns(a * 0.025f - 0.17f) * 0.02f - 0.005f;
}

/* A flash that brightens for half a wave. */
void rain_ripple_update(void)
{
    Task *t = g_task_current;
    Spark *s = g_task_current_work;
    float a;
    a = s->time;
    if (a < 0.25f) {
        a += rand_lfsr_unit() * 0.03f + 0.04f;
    } else {
        a += rand_lfsr_unit() * 0.008f + 0.004f;
        if (a > 0.5f) {
            task_destroy(t, 0);
            return;
        }
    }
    s->time = a;
    s->r = s->g = s->b = (int)(math_sin_turns(a) * 199.0f);
    s->rot_y -= (float)(rand() & 0x7fff) * 6.714072e-07f;
}
