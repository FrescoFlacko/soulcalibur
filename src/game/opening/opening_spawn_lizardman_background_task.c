/* @unit 8c0dc9e0-8c0dd100 -round=zero -speed */
/* Opening: creates the tiles of Lizardman's background, and moves a layer of the hill. */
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
extern int texture_create_uv_grid(int *out, int a, int b, int c, int d, int e, int f, int g, int h,
                                  int i, int j, int k, int l);

void opening_spawn_lizardman_background_task(void)
{
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int work_top = scene->work_top;
    Texture *texture = &g_texture_table[scene->tex[0]];
    int uv_table;
    int i;
    int j;

    if (task->frames == 0) {
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 11; j++) {
                SpriteTask *sprite_task;
                SpriteWork *w;
                work_top = texture_create_uv_grid(&uv_table, work_top, 16, 64, 62, 0, 2, 4, 256,
                                                  256, 0, 2, 0);
                sprite_task = (SpriteTask *)task_create(SC_TASK_KIND_SPRITE_3, 1,
                                                        opening_animate_lizardman_tile_task,
                                                        g_opening_background_tile_task_name);
                w = &sprite_task->w;
                sprite_task->x = j * 64.0f;
                sprite_task->y = i * 64.0f;
                sprite_task->z = 0.00001f;
                sprite_task->pos_w = 1.0f;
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
                w->uv = uv_table;
                w->parameter = 0xA0840089;
                w->isp = SC_ISP_SPRITE_GEQUAL;
                w->tsp = 0x2091A0ED;
                w->texture = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format;
                w->color = w->base_color = 0xFFFFFFFF;
                w->offset_color = 0;
                w->frame_step = (rand() & SC_RAND_MAX) * (0.1f / 32767.0f) + 0.45f;
                w->frame_time = rand_lfsr_unit() * 32.0f;
            }
        }
        if (0) /* SHC regalloc barrier */
            uv_table = 0xA0840089;
        if (0) /* SHC regalloc barrier */
            uv_table++;
        while (0)
            ; /* SHC regalloc barrier */
    }
    task->frames++;
}

void opening_animate_hill_layer_task(void)
{
    SpriteTask *sprite_task = (SpriteTask *)g_task_current;
    SpriteWork *w = (SpriteWork *)g_task_current_work;
    float time = w->frame_time;
    int frame;

    time += w->frame_step;
    frame = time;
    frame %= 16;
    if (time >= 32.0f)
        time -= 32.0f;
    w->frame_time = time;
    w->x += 0.765f;
    w->y += 0.765f;
    sprite_task->y += sprite_task->scroll_up ? -0.5f : 0.5f;
    w->turn = 0;
    w->frame = frame;
}
