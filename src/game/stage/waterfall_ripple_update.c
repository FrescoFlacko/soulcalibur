/* @unit 8c07a8e0-8c07aca0 -round=zero -speed */
/* A ripple under a waterfall. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    int unk_00[5];
    float lift; /* 0x14 */
    int unk_18[3];
    Vec4 *points; /* 0x24 */
    int unk_28[3];
    int part[2]; /* 0x34 */
    float size, sx, sy, sz; /* 0x3C */
    unsigned char red, green, blue, alpha;
    int unk_50[8];
    Vec4 home; /* 0x70 */
    Vec4 *frames; /* 0x80 */
    float time, rate, glow, wave, turn, grow, way; /* 0x84 */
} Flame;
extern Task *g_task_current;
extern Flame *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void);
extern void render_unpack_uv16(Vec4 *frame, int *part);
extern float math_sin_turns(float), math_floor(float);

#define RIPPLE_FRAMES 16
#define RIPPLE_FRAMES_F 16.0f
#define RIPPLE_POINTS 8
#define RIPPLE_RATE 0.283f
#define SLOWEST_RATE 0.07f
#define RATE_STEP 0.0025f
#define GLOW_PHASE_MOST 0.4f
#define GLOW_MOST 220.0f
#define CIRCLE 0.2f
#define HEIGHT_OFFSET 0.01f
#define TURN_OFFSET 0.125f
#define PHASE_STEP 0.375f

/* A ring of 8 points that waves up and down. */
void waterfall_ripple_shape_ring(Vec4 *p, float a, float phase)
{
    unsigned int i;
    float turn;
    float height = math_floor(a);
    a = RIPPLE_FRAMES_F - height;

    turn = 0.0f;
    height = a * 0.02f + HEIGHT_OFFSET;
    phase -= math_floor(phase);

    for (i = 0; i < RIPPLE_POINTS; i++) {
        fsca((int)(SC_ANGLE_UNITS_MAX * turn), &p->x, &p->z);
        p->y = math_sin_turns(phase) * height;
        turn = turn + TURN_OFFSET;
        phase += PHASE_STEP;
        p++;
    }
}

#define WAVE_STEP_RANGE 0.05f
#define WAVE_STEP_LEAST 0.05f
#define TIME_STEP_RANGE 0.013f
#define TIME_WRAP 16.0f
#define WIDTH 0.35f
#define GROW 0.17f
#define GROW_STEP_RANGE 0.000000091555521f
#define GLOW_LEAST 0.25f
#define GLOW_STEP_RANGE 0.05f
#define GLOW_STEP_LEAST 0.0675f
#define GLOW_STEP 0.0045f
#define GLOW_SWAY 255.0f
#define LIFT_STEP_RANGE 0.001f
#define LIFT_STEP_LEAST 0.003f
#define TURN_STEP_SCALE 0.0019f
#define POS_Y_WAVE_RATE 0.853f
#define POS_Y_SWAY 0.07f

/* A ripple under a waterfall: it grows for 16 frames, then starts again, while it circles its place. */
void waterfall_ripple_update(void)
{
    Task *task = g_task_current;
    Flame *f = g_task_current_work;
    float time, wave, glow, turn, sine, cosine;
    int n;

    wave = f->wave;
    wave += rand_lfsr_unit() * WAVE_STEP_RANGE + WAVE_STEP_LEAST;
    f->wave = wave;
    time = f->time;
    time += f->rate + rand_lfsr_unit() * TIME_STEP_RANGE;
    n = (int)time;
    if (n >= RIPPLE_FRAMES) {
        time -= TIME_WRAP;
        n = 0;
        f->sx = WIDTH;
        f->sz = 0.35f;
        f->glow = 0.0f;
        f->rate = RIPPLE_RATE;
        f->grow = GROW;
    } else {
        float grow = f->grow, rate;
        f->sx += grow;
        f->sz += grow;
        grow -= (rand() & SC_RAND_MAX) * GROW_STEP_RANGE;
        f->grow = grow;
        rate = f->rate;
        rate -= RATE_STEP;
        if (SLOWEST_RATE > rate)
            rate = SLOWEST_RATE;
        f->rate = rate;
    }
    f->time = time;
    render_unpack_uv16(&f->frames[n], f->part);
    waterfall_ripple_shape_ring(f->points + 1, time, f->wave);
    glow = f->glow;
    if (glow < GLOW_LEAST) {
        glow += -(rand_lfsr_unit() * GLOW_STEP_RANGE) + GLOW_STEP_LEAST;
    } else {
        glow += GLOW_STEP;
        if (glow > GLOW_PHASE_MOST)
            glow = GLOW_PHASE_MOST;
    }
    f->glow = glow;
    glow = math_sin_turns(glow) * GLOW_SWAY;
    if (glow > GLOW_MOST)
        glow = GLOW_MOST;
    f->blue = f->green = f->red = (int)glow;
    f->lift += (rand_lfsr_unit() * LIFT_STEP_RANGE + LIFT_STEP_LEAST) * f->way;
    turn = f->turn;
    turn -= f->way * TURN_STEP_SCALE;
    f->turn = turn;
    fsca((int)(SC_ANGLE_UNITS_MAX * turn), &sine, &cosine);
    task->pos.x = f->home.x + sine * CIRCLE;
    task->pos.z = f->home.z + cosine * CIRCLE;
    task->pos.y = f->home.y + math_sin_turns(turn * POS_Y_WAVE_RATE) * POS_Y_SWAY;
}
