/* @unit 8c0dbfc0-8c0dc9e0 -round=zero -speed */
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
    char rising;
    signed char target_frame;
    float height;
} SpriteWork;

typedef struct {
    char pad_00[0x20];
    float x, y, z;
    float pos_w;
    char pad_30[8];
    int param;
    int frames;
    SpriteWork w;
} SpriteTask;

extern Texture g_texture_table[];
extern char g_opening_grass_task_name[];
extern int rand(void);
extern float rand_lfsr_unit(void);
extern void opening_animate_grass_task(void);
extern int texture_create_uv_grid(int *out, int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l);

void opening_spawn_grass_task(void)
{
    Task *t;
    SceneState *s;
    int a;
    Texture *tex;
    int h;
    int i;
    int o0;
    float p0;
    int o1;
    float p1;
    int o2;

    if (0) /* SHC regalloc barrier */
        h = s->work_top;
    t = g_task_current;
    s = &g_opening_state;
    a = s->work_top;
    tex = &g_texture_table[s->tex[4]];
    if (t->frames == 0) {
        for (i = 0; i < 48; i++) {
            SpriteTask *q;
            SpriteWork *w;
            float y;
            float b;
            float d;
            float e;
            int c;
            unsigned int col;
            a = texture_create_uv_grid(&h, a, 16, 64, 62, 0, 2, 4, 256, 256, 0, 2, 0);
            y = rand_lfsr_unit() * 16.0f;
            q = (SpriteTask *)task_create(3, 1, opening_animate_grass_task, g_opening_grass_task_name);
            w = &q->w;
            q->x = rand_lfsr_unit() * 640.0f;
            q->y = 530.0f - y;
            q->z = i * 0.1f + 100.0f;
            q->pos_w = 1.0f;
            q->frames = 0;
            w->height = y;
            w->x = 32.0f;
            w->y = y + 32.0f;
            w->w = 1.0f;
            w->h = 1.0f;
            w->scale = 1.0f;
            w->image = 2;
            w->reload = 0;
            w->low = 0;
            w->turn = 0;
            w->wide = 0;
            w->frame = 0;
            w->head = &w->parameter;
            w->uv = h;
            b = 0.6f + rand_lfsr_unit() * (i * 0.015f + 0.4f);
            if (1.0f > b)
                d = b;
            else
                d = 1.0f;
            c = (int)(d * 255.0f > 2147483648.0f ? d * 255.0f + -4294967296.0f : d * 255.0f);
            col = c << 16 | c << 8 | c | 0xDD000000;
            w->parameter = 0xA0840009;
            w->isp = 0xCA400000;
            w->tsp = 0x9491A0ED;
            w->texture = (tex->address >> 3 & 0x1FFFFF) | tex->format | 0x2400000;
            w->color = w->base_color = col;
            w->offset_color = 0;
            w->frame_step = (rand() & 0x7FFF) * (0.3f / 32767.0f) + 0.2f;
            w->frame_time = (int)(rand_lfsr_unit() * 16.0f);
            w->target_frame = (int)(rand_lfsr_unit() * 8.0f) + 8;
            if (w->target_frame > w->frame_time)
                w->rising = 1;
            else
                w->rising = 0;
            if (0) /* SHC regalloc barrier */
                w->offset_color = c;
        }
        if (0) /* SHC regalloc barrier */
            *(float *)tex = 0.6f;
        if (0) { /* SHC regalloc barrier */
            o0 = h;
            o0 = h;
            o1 = h;
            o1 = h;
            h = o0;
            h = o0;
            h = o0;
            h = o1;
            h = o1;
            h = o1;
        }
        if (0) { /* SHC regalloc barrier */
            o2 = h;
            h = o2;
            h = o2;
        }
        if (0) { /* SHC regalloc barrier */
            p0 = *(float *)&h;
            p0 = *(float *)&h;
            p1 = *(float *)&h;
            rand_lfsr_unit();
            *(float *)&h = p0;
            *(float *)&h = p0;
            *(float *)&h = p1;
            *(float *)&h = p1;
        }
    }
    if (0) /* SHC regalloc barrier */
        h++;
    while (0) ; /* SHC regalloc barrier */
    t->frames++;
}

void opening_animate_lizardman_tile_task(void)
{
    SpriteWork *w = (SpriteWork *)g_task_current_work;
    float f = w->frame_time;
    int n;

    f += w->frame_step;
    n = f;
    n %= 16;
    if (f >= 32.0f)
        f -= 32.0f;
    w->frame_time = f;
    w->turn = 0;
    w->frame = n;
}
