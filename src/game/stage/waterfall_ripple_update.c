/* @unit 8c07a8e0-8c07aca0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    int unk_00[5];
    float lift;                         /* 0x14 */
    int unk_18[3];
    Vec4 *points;                       /* 0x24 */
    int unk_28[3];
    int part[2];                        /* 0x34 */
    float size, sx, sy, sz;             /* 0x3C */
    unsigned char red, green, blue, alpha;
    int unk_50[8];
    Vec4 home;                          /* 0x70 */
    Vec4 *frames;                       /* 0x80 */
    float time, rate, glow, wave, turn, grow, way;     /* 0x84 */
} Flame;
extern Task *g_task_current;
extern Flame *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void);
extern void render_unpack_uv16(Vec4 *frame, int *part);
extern float math_sin_turns(float), math_floor(float);

/* A ring of 8 points that waves up and down. */
void waterfall_ripple_shape_ring(Vec4 *p, float a, float phase)
{
    unsigned int i;
    float turn;
    float height = math_floor(a); a = 16.0f - height;

    turn = 0.0f;
    height = a * 0.02f + 0.01f;
    phase -= math_floor(phase);

    for (i = 0; i < 8; i++) {
        fsca((int)(65535.0f * turn), &p->x, &p->z);
        p->y = math_sin_turns(phase) * height;
        turn = turn + 0.125f;
        phase += 0.375f;
        p++;
    }
}

/* A flame's glow: it grows for 16 frames, then starts again, while it circles its lamp. */
void waterfall_ripple_update(void)
{
    Task *t = g_task_current;
    Flame *f = g_task_current_work;
    float time, wave, glow, turn, s, c;
    int n;

    wave = f->wave;
    wave += rand_lfsr_unit() * 0.05f + 0.05f;
    f->wave = wave;
    time = f->time;
    time += f->rate + rand_lfsr_unit() * 0.013f;
    n = (int)time;
    if (n >= 16) {
        time -= 16.0f;
        n = 0;
        f->sx = 0.35f;
        f->sz = 0.35f;
        f->glow = 0.0f;
        f->rate = 0.283f;
        f->grow = 0.17f;
    } else {
        float grow = f->grow, rate;
        f->sx += grow;
        f->sz += grow;
        grow -= (rand() & 0x7fff) * 0.000000091555521f;
        f->grow = grow;
        rate = f->rate;
        rate -= 0.0025f;
        if (0.07f > rate) rate = 0.07f;
        f->rate = rate;
    }
    f->time = time;
    render_unpack_uv16(&f->frames[n], f->part);
    waterfall_ripple_shape_ring(f->points + 1, time, f->wave);
    glow = f->glow;
    if (glow < 0.25f) {
        glow += -(rand_lfsr_unit() * 0.05f) + 0.0675f;
    } else {
        glow += 0.0045f;
        if (glow > 0.4f) glow = 0.4f;
    }
    f->glow = glow;
    glow = math_sin_turns(glow) * 255.0f;
    if (glow > 220.0f) glow = 220.0f;
    f->blue = f->green = f->red = (int)glow;
    f->lift += (rand_lfsr_unit() * 0.001f + 0.003f) * f->way;
    turn = f->turn;
    turn -= f->way * 0.0019f;
    f->turn = turn;
    fsca((int)(65535.0f * turn), &s, &c);
    t->pos.x = f->home.x + s * 0.2f;
    t->pos.z = f->home.z + c * 0.2f;
    t->pos.y = f->home.y + math_sin_turns(turn * 0.853f) * 0.07f;
}
