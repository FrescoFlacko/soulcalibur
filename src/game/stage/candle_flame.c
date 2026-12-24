/* @unit 8c089c60-8c08a020 -round=zero -speed */
/* A candle's flame and the trail it leaves as it sways. */
#include "game/sc_gameplay_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct Task {
    int unk_00, unk_04;
    struct Task *parent; /* 0x08 */
    int unk_0C[3];
    void (*update)(void); /* 0x18 */
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30[4];
} Task; /* the work area follows it */

typedef struct {
    int unk_00[2];
    float level;
    int unk_0C[7];
    float width, height; /* 0x28 */
    float unk_30;
    int unk_34;
    short unk_38, frame;
    int *packet; /* 0x3C */
    int unk_40;
    int packet_words[4];
    unsigned char blue, green, red, alpha; /* 0x54 */
    int unk_58[7];
    unsigned char unk_74[3], full; /* full alpha at 0x77 */
    float position, speed; /* 0x78 */
    float speed_phase, trail_phase, width_phase, height_phase; /* angles */
    float widths[2], heights[2]; /* 0x90, last two frames for the trail */
    char frames[2]; /* 0xA0 */
    short unk_A2;
} Emblem; /* 0xA4 bytes */

extern Task *g_task_current;
extern Emblem *g_task_current_work;
extern char k_task_name_candle_flame_trail[];
extern int rand(void);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern Task *task_create(int group, int priority, void (*update)(void), char *name);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

#define POSITION_STEP_SWAY 0.25f
#define POSITION_STEP_MIDDLE 1.05f
#define FRAME_END 32
#define POSITION_WRAP 32.0f
#define HEIGHT_SWAY 0.23f
#define WIDTH_SWAY 0.2f
#define FADE 0.05f
#define LEVEL_LIMIT 0.005f
#define ALPHA_OFFSET 0.15f

void candle_flame_update(void)
{
    Emblem *work = g_task_current_work;
    float angle, position, alpha, fade, level;
    int frame;

    angle = work->speed_phase;
    angle += rand_lfsr_unit() * 0.01f;
    angle -= math_floor(angle);
    work->speed_phase = angle;
    position = work->position;
    position += work->speed * (math_sin_turns(angle) * POSITION_STEP_SWAY + POSITION_STEP_MIDDLE);
    frame = position;
    if (frame >= FRAME_END) {
        position -= POSITION_WRAP;
        frame = 0;
    }
    work->frame = frame;
    work->position = position;
    angle = work->height_phase;
    angle -= RANDOM(0.0333f);
    angle -= math_floor(angle);
    work->height_phase = angle;
    work->height = math_sin_turns(angle) * HEIGHT_SWAY + 1.0f;
    angle = work->width_phase;
    angle += rand_lfsr_unit() * 0.0222f;
    angle -= math_floor(angle);
    work->width_phase = angle;
    work->width = math_sin_turns(angle) * WIDTH_SWAY + 1.0f;
    fade = FADE;
    level = work->level;
    if (level > LEVEL_LIMIT) {
        alpha = level * 5.0f + ALPHA_OFFSET;
        if (alpha > 0.5f)
            alpha = 0.5f;
        level = (math_sin_turns(0.75f - alpha) + 1.0f) * 0.5f;
        alpha = (float)work->full;
        alpha *= level;
        work->alpha = alpha * (1.0f - fade * (math_sin_turns(angle) + 1.0f));
    } else
        work->alpha = 0;
}

#define CANDLE_FLAME_TRAIL_ANGLE_STEP_RANGE 0.03f
#define SCALE_SWAY 0.33f
#define SCALE_MIDDLE 1.15f
#define FRAMES 1

void candle_flame_trail_update(void)
{
    Task *task = g_task_current;
    Emblem *work = g_task_current_work;
    Task *parent = task->parent;
    Emblem *source = (Emblem *)(parent + 1);
    float angle, scale;
    float *last;
    int i;

    work->alpha = source->alpha;
    angle = work->trail_phase;
    angle += rand_lfsr_unit() * CANDLE_FLAME_TRAIL_ANGLE_STEP_RANGE;
    angle -= math_floor(angle);
    work->trail_phase = angle;
    scale = math_sin_turns(angle) * SCALE_SWAY + SCALE_MIDDLE;
    work->width = work->widths[0];
    work->height = work->heights[0];
    last = work->widths;
    last[0] = last[1];
    last = work->heights;
    last[0] = last[1];
    work->widths[1] = source->width * 1.53f;
    work->heights[1] = source->height * scale;
    work->trail_phase = RANDOM(1.0f);
    work->frame = work->frames[0];
    for (i = 0; i < FRAMES; i++)
        work->frames[i] = work->frames[i + 1];
    work->frames[i] = source->frame;
}

#define POS_Y_STEP 0.1f
#define RED_KEEP 0.25f
#define GREEN_KEEP 0.2f
#define BLUE_KEEP 0.35f

void candle_flame_init(void)
{
    Task *task = g_task_current;
    Emblem *work = g_task_current_work;
    Task *trail;
    Vec4 *from, *to;
    Emblem *copy;

    trail = task_create(SC_TASK_KIND_SPRITE, 1, candle_flame_trail_update,
                        k_task_name_candle_flame_trail);
    copy = (Emblem *)(trail + 1);
    *(Vec4 *)&trail->pos.x = *(Vec4 *)&task->pos.x;
    trail->pos.y -= POS_Y_STEP;
    *copy = *work;
    copy->unk_30 *= 0.98f;
    copy->packet = copy->packet_words;
    copy->red *= RED_KEEP;
    copy->green *= GREEN_KEEP;
    copy->blue *= BLUE_KEEP;
    task->update = candle_flame_update;
    candle_flame_update();
}
