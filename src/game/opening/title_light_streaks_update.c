/* @unit 8c093d00-8c094140 -round=zero -speed */
/* Title: moves and draws four streaks of light, cut at the near plane. */
#include "game/stage_task.h"
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;
typedef union {
    unsigned int value;
    struct {
        unsigned char blue, green, red, alpha;
    } part;
} Colour;

typedef struct {
    Vec4 from;
    Vec4 to; /* 0x10 */
    Colour colour; /* 0x20 */
    float phase; /* 0x24 */
} Trail;

extern Task *g_task_current;
typedef struct {
    Trail trail[4];
} Trails;
extern Trails *g_task_current_work;
extern int g_task_paused;
extern void task_destroy(Task *task, int arg);
extern float math_sin_turns(float turns);
extern void render_line_gradient(Vec4 *a, Vec4 *b, unsigned int colour_a, unsigned int colour_b,
                                 int flags, int texture);

/* Moves and draws four streaks of light. phase runs from 0 to a quarter while a streak grows from its start to its
 * end, and on to a half while its tail follows. The line has three points: dark at the tail, bright near the head,
 * and dark again at the tip. The task ends when no streak is left. */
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
        Vec4 *world_pos = world;
        Vec4 *out = view;
        Vec4 *point, *tip;
        float turn = trail->phase;
        float part, depth, alpha;
        int j;

        if (!g_task_paused) {
            if (turn < 0.25f)
                turn += 1.0f / 72.0f;
            else
                turn += 1.0f / 96.0f;
            trail->phase = turn;
        }
        world_pos[2] = trail->to;
        world_pos[0].w = 1.0f;
        world_pos[1].w = 1.0f;
        if (turn < 0.25f) {
            world_pos[0] = trail->from;
            part = turn * 8.0f;
            if (part > 0.25f)
                part = 0.25f;
            alpha = math_sin_turns(part);
            turn = math_sin_turns(turn) * 0.99f;
            trail->colour.part.alpha = alpha * 200.0f;
        } else if (turn < 0.5f) {
            part = math_sin_turns(turn);
            trail->colour.part.alpha = part * 200.0f;
            part += 0.08f;
            if (part > 1.0f)
                part = 1.0f;
            if (0) /* SHC regalloc barrier */
                part = 0.5f;
            world_pos[0].x = trail->to.x - (trail->to.x - trail->from.x) * part;
            world_pos[0].y = trail->to.y - (trail->to.y - trail->from.y) * part;
            world_pos[0].z = trail->to.z - (trail->to.z - trail->from.z) * part;
            turn = (math_sin_turns(turn + 0.5f) + 1.0f) * 0.01f + 0.99f;
        }
        if (trail->phase >= 0.5f)
            continue;
        colour.value = 0;
        /* The bright point, then project all three. */
        world_pos[1].x = world_pos[0].x + (world_pos[2].x - world_pos[0].x) * turn;
        world_pos[1].y = world_pos[0].y + (world_pos[2].y - world_pos[0].y) * turn;
        world_pos[1].z = world_pos[0].z + (world_pos[2].z - world_pos[0].z) * turn;
        ftrv((float *)&world_pos[0], (float *)&out[0]);
        ftrv((float *)&world_pos[1], (float *)&out[1]);
        if (out[0].z > 0.0f && out[1].z > 0.0f) {
            colour.value = 0;
        draw:
            ftrv((float *)&world_pos[2], (float *)&out[2]);
            for (point = out, j = 0; j < 3; j++, point++) {
                depth = 1.0f / point->z;
                point->x = point->x * depth + SC_SCREEN_CENTER_X;
                point->y = point->y * depth + SC_SCREEN_CENTER_Y;
                point->z = depth * 0.1f;
            }
            render_line_gradient(&out[0], &out[1], colour.value, trail->colour.value, SC_BLEND_ADD,
                                 texture);
            render_line_gradient(&out[1], &out[2], trail->colour.value, 0, SC_BLEND_ADD, texture);
            /* The tail is behind the camera: cut the first half at the near plane. */
        } else if (out[1].z > 0.1f) {
            point = &out[1];
            depth = point->z - out[0].z;
            part = (point->z - 0.1f) / depth;
            if (0) /* SHC regalloc barrier */
                part = depth;
            world_pos[0].x = world_pos[1].x + (world_pos[0].x - world_pos[1].x) * part;
            world_pos[0].y = world_pos[1].y + (world_pos[0].y - world_pos[1].y) * part;
            world_pos[0].z = world_pos[1].z + (world_pos[0].z - world_pos[1].z) * part;
            ftrv((float *)&world_pos[0], (float *)&out[0]);
            colour.value = trail->colour.value;
            colour.part.alpha = colour.part.alpha * part;
            goto draw;
        } else {
            /* The bright point is behind it too: only the tip is left. */
            ftrv((float *)&world_pos[2], (float *)&out[2]);
            tip = &out[2];
            depth = tip->z - out[1].z;
            part = (tip->z - 0.1f) / depth;
            out[1].z = 0.1f;
            out[1].x = tip->x + (out[1].x - tip->x) * part;
            out[1].y = tip->y + (out[1].y - tip->y) * part;
            colour.value = trail->colour.value;
            colour.part.alpha = colour.part.alpha * (1.0f - part);
            point = &out[1];
            for (j = 0; j < 2; j++, point++) {
                depth = 1.0f / point->z;
                point->x = point->x * depth + SC_SCREEN_CENTER_X;
                point->y = point->y * depth + SC_SCREEN_CENTER_Y;
                point->z = depth * 0.1f;
            }
            render_line_gradient(&out[1], &out[2], colour.value, 0, SC_BLEND_ADD, texture);
        }
        drawn++;
    }
    if (!drawn)
        task_destroy(task, SC_TASK_END);
}
