/* @unit 8c0dd100-8c0de000 -round=zero -speed */
/* Opening: the tasks that draw the backgrounds of the character scenes. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define TILE_WIDTH 320.0f
#define TILE_HEIGHT 240.0f
#define TILE_TEXTURE_SIZE 256
#define TILE_PALETTE 16
#define SMALL_TILE 128.0f
#define SMALL_TEXTURE_SIZE 128
#define MAXI_FADE_FRAMES 130
#define SIEGFRIED_FADE_FRAMES 72
#define GRASS_COLOR 0xFFBBBBBB
#define GRASS_GLOW_COLOR 0xFF556666

#define BACKDROP_DEPTH 0.001f /* behind everything else */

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
extern void texture_create_uv_grid(int *out, int a, int b, int c, int d, int e, int f, int g, int h,
                                   int i, int j, int k, int l);

void opening_spawn_hill_background_task(void)
{
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int work_top = scene->work_top;
    Texture *texture = &g_texture_table[scene->tex[0]];
    int uv_table;
    int i;

    if (task->frames == 0) {
        texture_create_uv_grid(&uv_table, work_top, 16, 64, 62, 0, 2, 4, 256, 256, 0, 2, 0);
        for (i = 0; i < 2; i++) {
            SpriteTask *sprite_task =
                (SpriteTask *)task_create(SC_TASK_KIND_SPRITE_3, 1, opening_animate_hill_layer_task,
                                          g_opening_background_tile_task_name);
            SpriteWork *w = &sprite_task->w;

            sprite_task->x = SC_SCREEN_CENTER_X - (i == 1) * 33.0f;
            sprite_task->y = SC_SCREEN_CENTER_Y;
            sprite_task->z = (i * 0.2f + 1.0f) * 0.00001f;
            sprite_task->pos_w = 1.0f;
            sprite_task->layer = i;
            w->x = i * 100.0f + SC_SCREEN_CENTER_X;
            w->y = i * 100.0f + SC_SCREEN_CENTER_X;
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
            w->uv = uv_table;
            w->parameter = SC_PCW_SPRITE_OFFSET_COLOR;
            w->isp = SC_ISP_SPRITE_GEQUAL;
            w->tsp = (i == 0 ? 0x20000000 : SC_BLEND_ADD) | 0x0091A0ED;
            w->texture = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format;
            if (i == 0) {
                w->color = w->base_color = GRASS_COLOR;
                w->offset_color = 0;
            } else {
                w->color = w->base_color = GRASS_GLOW_COLOR;
                w->offset_color = 1029;
            }
            w->frame_step = (rand() & SC_RAND_MAX) * (0.1f / 32767.0f) + i * 0.1f + 0.38f;
            w->frame_time = rand_lfsr_unit() * 32.0f;
        }
    }
    task->frames++;
}

void opening_draw_astaroth_background_task(void)
{
    Sprite quad;
    int i;
    int j;
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    Sprite *tile = &quad;
    float scroll = (unsigned int)task->frames / 4.0f;
    int tile_index = 0;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            tile->x = j * TILE_WIDTH;
            tile->y = i * 320.0f + scroll - 160.0f;
            tile->z = BACKDROP_DEPTH;
            tile->w = TILE_WIDTH;
            tile->h = 320.0f;
            tile->u = TILE_TEXTURE_SIZE;
            tile->v = TILE_TEXTURE_SIZE;
            tile->tex = scene->tex[tile_index];
            tile->brightness = 1.0f;
            tile->alpha = -1;
            tile->rotation = 0;
            render_draw_sprite(tile);
            tile_index++;
        }
    }
    task->frames++;
}

void opening_draw_voldo_background_task(void)
{
    Quad quad;
    Task *task = g_task_current;
    int i;
    float bright;
    SceneState *scene = &g_opening_state;
    int j;
    int tile_index = 0;
    float y = (unsigned int)task->frames / 8.0f;
    Quad *tile = &quad;

    bright = 0.4f > 0.5f * math_sin_turns((unsigned int)task->frames / 799.0f) +
                         0.15f * math_sin_turns(task->wait / 10.0f) + 0.5f
                 ? 0.4f
                 : 0.5f * math_sin_turns((unsigned int)task->frames / 799.0f) +
                       0.15f * math_sin_turns(task->wait / 10.0f) + 0.5f;
    bright = bright > 1.0f ? 1.0f : bright;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            tile->x = j * TILE_WIDTH;
            tile->y = i * TILE_HEIGHT + y;
            tile->z = BACKDROP_DEPTH;
            tile->w = TILE_WIDTH;
            tile->h = TILE_HEIGHT;
            tile->u = TILE_TEXTURE_SIZE;
            tile->v = TILE_TEXTURE_SIZE;
            tile->tex = scene->tex[tile_index];
            tile->palette = TILE_PALETTE;
            tile->brightness = bright;
            tile->alpha = -1;
            tile->rotation = 0;
            render_draw_palette_sprite(tile);
            tile_index++;
        }
    }
    task->frames++;
}

void opening_draw_rock_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int tile_index = 0;
    Quad *tile = &quad;
    int drop;

    {
        unsigned int frames = task->frames;
        drop = frames * (240.0f / 17.0f);
    }
    if (drop > 479.0f)
        drop = 480;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            tile->x = j * TILE_WIDTH;
            tile->y = i * TILE_HEIGHT + drop - 480.0f;
            tile->z = BACKDROP_DEPTH;
            tile->w = TILE_WIDTH;
            tile->h = TILE_HEIGHT;
            tile->u = TILE_TEXTURE_SIZE;
            tile->v = TILE_TEXTURE_SIZE;
            tile->tex = scene->tex[tile_index];
            tile->palette = TILE_PALETTE;
            tile->brightness = 1.0f;
            tile->alpha = -1;
            tile->rotation = 0;
            render_draw_palette_sprite(tile);
            tile_index++;
        }
    }
    task->frames++;
}

void opening_draw_maxi_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int tile_index = 0;
    Quad *tile = &quad;
    float bright;
    unsigned int frames = task->frames;

    if (frames < MAXI_FADE_FRAMES) {
        float elapsed = (unsigned int)task->frames;
        bright = elapsed * (1.0f / MAXI_FADE_FRAMES);
    } else
        bright = 1.0f;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            tile->x = j * 240.0f + 80.0f;
            tile->y = i * TILE_HEIGHT;
            tile->z = BACKDROP_DEPTH;
            tile->w = 240.0f;
            tile->h = TILE_HEIGHT;
            tile->u = TILE_TEXTURE_SIZE;
            tile->v = TILE_TEXTURE_SIZE;
            tile->tex = scene->tex[tile_index];
            tile->palette = TILE_PALETTE;
            tile->brightness = bright;
            tile->alpha = -1;
            tile->rotation = 0;
            render_draw_palette_sprite(tile);
            tile_index++;
        }
    }
    task->frames++;
}

void opening_draw_siegfried_background_task(void)
{
    Sprite quad;
    FadeRect rect;
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    Sprite *tile = &quad;
    int frame = task->frames;
    FadeRect *fade_rect = &rect;
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 5; j++) {
            tile->x = j * SMALL_TILE;
            tile->y = i * SMALL_TILE;
            tile->z = BACKDROP_DEPTH;
            tile->w = SMALL_TILE;
            tile->h = SMALL_TILE;
            tile->u = SMALL_TEXTURE_SIZE;
            tile->v = SMALL_TEXTURE_SIZE;
            tile->tex = scene->tex[0];
            tile->brightness = 1.0f;
            tile->alpha = -1;
            tile->rotation = 0;
            render_draw_sprite(tile);
        }
    }
    if (frame < SIEGFRIED_FADE_FRAMES) {
        fade_rect->x = 0.0f;
        fade_rect->y = TASK_FRAMES(task) * 6.8571428f;
        fade_rect->h = 100.001f;
        fade_rect->z = 640.0f;
        fade_rect->w = 480.0f;
        g_opening_gradient_colors[0] = SC_COLOR_BLACK;
        g_opening_gradient_colors[1] = SC_COLOR_BLACK;
        g_opening_gradient_colors[2] = SC_COLOR_BLACK;
        g_opening_gradient_colors[3] = SC_COLOR_BLACK;
        render_gradient_box(fade_rect, g_opening_gradient_colors, SC_LIST_OPAQUE, 0);
    }
    task->frames++;
}

void opening_draw_taki_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int tile_index = 0;
    Quad *tile = &quad;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            tile->x = j * TILE_WIDTH;
            tile->y = i * TILE_HEIGHT;
            tile->z = BACKDROP_DEPTH;
            tile->w = TILE_WIDTH;
            tile->h = TILE_HEIGHT;
            tile->u = TILE_TEXTURE_SIZE;
            tile->v = TILE_TEXTURE_SIZE;
            tile->tex = scene->tex[tile_index];
            tile->palette = TILE_PALETTE;
            tile->brightness = 1.0f;
            tile->alpha = -1;
            tile->rotation = 0;
            render_draw_palette_sprite(tile);
            tile_index++;
        }
    }
    task->frames++;
}

void opening_draw_ivy_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int tile_index = 1;
    Quad *tile = &quad;
    float sine;
    float cosine;

    {
        int frames = task->frames;
        fsca(frames * 5 << 18, &sine, &cosine);
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            tile->x = j * TILE_WIDTH;
            tile->y = i * TILE_HEIGHT;
            tile->z = BACKDROP_DEPTH;
            tile->w = TILE_WIDTH;
            tile->h = TILE_HEIGHT;
            tile->u = TILE_TEXTURE_SIZE;
            tile->v = TILE_TEXTURE_SIZE;
            tile->tex = scene->tex[tile_index];
            tile->palette = TILE_PALETTE;
            tile->brightness = sine * 0.5f + 0.5f;
            tile->alpha = -1;
            tile->rotation = 0;
            render_draw_palette_sprite(tile);
            tile_index++;
        }
    }
    task->frames++;
}

void opening_draw_cervantes_background_task(void)
{
    Quad quad;
    int i;
    int j;
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int tile_index = 0;
    Quad *tile = &quad;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            tile->x = j * TILE_WIDTH;
            tile->y = i * TILE_HEIGHT;
            tile->z = BACKDROP_DEPTH;
            tile->w = TILE_WIDTH;
            tile->h = TILE_HEIGHT;
            tile->u = TILE_TEXTURE_SIZE;
            tile->v = TILE_TEXTURE_SIZE;
            tile->tex = scene->tex[tile_index];
            tile->palette = TILE_PALETTE;
            tile->brightness = 1.0f;
            tile->alpha = -1;
            tile->rotation = 0;
            render_draw_palette_sprite(tile);
            tile_index++;
        }
    }
    task->frames++;
}

void opening_draw_first_texture_task(void)
{
    Sprite sprite;
    Task *task = self();
    SceneState *scene = &g_opening_state;
    Sprite *picture = &sprite;

    picture->x = 0.0f;
    picture->y = 0.0f;
    picture->z = BACKDROP_DEPTH;
    picture->w = SC_SCREEN_WIDTH_F;
    picture->h = SC_SCREEN_HEIGHT_F;
    picture->u = TILE_TEXTURE_SIZE;
    picture->v = TILE_TEXTURE_SIZE;
    picture->tex = scene->tex[0];
    picture->brightness = 1.0f;
    picture->alpha = -1;
    picture->rotation = 0;
    render_draw_sprite(picture);
    task->frames++;
}

void opening_draw_second_texture_task(void)
{
    Sprite sprite;
    Task *task = self();
    SceneState *scene = &g_opening_state;
    Sprite *picture = &sprite;

    picture->x = 0.0f;
    picture->y = 0.0f;
    picture->z = BACKDROP_DEPTH;
    picture->w = SC_SCREEN_WIDTH_F;
    picture->h = SC_SCREEN_HEIGHT_F;
    picture->tex = scene->tex[1];
    picture->rotation = 0;
    picture->alpha = -1;
    picture->u = TILE_TEXTURE_SIZE;
    picture->v = TILE_TEXTURE_SIZE;
    picture->brightness = 1.0f;
    render_draw_sprite(picture);
    task->frames++;
}
