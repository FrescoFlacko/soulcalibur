/* @unit 8c07fd60-8c07ff40 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { int unk_00[20]; int hidden[8]; } Group;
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
    float life;                         /* 0x08 */
    int unk_0C[10];
    char unk_34[3], odd;                /* 0x34 */
    short unk_38, frame;
    int unk_3C[2];
    int index;                          /* 0x44 */
    int unk_48[4];
    unsigned char color[4], over[4];    /* 0x58 */
    int unk_60[2];
    float time, rate;                   /* 0x68 */
    int unk_70[2];
    float base[3], bright, unk_88, shade[4];     /* 0x78 */
    float distance, x, z;               /* 0x9c */
    int hidden;                         /* 0xa8 */
} Lamp;
extern Task *g_task_current;
extern Lamp *g_task_current_work;
extern float g_render_view_scale;
extern int rand_lfsr(void), syTmrGenGetCount(void), rand(void);
extern float math_atan2_turns(float, float), math_hypot_2d(float, float), rand_lfsr_unit(void);

/* A lamp: hidden when it is off the screen, it flickers with a colour that may be more than full. */
void fountain_top_update(void)
{
    Task *t = g_task_current;
    Lamp *l = g_task_current_work;
    float bright;
    Task *up = t->parent;
    Group *g = up->work;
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
    ftrv((float *)&t->pos, (float *)&v);
    l->x = v.x / g_render_view_scale;
    l->z = v.z;
    length = fabsf(math_atan2_turns(l->x, l->z));
    d = length;
    limit = math_atan2_turns(3.2f, math_hypot_2d(l->x, l->z));
    if (d > limit) d -= limit;
    l->distance = d;
    l->hidden = d > 0.069444441f;
    g->hidden[l->index] = l->hidden;
    if (l->hidden) t->id = 0;
    else t->id = 1;
    time = l->time;
    time += l->rate + ((rand_lfsr() & 63) == 0 ? (float)(rand() & 0x7fff) * 1.5259255e-05f : 0.0f);
    if (time >= 32.0f) time -= 32.0f;
    l->time = time;
    l->frame = (int)time;
    bright = rand_lfsr_unit() * 0.25f + 1.0f;
    l->bright = bright;
    from = l->base;
    to = l->shade;
    color = &l->color[2];
    over = &l->over[2];
    for (i = 0; i < 3; i++) {
        float c = *from * bright;
        *to++ = c;
        if (c > 255.0f) {
            *color = 255;
            c += -255.0f; *over = (int)c;
        } else {
            *color = (int)c;
            *over = 0;
        }
        from++;
        color--;
        over--;
    }
    if (l->life < 0.0f) l->odd = syTmrGenGetCount() & 1;
}
