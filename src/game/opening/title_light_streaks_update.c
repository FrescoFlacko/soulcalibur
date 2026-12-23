/* @unit 8c093d00-8c094140 -round=zero -speed */
#include "game/stage_task.h"

typedef struct { float x, y, z, w; } Vec4;
typedef union {
    unsigned int value;
    struct { unsigned char blue, green, red, alpha; } part;
} Colour;

typedef struct {
    Vec4 from;
    Vec4 to;                        /* 0x10 */
    Colour colour;                  /* 0x20 */
    float phase;                    /* 0x24 */
} Trail;

extern Task *g_task_current;
typedef struct { Trail trail[4]; } Trails;
extern Trails *g_task_current_work;
extern int g_task_paused;
extern void task_destroy(Task *task, int arg);
extern float math_sin_turns(float turns);
extern void render_line_gradient(Vec4 *a, Vec4 *b, unsigned int colour_a, unsigned int colour_b, int flags, int texture);

void title_light_streaks_update(void)
{
    Task *task = g_task_current;
    Trails *work = g_task_current_work;
    Trail *trail = work->trail;
    int drawn = 0;
    int texture = task->frames;
    int i;

    for (i = 0; i < 4; i++, trail++) {
        Vec4 world[3];
        Vec4 view[3];
        Colour colour;
        Vec4 *in = world;
        Vec4 *out = view;
        Vec4 *p, *q;
        float t = trail->phase;
        float s, w, alpha;
        int j;

        if (!g_task_paused) {
            if (t < 0.25f)
                t += 1.0f / 72.0f;
            else
                t += 1.0f / 96.0f;
            trail->phase = t;
        }
        in[2] = trail->to;
        in[0].w = 1.0f;
        in[1].w = 1.0f;
        if (t < 0.25f) {
            in[0] = trail->from;
            s = t * 8.0f;
            if (s > 0.25f)
                s = 0.25f;
            alpha = math_sin_turns(s);
            t = math_sin_turns(t) * 0.99f;
            trail->colour.part.alpha = alpha * 200.0f;
        } else if (t < 0.5f) {
            s = math_sin_turns(t);
            trail->colour.part.alpha = s * 200.0f;
            s += 0.08f;
            if (s > 1.0f)
                s = 1.0f;
            if (0) /* SHC regalloc barrier */
                s = 0.5f;
            in[0].x = trail->to.x - (trail->to.x - trail->from.x) * s;
            in[0].y = trail->to.y - (trail->to.y - trail->from.y) * s;
            in[0].z = trail->to.z - (trail->to.z - trail->from.z) * s;
            t = (math_sin_turns(t + 0.5f) + 1.0f) * 0.01f + 0.99f;
        }
        if (trail->phase >= 0.5f)
            continue;
        colour.value = 0;
        in[1].x = in[0].x + (in[2].x - in[0].x) * t;
        in[1].y = in[0].y + (in[2].y - in[0].y) * t;
        in[1].z = in[0].z + (in[2].z - in[0].z) * t;
        ftrv((float *)&in[0], (float *)&out[0]);
        ftrv((float *)&in[1], (float *)&out[1]);
        if (out[0].z > 0.0f && out[1].z > 0.0f) {
            colour.value = 0;
draw:
            ftrv((float *)&in[2], (float *)&out[2]);
            for (p = out, j = 0; j < 3; j++, p++) {
                w = 1.0f / p->z;
                p->x = p->x * w + 320.0f;
                p->y = p->y * w + 240.0f;
                p->z = w * 0.1f;
            }
            render_line_gradient(&out[0], &out[1], colour.value, trail->colour.value, 0x84000000, texture);
            render_line_gradient(&out[1], &out[2], trail->colour.value, 0, 0x84000000, texture);
        } else if (out[1].z > 0.1f) {
            p = &out[1];
            w = p->z - out[0].z;
            s = (p->z - 0.1f) / w;
            if (0) /* SHC regalloc barrier */
                s = w;
            in[0].x = in[1].x + (in[0].x - in[1].x) * s;
            in[0].y = in[1].y + (in[0].y - in[1].y) * s;
            in[0].z = in[1].z + (in[0].z - in[1].z) * s;
            ftrv((float *)&in[0], (float *)&out[0]);
            colour.value = trail->colour.value;
            colour.part.alpha = colour.part.alpha * s;
            goto draw;
        } else {
            ftrv((float *)&in[2], (float *)&out[2]);
            q = &out[2];
            w = q->z - out[1].z;
            s = (q->z - 0.1f) / w;
            out[1].z = 0.1f;
            out[1].x = q->x + (out[1].x - q->x) * s;
            out[1].y = q->y + (out[1].y - q->y) * s;
            colour.value = trail->colour.value;
            colour.part.alpha = colour.part.alpha * (1.0f - s);
            p = &out[1];
            for (j = 0; j < 2; j++, p++) {
                w = 1.0f / p->z;
                p->x = p->x * w + 320.0f;
                p->y = p->y * w + 240.0f;
                p->z = w * 0.1f;
            }
            render_line_gradient(&out[1], &out[2], colour.value, 0, 0x84000000, texture);
        }
        drawn++;
    }
    if (!drawn)
        task_destroy(task, 0);
}
