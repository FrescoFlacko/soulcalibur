/* @unit 8c0717e0-8c071f40 -round=zero -speed */
/* Flames and glows of lamps, alone or on a moving joint. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float m[4][4];
} Matrix;
typedef struct {
    int unk_00, unk_04;
    Matrix matrix;
} Joint;
typedef struct {
    int image;
    int unk_04;
    unsigned short kind;
} Skin;
typedef struct {
    int unk_00[2];
    Matrix matrix; /* 0x08 */
    Skin *skin; /* 0x48 */
    int unk_4C[22];
    int vertices, unk_A8, unk_AC;
    float z; /* 0xB0 */
} Holder;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30, unk_34, image, kind;
} Task;
typedef struct {
    int unk_00[2];
    Matrix matrix; /* 0x08 */
} Shown;
typedef struct {
    char unk_00[55];
    unsigned char odd; /* 0x37 */
    short unk_38;
    unsigned short frame; /* 0x3A */
    char unk_3C[27];
    unsigned char shade; /* 0x57 */
    int unk_58[3];
    Vec4 at; /* 0x64 */
    char unk_74[3];
    unsigned char level; /* 0x77 */
    float time, rate, swing; /* 0x78 */
    int unk_84[2];
    float flicker, depth; /* 0x8C */
} Lamp;
extern Task *g_task_current;
extern void *g_task_current_work;
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float);

#define LAMP_FLAME_ON_JOINT_SWING_STEP_RANGE 0.01f
#define TIME_STEP_SWAY 0.15f
#define TIME_STEP_MIDDLE 1.05f
#define LAMP_FLAME_ON_JOINT_TIME_WRAP 66.0f

/* Advances a lamp of 33 pictures that hangs on a joint. */
void stage_lamp_flame_on_joint_update(void)
{
    Matrix m, *to = &m;
    Task *task = g_task_current;
    Joint **from = (Joint **)(task->parent + 1);
    Lamp *w = g_task_current_work;
    float swing, time;
    int frame;

    *to = (*from)->matrix;
    to->m[0][3] = 0.0f;
    to->m[1][3] = 0.0f;
    to->m[2][3] = 0.0f;
    ld_ext((void *)to);
    ftrv((float *)&w->at, (float *)&task->pos);
    swing = w->swing;
    swing += rand_lfsr_unit() * LAMP_FLAME_ON_JOINT_SWING_STEP_RANGE;
    swing -= math_floor(swing);
    w->swing = swing;
    time = w->time;
    time += w->rate * (math_sin_turns(swing) * TIME_STEP_SWAY + TIME_STEP_MIDDLE);
    frame = time;
    if (frame != w->frame && frame == 33)
        w->odd ^= 1;
    if (frame >= 33) {
        if (frame >= 66) {
            time -= LAMP_FLAME_ON_JOINT_TIME_WRAP;
            frame = 0;
        } else
            frame -= 33;
    }
    w->frame = frame;
    w->time = time;
}

#define LAMP_GLOW_ON_JOINT_TIME_WRAP 32.0f

/* The same for one of 16 pictures, which also fades. */
void stage_lamp_glow_on_joint_update(void)
{
    Matrix m, *to = &m;
    Task *task = g_task_current;
    Joint **from = (Joint **)(task->parent + 1);
    Lamp *w = g_task_current_work;
    float swing, time;
    int frame;

    *to = (*from)->matrix;
    to->m[0][3] = 0.0f;
    to->m[1][3] = 0.0f;
    to->m[2][3] = 0.0f;
    ld_ext((void *)to);
    ftrv((float *)&w->at, (float *)&task->pos);
    swing = w->swing;
    swing += rand_lfsr_unit() * 0.01f;
    swing -= math_floor(swing);
    w->swing = swing;
    time = w->time;
    time += w->rate * (math_sin_turns(swing) * TIME_STEP_SWAY + TIME_STEP_MIDDLE);
    frame = time;
    if (frame != w->frame && frame == 16)
        w->odd ^= 1;
    if (frame >= 16) {
        if (frame >= 32) {
            time -= LAMP_GLOW_ON_JOINT_TIME_WRAP;
            frame = 0;
        } else
            frame -= 16;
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

#define FLAME33_FLICKER_TIME_WRAP 66.0f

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
    time += w->rate * (math_sin_turns(swing) * TIME_STEP_SWAY + TIME_STEP_MIDDLE);
    frame = time;
    if (frame != w->frame && frame == 33)
        w->odd ^= 1;
    if (frame >= 33) {
        if (frame >= 66) {
            time -= FLAME33_FLICKER_TIME_WRAP;
            frame = 0;
        } else
            frame -= 33;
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

#define FLAME16_FLICKER_TIME_WRAP 32.0f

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
    time += w->rate * (math_sin_turns(swing) * TIME_STEP_SWAY + TIME_STEP_MIDDLE);
    frame = time;
    if (frame != w->frame && frame == 16)
        w->odd ^= 1;
    if (frame >= 16) {
        if (frame >= 32) {
            time -= FLAME16_FLICKER_TIME_WRAP;
            frame = 0;
        } else
            frame -= 16;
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

typedef struct {
    int unk_00;
    int free;
} List;
typedef struct {
    int unk_00[19];
    int scale; /* 0x4C */
    int unk_50;
    int view[424]; /* 0x54 */
    List *list; /* 0x6F4 */
} Drawing;
extern Drawing g_render_state;
extern unsigned char g_vec4_origin[];
extern unsigned g_task_paused;
typedef struct {
    char unk_000[476];
    int model;
} Player;
extern Player g_fighter_models[];
extern void math_load_matrix_and_translate(int *, unsigned char *),
    math_load_mtx_product(int *, Matrix *);
extern void render_project_points(int, int, int, float);
extern int model_emit_shadow_strips(int *, int, int, int);

#define SQ_AREA 0xe0000000
#define POS_Z_LIMIT 0.3f

/* Draws the thing of the parent as a second picture. */
void stage_creature_draw_second(void)
{
    Task *task = g_task_current;
    Shown *w = g_task_current_work;
    Task *parent = task->parent;
    Holder *holder = (Holder *)(parent + 1);
    int *to, *free;
    int end;
    register int kept;

    if (g_task_paused) {
        math_load_matrix_and_translate(g_render_state.view, g_vec4_origin);
        ftrv((float *)&parent->pos, (float *)&task->pos);
    } else
        task->pos.z = holder->z;
    if (task->pos.z > POS_Z_LIMIT) {
        task->image = holder->skin->image;
        w->matrix = holder->matrix;
        task->kind = holder->skin->kind;
        math_load_mtx_product(&g_fighter_models[0].model, &w->matrix);
        render_project_points(holder->vertices, g_render_state.scale, holder->skin->kind, 0.98f);
        free = &g_render_state.list->free;
        *(int *)0xff000038 = *(int *)0xff00003c = (unsigned)*free >> 24;
        to = (int *)(*free & SC_SQ_ADDRESS_MASK | SQ_AREA);
        to[0] = 0x81800040;
        to[1] = 0x20000000;
        prefetch(to);
        to += 8;
        end = model_emit_shadow_strips(to, holder->skin->image, g_render_state.scale, -1);
        kept = SC_SQ_KEEP_MASK;
        kept &= *free;
        end &= SC_SQ_ADDRESS_MASK;
        kept |= end;
        *free = kept;
    }
}
