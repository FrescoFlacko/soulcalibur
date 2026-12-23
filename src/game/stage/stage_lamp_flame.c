/* @unit 8c0717e0-8c071f40 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { float m[4][4]; } Matrix;
typedef struct { int unk_00, unk_04; Matrix matrix; } Joint;
typedef struct { int image; int unk_04; unsigned short kind; } Skin;
typedef struct {
    int unk_00[2];
    Matrix matrix;                      /* 0x08 */
    Skin *skin;                         /* 0x48 */
    int unk_4C[22];
    int vertices, unk_A8, unk_AC;
    float z;                            /* 0xB0 */
} Holder;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, image, kind;
} Task;
typedef struct {
    int unk_00[2];
    Matrix matrix;                      /* 0x08 */
} Shown;
typedef struct {
    char unk_00[55];
    unsigned char odd;                  /* 0x37 */
    short unk_38;
    unsigned short frame;               /* 0x3A */
    char unk_3C[27];
    unsigned char shade;                /* 0x57 */
    int unk_58[3];
    Vec4 at;                            /* 0x64 */
    char unk_74[3];
    unsigned char level;                /* 0x77 */
    float time, rate, swing;            /* 0x78 */
    int unk_84[2];
    float flicker, depth;               /* 0x8C */
} Lamp;
extern Task *g_task_current;
extern void *g_task_current_work;
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float);

/* Advances a lamp of 33 pictures that hangs on a joint. */
void stage_lamp_flame_on_joint_update(void)
{
    Matrix m, *to = &m;
    Task *t = g_task_current;
    Joint **from = (Joint **)(t->parent + 1);
    Lamp *w = g_task_current_work;
    float swing, time;
    int frame;

    *to = (*from)->matrix;
    to->m[0][3] = 0.0f;
    to->m[1][3] = 0.0f;
    to->m[2][3] = 0.0f;
    ld_ext((void *)to);
    ftrv((float *)&w->at, (float *)&t->pos);
    swing = w->swing;
    swing += rand_lfsr_unit() * 0.01f;
    swing -= math_floor(swing);
    w->swing = swing;
    time = w->time;
    time += w->rate * (math_sin_turns(swing) * 0.15f + 1.05f);
    frame = time;
    if (frame != w->frame && frame == 33) w->odd ^= 1;
    if (frame >= 33) {
        if (frame >= 66) {
            time -= 66.0f;
            frame = 0;
        } else frame -= 33;
    }
    w->frame = frame;
    w->time = time;
}

/* The same for one of 16 pictures, which also fades. */
void stage_lamp_glow_on_joint_update(void)
{
    Matrix m, *to = &m;
    Task *t = g_task_current;
    Joint **from = (Joint **)(t->parent + 1);
    Lamp *w = g_task_current_work;
    float swing, time;
    int frame;

    *to = (*from)->matrix;
    to->m[0][3] = 0.0f;
    to->m[1][3] = 0.0f;
    to->m[2][3] = 0.0f;
    ld_ext((void *)to);
    ftrv((float *)&w->at, (float *)&t->pos);
    swing = w->swing;
    swing += rand_lfsr_unit() * 0.01f;
    swing -= math_floor(swing);
    w->swing = swing;
    time = w->time;
    time += w->rate * (math_sin_turns(swing) * 0.15f + 1.05f);
    frame = time;
    if (frame != w->frame && frame == 16) w->odd ^= 1;
    if (frame >= 16) {
        if (frame >= 32) {
            time -= 32.0f;
            frame = 0;
        } else frame -= 16;
    }
    w->frame = frame;
    w->time = time;
    time = w->depth;
    swing = w->flicker;
    swing += rand_lfsr_unit() * 0.05f;
    swing -= math_floor(swing);
    w->flicker = swing;
    w->shade = w->level * (-(time * (math_sin_turns(swing) + 1.0f)) + 1.0f);
}

void stage_flame33_flicker_update(void)
{
    Lamp *w = g_task_current_work;
    float swing, time;
    int frame;

    swing = w->swing;
    swing += rand_lfsr_unit() * 0.01f;
    swing -= math_floor(swing);
    w->swing = swing;
    time = w->time;
    time += w->rate * (math_sin_turns(swing) * 0.15f + 1.05f);
    frame = time;
    if (frame != w->frame && frame == 33) w->odd ^= 1;
    if (frame >= 33) {
        if (frame >= 66) {
            time -= 66.0f;
            frame = 0;
        } else frame -= 33;
    }
    w->frame = frame;
    w->time = time;
    time = w->depth;
    swing = w->flicker;
    swing += rand_lfsr_unit() * 0.15f;
    swing -= math_floor(swing);
    w->flicker = swing;
    w->shade = w->level * (-(time * (math_sin_turns(swing) + 1.0f)) + 1.0f);
}

void stage_flame16_flicker_update(void)
{
    Lamp *w = g_task_current_work;
    float swing, time;
    int frame;

    swing = w->swing;
    swing += rand_lfsr_unit() * 0.01f;
    swing -= math_floor(swing);
    w->swing = swing;
    time = w->time;
    time += w->rate * (math_sin_turns(swing) * 0.15f + 1.05f);
    frame = time;
    if (frame != w->frame && frame == 16) w->odd ^= 1;
    if (frame >= 16) {
        if (frame >= 32) {
            time -= 32.0f;
            frame = 0;
        } else frame -= 16;
    }
    w->frame = frame;
    w->time = time;
    time = w->depth;
    swing = w->flicker;
    swing += rand_lfsr_unit() * 0.15f;
    swing -= math_floor(swing);
    w->flicker = swing;
    w->shade = w->level * (-(time * (math_sin_turns(swing) + 1.0f)) + 1.0f);
}

typedef struct { int unk_00; int free; } List;
typedef struct {
    int unk_00[19];
    int scale;                          /* 0x4C */
    int unk_50;
    int view[424];                      /* 0x54 */
    List *list;                         /* 0x6F4 */
} Drawing;
extern Drawing g_render_state;
extern unsigned char g_vec4_origin[];
extern unsigned g_task_paused;
typedef struct { char unk_000[476]; int model; } Player;
extern Player g_fighter_models[];
extern void math_load_matrix_and_translate(int *, unsigned char *), math_load_mtx_product(int *, Matrix *);
extern void render_project_points(int, int, int, float);
extern int model_emit_shadow_strips(int *, int, int, int);

/* Draws the thing of the parent as a second picture. */
void stage_creature_draw_second(void)
{
    Task *t = g_task_current;
    Shown *w = g_task_current_work;
    Task *parent = t->parent;
    Holder *h = (Holder *)(parent + 1);
    int *to, *free;
    int end;
    register int kept;

    if (g_task_paused) {
        math_load_matrix_and_translate(g_render_state.view, g_vec4_origin);
        ftrv((float *)&parent->pos, (float *)&t->pos);
    } else t->pos.z = h->z;
    if (t->pos.z > 0.3f) {
        t->image = h->skin->image;
        w->matrix = h->matrix;
        t->kind = h->skin->kind;
        math_load_mtx_product(&g_fighter_models[0].model, &w->matrix);
        render_project_points(h->vertices, g_render_state.scale, h->skin->kind, 0.98f);
        free = &g_render_state.list->free;
        *(int *)0xff000038 = *(int *)0xff00003c = (unsigned)*free >> 24;
        to = (int *)(*free & 0x3ffffff | 0xe0000000);
        to[0] = 0x81800040;
        to[1] = 0x20000000;
        prefetch(to);
        to += 8;
        end = model_emit_shadow_strips(to, h->skin->image, g_render_state.scale, -1);
        kept = 0xfc000000;
        kept &= *free;
        end &= 0x3ffffff;
        kept |= end;
        *free = kept;
    }
}
