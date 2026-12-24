/* @unit 8c07fd60-8c07ff40 @fill NOP:00 -round=zero -speed */
/* The top of a fountain. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_00[20];
    int hidden[8];
} Group;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;
    int unk_30[4];
    Group work[1];
} Task;
typedef struct {
    int unk_00[2];
    float life; /* 0x08 */
    int unk_0C[10];
    char unk_34[3], odd; /* 0x34 */
    short unk_38, frame;
    int unk_3C[2];
    int index; /* 0x44 */
    int unk_48[4];
    unsigned char color[4], over[4]; /* 0x58 */
    int unk_60[2];
    float time, rate; /* 0x68 */
    int unk_70[2];
    float base[3], bright, unk_88, shade[4]; /* 0x78 */
    float distance, x, z; /* 0x9c */
    int hidden; /* 0xa8 */
} Lamp;
extern Task *g_task_current;
extern Lamp *g_task_current_work;
extern float g_render_view_scale;
extern int rand_lfsr(void), syTmrGenGetCount(void), rand(void);
extern float math_atan2_turns(float, float), math_hypot_2d(float, float), rand_lfsr_unit(void);

#define TIME_STEP_RANGE 1.5259255e-05f
#define TIME_END 32.0f
#define TIME_WRAP 32.0f
#define BRIGHT_RANGE 0.25f
#define COLOR 255

/* The top of a fountain: hidden when it is off the screen, it flickers with a colour that may be more than full. */
void fountain_top_update(void)
{
    Task *task = g_task_current;
    Lamp *lamp = g_task_current_work;
    float bright;
    Task *up = task->parent;
    Group *group = up->work;
    Vec4 unused[4];
    Vec4 v;
    float d;
    float length;
    float limit;
    unsigned char *over;
    float time;
    int i;
    float *from;
    float *to;
    unsigned char *color;
    ftrv((float *)&task->pos, (float *)&v);
    lamp->x = v.x / g_render_view_scale;
    lamp->z = v.z;
    length = fabsf(math_atan2_turns(lamp->x, lamp->z));
    d = length;
    limit = math_atan2_turns(3.2f, math_hypot_2d(lamp->x, lamp->z));
    if (d > limit)
        d -= limit;
    lamp->distance = d;
    lamp->hidden = d > 0.069444441f;
    group->hidden[lamp->index] = lamp->hidden;
    if (lamp->hidden)
        task->id = 0;
    else
        task->id = 1;
    time = lamp->time;
    time +=
        lamp->rate +
        ((rand_lfsr() & SC_ROLL_64) == 0 ? (float)(rand() & SC_RAND_MAX) * TIME_STEP_RANGE : 0.0f);
    if (time >= TIME_END)
        time -= TIME_WRAP;
    lamp->time = time;
    lamp->frame = (int)time;
    bright = rand_lfsr_unit() * BRIGHT_RANGE + 1.0f;
    lamp->bright = bright;
    from = lamp->base;
    to = lamp->shade;
    color = &lamp->color[2];
    over = &lamp->over[2];
    for (i = 0; i < 3; i++) {
        float c = *from * bright;
        *to++ = c;
        if (c > 255.0f) {
            *color = COLOR;
            c += -255.0f;
            *over = (int)c;
        } else {
            *color = (int)c;
            *over = 0;
        }
        from++;
        color--;
        over--;
    }
    if (lamp->life < 0.0f)
        lamp->odd = syTmrGenGetCount() & 1;
}
