/* @unit 8c0dc9e0-8c0dd100 -round=zero -speed */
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
    int scroll_up;
    int frames;
    SpriteWork w;
} SpriteTask;

extern Texture g_texture_table[];
extern char g_opening_background_tile_task_name[];
extern int rand(void);
extern float rand_lfsr_unit(void);
extern void opening_animate_lizardman_tile_task(void);
extern int texture_create_uv_grid(int *out, int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l);

void opening_spawn_lizardman_background_task(void)
{
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int a = s->work_top;
    Texture *tex = &g_texture_table[s->tex[0]];
    int h;
    int i;
    int j;

    if (t->frames == 0) {
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 11; j++) {
                SpriteTask *q;
                SpriteWork *w;
                a = texture_create_uv_grid(&h, a, 16, 64, 62, 0, 2, 4, 256, 256, 0, 2, 0);
                q = (SpriteTask *)task_create(3, 1, opening_animate_lizardman_tile_task, g_opening_background_tile_task_name);
                w = &q->w;
                q->x = j * 64.0f;
                q->y = i * 64.0f;
                q->z = 0.00001f;
                q->pos_w = 1.0f;
                w->x = 32.0f;
                w->y = 32.0f;
                w->w = 1.0f;
                w->h = 1.0f;
                w->scale = 1.0f;
                w->image = 0;
                w->reload = 0;
                w->low = 0;
                w->turn = 0;
                w->wide = 0;
                w->frame = 0;
                w->head = &w->parameter;
                w->uv = h;
                w->parameter = 0xA0840089;
                w->isp = 0xCA400000;
                w->tsp = 0x2091A0ED;
                w->texture = (tex->address >> 3 & 0x1FFFFF) | tex->format;
                w->color = w->base_color = 0xFFFFFFFF;
                w->offset_color = 0;
                w->frame_step = (rand() & 0x7FFF) * (0.1f / 32767.0f) + 0.45f;
                w->frame_time = rand_lfsr_unit() * 32.0f;
            }
        }
        if (0) /* SHC regalloc barrier */
            h = 0xA0840089;
        if (0) /* SHC regalloc barrier */
            h++;
        while (0) ; /* SHC regalloc barrier */
    }
    t->frames++;
}

void opening_animate_hill_layer_task(void)
{
    SpriteTask *t = (SpriteTask *)g_task_current;
    SpriteWork *w = (SpriteWork *)g_task_current_work;
    float f = w->frame_time;
    int n;

    f += w->frame_step;
    n = f;
    n %= 16;
    if (f >= 32.0f)
        f -= 32.0f;
    w->frame_time = f;
    w->x += 0.765f;
    w->y += 0.765f;
    t->y += t->scroll_up ? -0.5f : 0.5f;
    w->turn = 0;
    w->frame = n;
}
