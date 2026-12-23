/* @unit 8c0758c0-8c075b40 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[64]; } Task;
typedef struct { char head[22], body[66]; } Block;
typedef struct { char unk_000[448]; char *from; Block to[3]; } Game;
typedef struct {
    int unk_00, unk_04; float unk_08, unk_0C; float a0, r0, a1, r1; int unk_20;
    char *from0; Block *to0; char *from1; Block *to1, *point;
} Sway;
typedef struct {
    int unk_00, unk_04;
    float power;
    int unk_0C[3];
    float height;
    int unk_1C[6];
    char part[12];
    Vec3 scale;                 /* 0x40 */
    int unk_4C[3];
    int flags;                  /* 0x58 */
    int unk_5C[5];
    Vec4 *frames;               /* 0x70 */
    float phase, rate, a, b;
    int flicker;                /* 0x84 */
    float time;
} Glow;
extern Game g_match;
extern Glow *g_task_current_work;
extern char k_task_name_lava_light_blur[];
extern Task *task_create(int, int, void (*)(void), char *);
extern void lava_light_blur_update(void);
extern int rand(void);
extern float math_sin_turns(float), rand_lfsr_unit(void), math_floor(float);
extern void render_unpack_uv16(Vec4 *, char *);

int lava_light_blur_create(int next)
{
    Sway *s = (Sway *)(task_create(0, 1, lava_light_blur_update, k_task_name_lava_light_blur) + 1);
    int from = (int)g_match.from;
    s->unk_00 = 0;
    s->unk_04 = 0;
    s->from0 = (char *)from + 110;
    s->to0 = &g_match.to[1];
    s->from1 = ((Block *)from)->body;
    s->to1 = &g_match.to[0];
    s->point = &g_match.to[2];
    return next;
}

/* A light that pulses on two waves and flickers when it is strong. */
void lava_fall_update(void)
{
    Glow *g = g_task_current_work;
    float a, b, rate;
    int n;
    if (g->power > 200.0f) {
        if (g->flicker) {
            a = g->time; a += (float)(rand() & 0x7fff) * 0.000009796441f;
            a -= math_floor(a);
            g->time = a;
            if (a < 0.5f) g->flags &= ~0x6000; else { g->flags = 0x2000 | g->flags; }
        } else {
            g->flags &= ~0x6000;
        }
    } else {
        g->flags |= 0x2000;
    }
    g->a += rand_lfsr_unit() * 0.0025f + 0.0005f;
    g->b -= rand_lfsr_unit() * 0.0015f + 0.001f;
    g->a -= math_floor(g->a);
    g->b -= math_floor(g->b);
    a = math_sin_turns(g->a);
    b = math_sin_turns(g->b);
    g->scale.x = a * 0.1f + 1.0f;
    g->scale.z = b * 0.1f + 1.0f;
    a += b;
    rate = a * 0.05f + 1.0f;
    a = g->phase;
    a += (g->rate + 0.33f * (rand_lfsr_unit() * g->rate)) * rate;
    n = (int)a;
    if (n >= 16) a -= 16.0f;
    g->phase = a;
    g->height = math_sin_turns(a * 0.015f) * 0.0064f + 0.0032f;
    render_unpack_uv16(&g->frames[(int)a], g->part);
}
