/* @unit 8c0dbba0-8c0dbfc0 -round=zero -speed */
/* Opening: creates a flame, and moves the blades of grass. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x40 - 0x20];
} Texture;

typedef struct {
    char pad_00[0x20];
    float u, v;
    float sx, sy, sz;
    char image, reload, low, turn, wide;
    char unk_39;
    short frame;
    int *packet;
    int uv;
    unsigned int parameter, isp, tsp, texture;
    int color;
    int offset_color;
    char pad_5C[0x74 - 0x5C];
    int base_color;
    float frame_step;
    char pad_7C[0x90 - 0x7C];
    float frame_time;
    char rising;
    char target_frame;
} SpriteWork;

typedef struct {
    char pad_00[0x20];
    float x, y, z, w;
    char pad_30[0x3C - 0x30];
    unsigned int frames;
} EffectTask;

#define TEX_ADDR(t) (((t)->address >> 3 & 0x1FFFFF) | (t)->format)

extern Texture g_texture_table[];
extern char g_opening_fire_task_name[];
extern int rand(void);
extern float rand_lfsr_unit(void);
extern void texture_create_uv_grid(int *out, int a, int b, int c, int d, int e, int f, int g, int h,
                                   int i, int j, int k, int l);
extern void opening_animate_fire_task(void);

void opening_create_fire_task(void)
{
    Task *self = g_task_current;
    SceneState *scene = &g_opening_state;
    int work_top = scene->work_top;
    Texture *texture = &g_texture_table[scene->tex[0]];

    if (self->frames == 0) {
        int uv_table;
        EffectTask *effect_task;
        SpriteWork *w;

        texture_create_uv_grid(&uv_table, work_top, 33, 40, 40, 0, 0, 6, 256, 256, 0, 0, 0);
        effect_task = (EffectTask *)task_create(SC_TASK_KIND_SPRITE_3, 1, opening_animate_fire_task,
                                                g_opening_fire_task_name);
        w = (SpriteWork *)(effect_task + 1);
        effect_task->x = SC_SCREEN_CENTER_X;
        effect_task->y = -50.0f;
        effect_task->z = 0.00001f;
        effect_task->w = 1.0f;
        w->u = 1000.0f;
        w->v = 1000.0f;
        w->sx = 1.0f;
        w->sy = 1.0f;
        w->sz = 1.0f;
        w->image = 0;
        w->reload = 0;
        w->low = 0;
        w->turn = 0;
        w->wide = 0;
        w->frame = 0;
        w->packet = (int *)&w->parameter;
        w->uv = uv_table;
        w->parameter = SC_PCW_SPRITE_PAIR;
        w->isp = SC_ISP_SPRITE_GEQUAL;
        w->tsp = 0x2091A0ED;
        w->texture = TEX_ADDR(texture) | 0x02000000;
        w->color = w->base_color = -1;
        w->offset_color = 0;
        w->frame_step = (float)(rand() & SC_RAND_MAX) * 3.05185063e-06f + 0.45f;
        w->frame_time = rand_lfsr_unit() * 66.0f;
    }
    self->frames++;
}

void opening_animate_grass_task(void)
{
    EffectTask *effect_task = (EffectTask *)g_task_current;
    SpriteWork *w = (SpriteWork *)g_task_current_work;
    int earlier_frame;

    if (w->rising) {
        w->frame_time += w->frame_step;
        if (w->frame_time >= (float)w->target_frame) {
            w->frame_time = (float)w->target_frame;
            if (effect_task->frames < 200)
                earlier_frame =
                    (int)(w->frame_time - (float)(int)(rand_lfsr_unit() * 16.0f / 2.0f) + -8.0f);
            else
                earlier_frame = (int)(w->frame_time -
                                      (float)(int)(rand_lfsr_unit() * 16.0f / 3.0f) + -5.33333333f);
            w->target_frame = earlier_frame > 0 ? earlier_frame : 0;
            w->rising = 0;
        }
    } else {
        w->frame_time -= w->frame_step;
        if (w->frame_time <= (float)w->target_frame) {
            w->frame_time = (float)w->target_frame;
            if (effect_task->frames < 200)
                earlier_frame =
                    (int)(w->frame_time + (float)(int)(rand_lfsr_unit() * 16.0f / 2.0f) + 8.0f);
            else
                earlier_frame = (int)(w->frame_time +
                                      (float)(int)(rand_lfsr_unit() * 16.0f / 2.0f) + 10.6666667f);
            w->target_frame = earlier_frame < 15 ? earlier_frame : 15;
            w->rising = 1;
        }
    }
    w->frame = (int)w->frame_time;
    if (effect_task->frames > 297)
        effect_task->y += 0.4f;
    if (effect_task->frames > 105 && effect_task->frames <= 175)
        effect_task->y -= 1.02857143f;
    if (effect_task->frames == 200)
        w->frame_step += rand_lfsr_unit() * 0.34f + 0.4f;
    if (effect_task->frames > 500)
        task_destroy((Task *)effect_task, SC_TASK_END);
    effect_task->frames++;
}
