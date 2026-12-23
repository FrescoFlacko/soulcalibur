/* @unit 8c0dbba0-8c0dbfc0 -round=zero -speed */
#include "game/opening_setup.h"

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
extern void texture_create_uv_grid(int *out, int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l);
extern void opening_animate_fire_task(void);

void opening_create_fire_task(void)
{
    Task *self = g_task_current;
    SceneState *s = &g_opening_state;
    int a = s->work_top;
    Texture *tex = &g_texture_table[s->tex[0]];

    if (self->frames == 0) {
        int h;
        EffectTask *t;
        SpriteWork *w;

        texture_create_uv_grid(&h, a, 33, 40, 40, 0, 0, 6, 256, 256, 0, 0, 0);
        t = (EffectTask *)task_create(3, 1, opening_animate_fire_task, g_opening_fire_task_name);
        w = (SpriteWork *)(t + 1);
        t->x = 320.0f;
        t->y = -50.0f;
        t->z = 0.00001f;
        t->w = 1.0f;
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
        w->uv = h;
        w->parameter = 0xA0840009;
        w->isp = 0xCA400000;
        w->tsp = 0x2091A0ED;
        w->texture = TEX_ADDR(tex) | 0x02000000;
        w->color = w->base_color = -1;
        w->offset_color = 0;
        w->frame_step = (float)(rand() & 0x7FFF) * 3.05185063e-06f + 0.45f;
        w->frame_time = rand_lfsr_unit() * 66.0f;
    }
    self->frames++;
}

void opening_animate_grass_task(void)
{
    EffectTask *t = (EffectTask *)g_task_current;
    SpriteWork *w = (SpriteWork *)g_task_current_work;
    int n;

    if (w->rising) {
        w->frame_time += w->frame_step;
        if (w->frame_time >= (float)w->target_frame) {
            w->frame_time = (float)w->target_frame;
            if (t->frames < 200)
                n = (int)(w->frame_time - (float)(int)(rand_lfsr_unit() * 16.0f / 2.0f) + -8.0f);
            else
                n = (int)(w->frame_time - (float)(int)(rand_lfsr_unit() * 16.0f / 3.0f) + -5.33333333f);
            w->target_frame = n > 0 ? n : 0;
            w->rising = 0;
        }
    } else {
        w->frame_time -= w->frame_step;
        if (w->frame_time <= (float)w->target_frame) {
            w->frame_time = (float)w->target_frame;
            if (t->frames < 200)
                n = (int)(w->frame_time + (float)(int)(rand_lfsr_unit() * 16.0f / 2.0f) + 8.0f);
            else
                n = (int)(w->frame_time + (float)(int)(rand_lfsr_unit() * 16.0f / 2.0f) + 10.6666667f);
            w->target_frame = n < 15 ? n : 15;
            w->rising = 1;
        }
    }
    w->frame = (int)w->frame_time;
    if (t->frames > 297)
        t->y += 0.4f;
    if (t->frames > 105 && t->frames <= 175)
        t->y -= 1.02857143f;
    if (t->frames == 200)
        w->frame_step += rand_lfsr_unit() * 0.34f + 0.4f;
    if (t->frames > 500)
        task_destroy((Task *)t, 0);
    t->frames++;
}
