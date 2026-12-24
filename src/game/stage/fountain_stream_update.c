/* @unit 8c080340-8c0804e0 -round=zero -speed */
/* The streams of water of the fountains. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    int unk_000[2];
    float depth; /* 0x08 */
    int unk_00C[4];
    int *ta; /* 0x1C */
    int unk_020;
    Vec4 *points; /* 0x24 */
    int unk_028[3];
    int uv[2]; /* 0x34 */
    float size; /* 0x3C */
    int unk_040[4];
    Vec4 *frames; /* 0x50 */
    float frame, rate;
    int unk_05C;
    float scale; /* 0x60 */
    int sways;
    float phase;
} Effect;

extern Effect *g_task_current_work;
extern float g_stage_effect_depth;
extern Vec4 g_fountain_lower_stream_sway_points[];
extern float rand_lfsr_unit(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern void render_unpack_uv16(Vec4 *frame, int *uv);

#define DEPTH_LIMIT 14.0f

/* A stream of water with 16 pictures; when it sways, its middle row of points moves in circles. */
void fountain_stream_update(void)
{
    Effect *work = g_task_current_work;
    float a = work->frame;
    float b;
    int *ta;
    a += work->rate + 0.03f * rand_lfsr_unit();
    if ((int)a >= 16)
        a -= 16.0f;
    work->frame = a;
    render_unpack_uv16(&work->frames[(int)a], work->uv);
    work->size = g_stage_effect_depth * work->scale;
    if (work->depth < DEPTH_LIMIT) {
        ta = work->ta;
        ta[2] |= 0x2000;
    } else {
        ta = work->ta;
        ta[2] &= ~0x6000;
    }
    if (work->sways) {
        int i;
        Vec4 *to, *from;
        float sine, cosine;
        a = work->phase;
        a += rand_lfsr_unit() * 0.05f + 0.05f;
        a -= math_floor(a);
        work->phase = a;
        to = work->points + 5;
        from = g_fountain_lower_stream_sway_points;
        b = 0.5f * work->frame + a;
        for (i = 5; i; i--) {
            to->y = math_sin_turns(a) * 0.027f + from->y;
            fsca((int)(b * SC_ANGLE_UNITS_MAX), &sine, &cosine);
            to->x = sine * 0.027f + from->x;
            to->z = from->z + cosine * 0.027f;
            to = to + 1;
            from++;
            a += 0.2f;
            b += 0.2f;
        }
    }
}
