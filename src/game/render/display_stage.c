/* @unit 8c041740-8c0421c0 -round=zero -speed */
/* Sets up the display, and unpacks a stage with its textures and mipmaps. */
#include "game/sc_ui_defs.h"

#define TEXTURE_PCW 0x808c000e /* header of a textured model strip */
#define TEXTURE_ISP 0x9b800000
#define TEXTURE_UV16 0x400000 /* the strip has packed texture coordinates */
#define TEXTURE_TSP 0xe07024ed
#define POINT_AREA 0xa000 /* bytes for transformed points */
#define RED5_MAX 31.0f
#define GREEN6_MAX 63.0f
#define VERTEX_BUFFER_SIZE 0x34000
#define STAGE_VERSION 0x422
#define STAGE_VERSION_EXTRA 0x1422 /* with a list of extra parts */

typedef struct {
    char b[40];
} VertexBuffer;

extern int g_vertex_buffer_desc;
extern void kmStopDisplayFrameBuffer(void);
extern void kmDiscardVertexBuffer(int *p);
extern void kmSetSystemConfiguration(void *p);

void render_debug_print_stub()
{
}

void render_shutdown_display(void)
{
    kmStopDisplayFrameBuffer();
    kmDiscardVertexBuffer(&g_vertex_buffer_desc);
}

typedef struct {
    int size;
    int flags;
    VertexBuffer **bufs;
    int num;
    int unk_10;
    unsigned int unk_14;
    int unk_18;
    int size2;
    void *vb;
    int addr;
    int vertex_buffer_size;
    float opaque_percent;
    float opaque_modifier_percent;
    float translucent_percent;
    float translucent_modifier_percent;
    float punch_through_percent;
    int pad_40[7];
    int unk_5C;
} Config;
typedef struct {
    int kind;
    int unk_04;
    int unk_08;
    int width;
    int height;
    int size;
    int flags;
    int address;
    int unk_20;
    int unk_24;
    int pcw;
    int isp_tsp;
    int tsp;
    int tcw;
    int unk_38, unk_3C;
} Tex;
typedef struct {
    float width, height, x, y, view_scale, angle, scale_x, scale_y, effect_depth;
} View;
typedef struct {
    char unk_00[130];
    unsigned char shade, alpha; /* 0x82 */
    char unk_84[0x12C];
} Skin;
typedef struct {
    int strips, points, unk_08[6];
} StageGroup;
typedef struct Stage {
    int unk_00[3];
    unsigned char wallCount, lights, parts, extras; /* 0x0C */
    int walls, unk_14, spots; /* 0x10 */
    unsigned short groups, version; /* 0x1C */
    StageGroup group[1]; /* 0x20 */
    int unk_40[6];
    float depth; /* 0x58 */
} Stage;
typedef struct {
    View view;
    struct Stage *stage; /* 0x24 */
    char *extra, *spots, *walls; /* 0x28 */
    int models, unk_38;
    short lights, wallCount, extras, unk_42; /* 0x3C */
    short texture_count, textures, draw_mask, object_mode;
    char *points, *lit; /* 0x4C */
    char pad_054[0x180];
    float base_matrix[16]; /* 0x1D4 */
    int blend; /* 0x214 */
    int pad_218[4];
    int color, unk_22C, unk_230; /* 0x228 */
    Skin skins[2]; /* 0x234 */
    char pad_594[0x100];
    Config config; /* 0x694 */
    char pad_6F4[0x20];
    VertexBuffer vb[2]; /* 0x714 */
    Tex tex[24]; /* 0x764 */
    Tex surface[8]; /* 0xD64 */
    Tex skin[2]; /* 0xF64 */
    Tex face[2]; /* 0xFE4 */
    int word[4]; /* 0x1064 */
    float u, v, depth; /* 0x1074 */
    float matrix[16]; /* 0x1080 */
    int pad_10C0[3];
    VertexBuffer picture[16]; /* 0x10CC */
} Display;
extern Display g_render_state;

char *render_init_kamui(char *heap)
{
    Config *config = &g_render_state.config; /* unused, but affects code generation */
    VertexBuffer *bufs[2];

    bufs[0] = &g_render_state.vb[0];
    bufs[1] = &g_render_state.vb[1];
    g_render_state.config.size = 96;
    g_render_state.config.flags = 17;
    g_render_state.config.bufs = bufs;
    g_render_state.config.num = 2;
    g_render_state.config.unk_18 = g_render_state.config.unk_14 = g_render_state.config.unk_10 = 0;
    g_render_state.config.vb = &g_vertex_buffer_desc;
    g_render_state.config.size2 = 0x135400;
    g_render_state.config.addr = (((int)heap + 31) & 0x0fffffe0) | 0xa0000000;
    g_render_state.config.vertex_buffer_size = VERTEX_BUFFER_SIZE;
    g_render_state.config.opaque_percent = 0.0f;
    g_render_state.config.opaque_modifier_percent = 35.0f;
    g_render_state.config.translucent_percent = 60.0f;
    g_render_state.config.translucent_modifier_percent = 0.0f;
    g_render_state.config.punch_through_percent = 5.0f;
    g_render_state.config.unk_5C = 32;
    kmSetSystemConfiguration(&g_render_state.config);
    return heap + 0xd0000;
}

void render_build_texture_params(Tex *texture, int flag)
{
    int w = texture->width, u, height, v;

    for (u = 0; w >>= 1; u++)
        ;
    u -= 3;
    height = texture->height;
    for (v = 0; height >>= 1; v++)
        ;
    v -= 3;
    texture->pcw = TEXTURE_PCW;
    texture->isp_tsp = TEXTURE_ISP;
    texture->tsp = v << 3 | u | 0xe07024c0;
    texture->tcw = (unsigned int)texture->address >> 3 & SC_TCW_ADDRESS;
    if (flag & 1) {
        texture->pcw |= 1;
        texture->isp_tsp |= TEXTURE_UV16;
    }
    if (texture->flags == 5)
        texture->tcw |= 0x80000000;
}

void render_split_texture_sheet(Tex *part, Tex *source, int size, int flag)
{
    int bytes = size * size * 2;
    int left = source->size, addr = source->address;

    while (left > 0) {
        part->kind = source->kind;
        part->unk_04 = source->kind;
        part->unk_08 = source->kind;
        part->height = size;
        part->width = size;
        part->size = bytes;
        part->flags = source->flags;
        part->address = addr;
        part->unk_20 = source->unk_20;
        part->unk_24 = source->unk_24;
        part->pcw = TEXTURE_PCW;
        part->isp_tsp = TEXTURE_ISP;
        part->tsp = TEXTURE_TSP;
        part->tcw = ((unsigned int)part->address >> 3 & SC_TCW_ADDRESS) |
                    (source->flags == 5 ? 0x80000000 : 0);
        if (flag & 1) {
            part->pcw |= 1;
            part->isp_tsp |= TEXTURE_UV16;
        }
        part = (Tex *)((char *)part + 64);
        addr += bytes;
        left -= bytes;
    }
}

typedef struct {
    int body, weapon, shadow, body_node;
    char pad_0010[8];
    Tex face[2]; /* 0x0018 */
    Tex skin[4]; /* 0x0098 */
    unsigned char body_draw_mode, body_shadow_mode, weapon_draw_mode, weapon_shadow_mode;
    char pad_019C[0x4440];
} Model;

extern Model g_fighter_models[2];
extern char k_msg_render_wl_sd_error[], k_msg_render_rm_sd_error[];
extern void kmSetAutoSortMode(int on);
extern void kmSetCheapShadowMode(int level);
extern void kmAdjustDisplayCenter(int a, int b);
extern float tanf(float angle);
extern int kmCreateTextureSurface(void *surface, int width, int height, int kind);

/* Prepares the display and its pictures. Returns the memory left. */
char *render_init_display(int heap)
{
    Display *draw = &g_render_state;
    View *view;
    Model *model;
    char *left;
    float half;
    int error;

    left = render_init_kamui((char *)heap);
    kmSetAutoSortMode(1);
    kmSetCheapShadowMode(160);
    kmAdjustDisplayCenter(0, 0);
    view = &draw->view;
    half = 320.0f;
    view->angle = 55.0f;
    view->view_scale = half / tanf(0.4799655f);
    view->effect_depth = 1.0f;
    draw->view.width = SC_SCREEN_WIDTH_F;
    draw->view.height = SC_SCREEN_HEIGHT_F;
    draw->view.x = half;
    draw->view.y = SC_SCREEN_CENTER_Y;
    draw->object_mode = 0;
    draw->draw_mask = 0;
    draw->stage = 0;
    draw->points = (char *)((int)left + SC_ALIGN_32 & ~SC_ALIGN_32);
    left += POINT_AREA;
    draw->lit = (char *)((int)left + SC_ALIGN_32 & ~SC_ALIGN_32);
    left += POINT_AREA;
    error = kmCreateTextureSurface(draw->surface, 1024, 1024, 0x103);
    if (error) {
        for (;;)
            render_debug_print_stub(k_msg_render_wl_sd_error);
    }
    render_split_texture_sheet(&draw->tex[2], draw->surface, 256, 1);
    for (heap = 0; heap < 2; heap++) {
        error = kmCreateTextureSurface(&draw->tex[heap], 256, 256, 0x203);
        if (error) {
            for (;;)
                render_debug_print_stub(k_msg_render_rm_sd_error);
        }
        render_build_texture_params(&draw->tex[heap], 0);
        draw->surface[heap + 1] = draw->tex[heap];
    }
    if (0)
        draw->stage = 0; /* SHC regalloc barrier */
    model = g_fighter_models;
    for (heap = 0; heap < 2; heap++, model++) {
        model->body_node = model->body = model->weapon = 0;
        model->body_draw_mode = model->body_shadow_mode = model->weapon_draw_mode =
            model->weapon_shadow_mode = 0;
        kmCreateTextureSurface(&draw->face[heap], 512, 256, SC_TEXTURE_YUV);
        render_split_texture_sheet(model->face, &draw->face[heap], 256, 0);
        kmCreateTextureSurface(&draw->skin[heap], 512, 512, 0x103);
        render_split_texture_sheet(model->skin, &draw->skin[heap], 256, 0);
    }
    kmCreateTextureSurface(&draw->surface[3], 512, 256, SC_TEXTURE_YUV);
    render_split_texture_sheet(&draw->tex[18], &draw->surface[3], 256, 0);
    draw->texture_count = 19;
    for (heap = 0; heap < 15; heap++)
        kmCreateTextureSurface(&draw->picture[heap], 256, 256, SC_TEXTURE_PALETTE_4BIT);
    kmCreateTextureSurface(&draw->picture[15], 128, 128, 256);
    if (0)
        left++; /* SHC regalloc barrier */
    return left;
}

/* Averages each run of `run` pixels (5:6:5) into one. */
void render_average_pixels_565(unsigned short *to, unsigned short *from, unsigned int count,
                               unsigned int run)
{
    float red, blue, y, green;
    float scale;
    int k;
    unsigned int i;

    scale = 1.0f / (int)run;
    i = 0;
    while (i < count) {
        red = green = blue = 0.0f;
        k = 0;
        while (k < run) {
            int pixel = *from++;

            red += 31 & (pixel >> 11);
            green += (pixel >> 5) & 63;
            blue += pixel & 31;
            if (0) /* SHC regalloc barrier */
                *from = 31;
            k = k + 1;
        }
        red = scale * red + 0.5f;
        if (red > RED5_MAX)
            red = RED5_MAX;
        y = green * scale + 0.5f;
        if (y > GREEN6_MAX)
            y = GREEN6_MAX;
        if (0) { /* SHC regalloc barrier */
            red = 0.5f;
            *(float *)to = GREEN6_MAX;
        }
        green = 0.5f + scale * blue;
        if (green > RED5_MAX)
            green = RED5_MAX;
        *to++ = (int)green | ((int)red << 11 | (int)y << 5);
        i += 1;
        if (0) /* SHC regalloc barrier */
            *(float *)to = GREEN6_MAX;
    }
}

/* Makes the smaller copies of a 256 by 256 picture. */
void render_build_mipmaps(char *to, unsigned short *from)
{
    register int *copy_to;
    register int *copy_from;
    register int copied;
    unsigned short *last;
    to -= 4;
    copy_from = (int *)from;
    copy_to = (int *)(to + 0xaab0);
    for (copied = 0; copied < 0x8000; ++copied)
        *(copy_to++) = *(copy_from++);
    render_average_pixels_565((unsigned short *)(to + 0x2ab0), from, 0x4000, 4);
    render_average_pixels_565((unsigned short *)(to + 0xab0), from, 0x1000, 16);
    render_average_pixels_565((unsigned short *)(to + 0x2b0), from, 0x400, 64);
    render_average_pixels_565((unsigned short *)(to + 0xb0), from, 0x100, 0x100);
    render_average_pixels_565((unsigned short *)(to + 48), from, 64, 0x400);
    render_average_pixels_565((unsigned short *)(to + 16), from, 16, 0x1000);
    render_average_pixels_565((unsigned short *)(to + 8), from, 4, 0x4000);
    render_average_pixels_565(last = (unsigned short *)(to + 6), from, 1, 0x10000);
    *((unsigned short *)(to + 4)) = *last;
}

extern char k_fmt_ignore_stage_data_log[];
extern int lz_decompress(char *from, char *to);
extern void math_mtx_set_scale(float *m, float scale);
extern void kmLoadTexture(Tex *tex, char *data, int a, int b);
extern char *stage_drift_init(char *heap);

/* Unpacks a stage and its pictures. Returns the memory left. */
char *stage_unpack(char *heap, int *file)
{
    Display *draw = &g_render_state;
    char *room;
    char *data, *from;
    Stage *stage;
    StageGroup *group;
    int i, count, size;

    draw->stage = 0;
    draw->object_mode = 0;
    draw->draw_mask = 0;
    draw->spots = 0;
    draw->lights = 0;
    draw->walls = 0;
    draw->wallCount = 0;
    draw->models = 0;
    draw->extras = 0;
    draw->skins[0].shade = draw->skins[1].shade = 0;
    draw->skins[0].alpha = draw->skins[1].alpha = SC_COLOR_MAX;
    draw->blend = 0x400;
    draw->word[0] = draw->tex[0].pcw & ~1;
    draw->word[1] = draw->tex[0].isp_tsp | 0x4000000;
    draw->word[2] = draw->tex[0].tsp & 0xff2ff0ff | 0x400000;
    draw->word[3] = draw->tex[0].tcw;
    math_mtx_set_scale(draw->base_matrix, 1.0f);
    math_mtx_set_scale(draw->matrix, 1.0f);
    draw->v = 0.0f;
    draw->u = 0.0f;
    draw->matrix[14] = 0.0f;
    draw->matrix[12] = 0.0f;
    draw->matrix[13] = -0.5f;
    draw->color = 0xffffff;
    draw->unk_22C = 0;
    draw->unk_230 = 0;
    room = (char *)((int)heap + SC_ALIGN_32 & ~SC_ALIGN_32);
    draw->textures = count = *file - 1;
    for (i = 0; i < count; i++) {
        from = (char *)file + *(int *)((i + 2) * 4 + (int)file);
        data = from;
        if (draw->tex[i].tcw & 0x80000000)
            render_build_mipmaps(data = room, (unsigned short *)from);
        kmLoadTexture(&draw->tex[i], data, 0, 0);
    }
    stage = (Stage *)heap;
    size = lz_decompress((char *)file + file[1], heap);
    heap += size;
    group = stage->group;
    draw->stage = stage;
    draw->lights = stage->lights;
    draw->wallCount = stage->wallCount;
    draw->extras = stage->extras;
    for (i = 0; i < stage->groups; i++, group++) {
        group->strips += (int)stage;
        group->points += (int)stage;
    }
    if (draw->wallCount)
        draw->walls = (char *)stage + stage->walls;
    if (draw->lights)
        draw->spots = (char *)stage + stage->spots;
    draw->depth = stage->depth;
    if (stage->version == STAGE_VERSION) {
        if (draw->extras)
            draw->extra = (char *)&stage->group[stage->parts];
    } else if (stage->version == STAGE_VERSION_EXTRA) {
        if (draw->extras)
            draw->extra = (char *)&stage->group[stage->parts] + 128;
        heap = stage_drift_init(heap);
    } else {
        render_debug_print_stub(k_fmt_ignore_stage_data_log, stage);
    }
    return heap;
}
