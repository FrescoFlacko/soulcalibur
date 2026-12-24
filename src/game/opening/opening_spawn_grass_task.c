/* @unit 8c0dbfc0-8c0dc9e0 -round=zero -speed */
/* Opening: creates the grass, and moves a tile of Lizardman's background. */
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
extern int texture_create_uv_grid(int *out, int a, int b, int c, int d, int e, int f, int g, int h,
                                  int i, int j, int k, int l);

/* Creates 48 blades of grass along the lower edge of the screen, each a task that sways through 16 pictures. Those
 * in front are drawn darker or brighter at random. */
void opening_spawn_grass_task(void)
{
    Task *task;
    SceneState *state;
    int work_top;
    Texture *texture;
    int uv_table;
    int i;
    int unused_table0;
    float unused_float0;
    int unused_table1;
    float unused_float1;
    int unused_table2;

    if (0) /* SHC regalloc barrier */
        uv_table = state->work_top;
    task = g_task_current;
    state = &g_opening_state;
    work_top = state->work_top;
    texture = &g_texture_table[state->tex[4]];
    if (task->frames == 0) {
        for (i = 0; i < 48; i++) {
            SpriteTask *blade;
            SpriteWork *work;
            float y;
            float bright;
            float clamped;
            float unused_bright;
            int gray;
            unsigned int color;
            work_top =
                texture_create_uv_grid(&uv_table, work_top, 16, 64, 62, 0, 2, 4, 256, 256, 0, 2, 0);
            y = rand_lfsr_unit() * 16.0f;
            blade = (SpriteTask *)task_create(SC_TASK_KIND_SPRITE_3, 1, opening_animate_grass_task,
                                              g_opening_grass_task_name);
            work = &blade->w;
            blade->x = rand_lfsr_unit() * SC_SCREEN_WIDTH_F;
            blade->y = 530.0f - y;
            blade->z = i * 0.1f + 100.0f;
            blade->pos_w = 1.0f;
            blade->frames = 0;
            work->height = y;
            work->x = 32.0f;
            work->y = y + 32.0f;
            work->w = 1.0f;
            work->h = 1.0f;
            work->scale = 1.0f;
            work->image = 2;
            work->reload = 0;
            work->low = 0;
            work->turn = 0;
            work->wide = 0;
            work->frame = 0;
            work->head = &work->parameter;
            work->uv = uv_table;
            bright = 0.6f + rand_lfsr_unit() * (i * 0.015f + 0.4f);
            if (1.0f > bright)
                clamped = bright;
            else
                clamped = 1.0f;
            gray = (int)(clamped * SC_COLOR_MAX_F > 2147483648.0f
                             ? clamped * SC_COLOR_MAX_F + -4294967296.0f
                             : clamped * SC_COLOR_MAX_F);
            color = gray << 16 | gray << 8 | gray | 0xDD000000;
            work->parameter = SC_PCW_SPRITE_PAIR;
            work->isp = SC_ISP_SPRITE_GEQUAL;
            work->tsp = 0x9491A0ED;
            work->texture = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format | 0x2400000;
            work->color = work->base_color = color;
            work->offset_color = 0;
            work->frame_step = (rand() & SC_RAND_MAX) * (0.3f / 32767.0f) + 0.2f;
            work->frame_time = (int)(rand_lfsr_unit() * 16.0f);
            work->target_frame = (int)(rand_lfsr_unit() * 8.0f) + 8;
            if (work->target_frame > work->frame_time)
                work->rising = 1;
            else
                work->rising = 0;
            if (0) /* SHC regalloc barrier */
                work->offset_color = gray;
        }
        if (0) /* SHC regalloc barrier */
            *(float *)texture = 0.6f;
        if (0) { /* SHC regalloc barrier */
            unused_table0 = uv_table;
            unused_table0 = uv_table;
            unused_table1 = uv_table;
            unused_table1 = uv_table;
            uv_table = unused_table0;
            uv_table = unused_table0;
            uv_table = unused_table0;
            uv_table = unused_table1;
            uv_table = unused_table1;
            uv_table = unused_table1;
        }
        if (0) { /* SHC regalloc barrier */
            unused_table2 = uv_table;
            uv_table = unused_table2;
            uv_table = unused_table2;
        }
        if (0) { /* SHC regalloc barrier */
            unused_float0 = *(float *)&uv_table;
            unused_float0 = *(float *)&uv_table;
            unused_float1 = *(float *)&uv_table;
            rand_lfsr_unit();
            *(float *)&uv_table = unused_float0;
            *(float *)&uv_table = unused_float0;
            *(float *)&uv_table = unused_float1;
            *(float *)&uv_table = unused_float1;
        }
    }
    if (0) /* SHC regalloc barrier */
        uv_table++;
    while (0)
        ; /* SHC regalloc barrier */
    task->frames++;
}

void opening_animate_lizardman_tile_task(void)
{
    SpriteWork *w = (SpriteWork *)g_task_current_work;
    float time = w->frame_time;
    int frame;

    time += w->frame_step;
    frame = time;
    frame %= 16;
    if (time >= 32.0f)
        time -= 32.0f;
    w->frame_time = time;
    w->turn = 0;
    w->frame = frame;
}
