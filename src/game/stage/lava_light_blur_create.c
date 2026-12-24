/* @unit 8c0758c0-8c075b40 -round=zero -speed */
/* Creates the light over the lava, and moves the falling lava. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[64];
} Task;
typedef struct {
    char head[22], body[66];
} Block;
typedef struct {
    char unk_000[448];
    char *from;
    Block to[3];
} Game;
typedef struct {
    int unk_00, unk_04;
    float unk_08, unk_0C;
    float a0, r0, a1, r1;
    int unk_20;
    char *from0;
    Block *to0;
    char *from1;
    Block *to1, *point;
} Sway;
typedef struct {
    int unk_00, unk_04;
    float power;
    int unk_0C[3];
    float height;
    int unk_1C[6];
    char part[12];
    Vec3 scale; /* 0x40 */
    int unk_4C[3];
    int flags; /* 0x58 */
    int unk_5C[5];
    Vec4 *frames; /* 0x70 */
    float phase, rate, a, b;
    int flicker; /* 0x84 */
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
    Sway *sway = (Sway *)(task_create(SC_TASK_KIND_NO_DRAW, 1, lava_light_blur_update,
                                      k_task_name_lava_light_blur) +
                          1);
    int from = (int)g_match.from;
    sway->unk_00 = 0;
    sway->unk_04 = 0;
    sway->from0 = (char *)from + 110;
    sway->to0 = &g_match.to[1];
    sway->from1 = ((Block *)from)->body;
    sway->to1 = &g_match.to[0];
    sway->point = &g_match.to[2];
    return next;
}

#define FLIP_BITS 0x6000
#define FLIP_BIT 0x2000
#define LAVA_FRAMES 16
#define LAVA_FRAMES_F 16.0f
#define SCALE_SWAY 0.1f
#define RATE_SWAY 0.05f
#define RATE_NOISE 0.33f
#define POWER_LIMIT 200.0f
#define HEIGHT_WAVE_RATE 0.015f
#define HEIGHT_SWAY 0.0064f
#define HEIGHT_MIDDLE 0.0032f

/* A light that pulses on two waves and flickers when it is strong. */
void lava_fall_update(void)
{
    Glow *glow = g_task_current_work;
    float a, sine, rate;
    int n;
    if (glow->power > POWER_LIMIT) {
        if (glow->flicker) {
            a = glow->time;
            a += (float)(rand() & SC_RAND_MAX) * 0.000009796441f;
            a -= math_floor(a);
            glow->time = a;
            if (a < 0.5f)
                glow->flags &= ~FLIP_BITS;
            else {
                glow->flags = FLIP_BIT | glow->flags;
            }
        } else {
            glow->flags &= ~FLIP_BITS;
        }
    } else {
        glow->flags |= FLIP_BIT;
    }
    glow->a += rand_lfsr_unit() * 0.0025f + 0.0005f;
    glow->b -= rand_lfsr_unit() * 0.0015f + 0.001f;
    glow->a -= math_floor(glow->a);
    glow->b -= math_floor(glow->b);
    a = math_sin_turns(glow->a);
    sine = math_sin_turns(glow->b);
    glow->scale.x = a * SCALE_SWAY + 1.0f;
    glow->scale.z = sine * SCALE_SWAY + 1.0f;
    a += sine;
    rate = a * RATE_SWAY + 1.0f;
    a = glow->phase;
    a += (glow->rate + RATE_NOISE * (rand_lfsr_unit() * glow->rate)) * rate;
    n = (int)a;
    if (n >= LAVA_FRAMES)
        a -= LAVA_FRAMES_F;
    glow->phase = a;
    glow->height = math_sin_turns(a * HEIGHT_WAVE_RATE) * HEIGHT_SWAY + HEIGHT_MIDDLE;
    render_unpack_uv16(&glow->frames[(int)a], glow->part);
}
