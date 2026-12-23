/* @unit 8c0dd100-8c0de000 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    float x, y, z;
    float w, h;
} FadeRect;

extern unsigned int g_opening_gradient_colors[4];
extern void render_gradient_box(FadeRect *r, unsigned int *col, int n, int m);

static Task *self(void)
{
    return g_task_current;
}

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
    float x, y, w, h;
    float scale;
    char image, reload, low, turn;
    char wide;
    short frame;
    unsigned int *head;
    int uv;
    unsigned int parameter;
    unsigned int isp;
    unsigned int tsp;
    unsigned int texture;
    unsigned int color;
    int offset_color;
    char pad_5C[0x74 - 0x5C];
    unsigned int base_color;
    float frame_step;
    char pad_7C[0x90 - 0x7C];
    float frame_time;
} SpriteWork;

typedef struct {
    char pad_00[0x20];
    float x, y, z;
    float pos_w;
    char pad_30[8];
    int layer;
    int frames;
    SpriteWork w;
} SpriteTask;

extern Texture g_texture_table[];
extern char g_opening_background_tile_task_name[];
extern int rand(void);
extern float rand_lfsr_unit(void);
extern void opening_animate_hill_layer_task(void);
extern void texture_create_uv_grid(int *out, int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l);

void opening_spawn_hill_background_task(void)
{
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int a = s->work_top;
    Texture *tex = &g_texture_table[s->tex[0]];
    int h;
    int i;

    if (t->frames == 0) {
        texture_create_uv_grid(&h, a, 16, 64, 62, 0, 2, 4, 256, 256, 0, 2, 0);
        for (i = 0; i < 2; i++) {
            SpriteTask *q = (SpriteTask *)task_create(3, 1, opening_animate_hill_layer_task, g_opening_background_tile_task_name);
            SpriteWork *w = &q->w;

            q->x = 320.0f - (i == 1) * 33.0f;
            q->y = 240.0f;
            q->z = (i * 0.2f + 1.0f) * 0.00001f;
            q->pos_w = 1.0f;
            q->layer = i;
            w->x = i * 100.0f + 320.0f;
            w->y = i * 100.0f + 320.0f;
            w->w = 1.0f;
            w->h = 1.0f;
            w->scale = 1.0f;
            w->image = i == 0 ? 0 : 2;
            w->reload = 0;
            w->low = 0;
            w->turn = i;
            w->wide = 0;
            w->frame = 0;
            w->head = &w->parameter;
            w->uv = h;
            w->parameter = 0xA084000D;
            w->isp = 0xCA400000;
            w->tsp = (i == 0 ? 0x20000000 : 0x84000000) | 0x0091A0ED;
            w->texture = (tex->address >> 3 & 0x1FFFFF) | tex->format;
            if (i == 0) {
                w->color = w->base_color = 0xFFBBBBBB;
                w->offset_color = 0;
            } else {
                w->color = w->base_color = 0xFF556666;
                w->offset_color = 1029;
            }
            w->frame_step = (rand() & 0x7FFF) * (0.1f / 32767.0f) + i * 0.1f + 0.38f;
            w->frame_time = rand_lfsr_unit() * 32.0f;
        }
    }
    t->frames++;
}

void opening_draw_astaroth_background_task(void)
{
    Sprite quad;
    int i;
    int j;
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    Sprite *q = &quad;
    float f = (unsigned int)t->frames / 4.0f;
    int n = 0;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            q->x = j * 320.0f;
            q->y = i * 320.0f + f - 160.0f;
            q->z = 0.001f;
            q->w = 320.0f;
            q->h = 320.0f;
            q->u = 256;
            q->v = 256;
            q->tex = s->tex[n];
            q->brightness = 1.0f;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_sprite(q);
            n++;
        }
    }
    t->frames++;
}

void opening_draw_voldo_background_task(void)
{
    Quad quad;
    Task *t = g_task_current;
    int i;
    float a;
    SceneState *s = &g_opening_state;
    int j;
    int n = 0;
    float y = (unsigned int)t->frames / 8.0f;
    Quad *q = &quad;

    a = 0.4f > 0.5f * math_sin_turns((unsigned int)t->frames / 799.0f) + 0.15f * math_sin_turns(t->wait / 10.0f) + 0.5f ? 0.4f : 0.5f * math_sin_turns((unsigned int)t->frames / 799.0f) + 0.15f * math_sin_turns(t->wait / 10.0f) + 0.5f;
    a = a > 1.0f ? 1.0f : a;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            q->x = j * 320.0f;
            q->y = i * 240.0f + y;
            q->z = 0.001f;
            q->w = 320.0f;
            q->h = 240.0f;
            q->u = 256;
            q->v = 256;
            q->tex = s->tex[n];
            q->palette = 16;
            q->brightness = a;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_palette_sprite(q);
            n++;
        }
    }
    t->frames++;
}

void opening_draw_rock_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int n = 0;
    Quad *q = &quad;
    int d;

    { unsigned int f = t->frames; d = f * (240.0f / 17.0f); }
    if (d > 479.0f)
        d = 480;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            q->x = j * 320.0f;
            q->y = i * 240.0f + d - 480.0f;
            q->z = 0.001f;
            q->w = 320.0f;
            q->h = 240.0f;
            q->u = 256;
            q->v = 256;
            q->tex = s->tex[n];
            q->palette = 16;
            q->brightness = 1.0f;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_palette_sprite(q);
            n++;
        }
    }
    t->frames++;
}

void opening_draw_maxi_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int n = 0;
    Quad *q = &quad;
    float a;
    unsigned int f = t->frames;

    if (f < 130) {
        float g = (unsigned int)t->frames;
        a = g * (1.0f / 130.0f);
    } else
        a = 1.0f;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            q->x = j * 240.0f + 80.0f;
            q->y = i * 240.0f;
            q->z = 0.001f;
            q->w = 240.0f;
            q->h = 240.0f;
            q->u = 256;
            q->v = 256;
            q->tex = s->tex[n];
            q->palette = 16;
            q->brightness = a;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_palette_sprite(q);
            n++;
        }
    }
    t->frames++;
}

void opening_draw_siegfried_background_task(void)
{
    Sprite quad;
    FadeRect rect;
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    Sprite *q = &quad;
    int frame = t->frames;
    FadeRect *r = &rect;
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 5; j++) {
            q->x = j * 128.0f;
            q->y = i * 128.0f;
            q->z = 0.001f;
            q->w = 128.0f;
            q->h = 128.0f;
            q->u = 128;
            q->v = 128;
            q->tex = s->tex[0];
            q->brightness = 1.0f;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_sprite(q);
        }
    }
    if (frame < 72) {
        r->x = 0.0f;
        r->y = TASK_FRAMES(t) * 6.8571428f;
        r->h = 100.001f;
        r->z = 640.0f;
        r->w = 480.0f;
        g_opening_gradient_colors[0] = 0xFF000000;
        g_opening_gradient_colors[1] = 0xFF000000;
        g_opening_gradient_colors[2] = 0xFF000000;
        g_opening_gradient_colors[3] = 0xFF000000;
        render_gradient_box(r, g_opening_gradient_colors, 0, 0);
    }
    t->frames++;
}

void opening_draw_taki_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int n = 0;
    Quad *q = &quad;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            q->x = j * 320.0f;
            q->y = i * 240.0f;
            q->z = 0.001f;
            q->w = 320.0f;
            q->h = 240.0f;
            q->u = 256;
            q->v = 256;
            q->tex = s->tex[n];
            q->palette = 16;
            q->brightness = 1.0f;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_palette_sprite(q);
            n++;
        }
    }
    t->frames++;
}

void opening_draw_ivy_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int n = 1;
    Quad *q = &quad;
    float sn;
    float cs;

    { int a = t->frames; fsca(a * 5 << 18, &sn, &cs); }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            q->x = j * 320.0f;
            q->y = i * 240.0f;
            q->z = 0.001f;
            q->w = 320.0f;
            q->h = 240.0f;
            q->u = 256;
            q->v = 256;
            q->tex = s->tex[n];
            q->palette = 16;
            q->brightness = sn * 0.5f + 0.5f;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_palette_sprite(q);
            n++;
        }
    }
    t->frames++;
}

void opening_draw_cervantes_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int n = 0;
    Quad *q = &quad;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            q->x = j * 320.0f;
            q->y = i * 240.0f;
            q->z = 0.001f;
            q->w = 320.0f;
            q->h = 240.0f;
            q->u = 256;
            q->v = 256;
            q->tex = s->tex[n];
            q->palette = 16;
            q->brightness = 1.0f;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_palette_sprite(q);
            n++;
        }
    }
    t->frames++;
}

void opening_draw_first_texture_task(void)
{
    Sprite spr;
    Task *t = self();
    SceneState *s = &g_opening_state;
    Sprite *q = &spr;

    q->x = 0.0f;
    q->y = 0.0f;
    q->z = 0.001f;
    q->w = 640.0f;
    q->h = 480.0f;
    q->u = 256;
    q->v = 256;
    q->tex = s->tex[0];
    q->brightness = 1.0f;
    q->alpha = -1;
    q->rotation = 0;
    render_draw_sprite(q);
    t->frames++;
}

void opening_draw_second_texture_task(void)
{
    Sprite spr;
    Task *t = self();
    SceneState *s = &g_opening_state;
    Sprite *q = &spr;

    q->x = 0.0f;
    q->y = 0.0f;
    q->z = 0.001f;
    q->w = 640.0f;
    q->h = 480.0f;
    q->tex = s->tex[1];
    q->rotation = 0;
    q->alpha = -1;
    q->u = 256;
    q->v = 256;
    q->brightness = 1.0f;
    render_draw_sprite(q);
    t->frames++;
}
