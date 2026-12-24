/* @unit 8c0804e0-8c081620 -round=zero -speed */
/* Creates the fountains with their tops, glows, ripples and streams. */
#include "game/sc_gameplay_defs.h"
typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    char pad_00[48];
    int flags;
} Image;
typedef struct {
    char *data;
    int count;
    int unk_08, unk_0C, unk_10;
} Setup;
typedef struct {
    int unk_00[2];
    int flags;
    int texture;
} Look;
typedef struct {
    Image *image; /* 0x00 */
    int texture;
    char *small; /* 0x08 */
    int unk_0C[3];
    char *stream; /* 0x18 */
    int unk_1C[2];
    char *spray;
    unsigned parameter, isp, tsp, control, colour, offset; /* 0x28 */
    int unk_40[2];
    char *ripple; /* 0x48 */
} Work;
typedef struct {
    int unk_00[3];
    float depth; /* 0x0C */
    float unk_10, angle, unk_18;
    Look *look; /* 0x1C */
    char points, unk_21, unk_22, unk_23;
    Vec4 *ring; /* 0x24 */
    void *colors;
    void *uvs;
    void *strip; /* 0x30 */
    float u, v; /* 0x34 */
    int unk_3C;
    float unk_40, unk_44, unk_48;
    unsigned colour; /* 0x4C */
    char *frames; /* 0x50 */
    float phase, rate; /* 0x54 */
    float glow; /* 0x5C */
    float size[2]; /* 0x60 */
    int index; /* 0x68 */
} Ripple;
typedef struct {
    int unk_00[3];
    float depth; /* 0x0C */
    float unk_10, angle, unk_18;
    Look *look; /* 0x1C */
    char points, unk_21, unk_22, unk_23;
    Vec4 *ring; /* 0x24 */
    void *colors;
    void *uvs;
    void *strip; /* 0x30 */
    float u, v; /* 0x34 */
    int unk_3C;
    float unk_40, unk_44, unk_48;
    int unk_4C;
    char *frames; /* 0x50 */
    float frame, rate; /* 0x54 */
    char *uv; /* 0x5C */
    float scale; /* 0x60 */
    int sways;
} Stream;
typedef struct {
    int unk_00[8];
    float size, unk_24, unk_28, unk_2C, unk_30; /* 0x20 */
    char kind, unk_35, unk_36, flip;
    short unk_38, frame;
    void *part; /* 0x3C */
    char *image; /* 0x40 */
    int index; /* 0x44 */
    struct {
        int parameter, isp;
        unsigned flags;
        int texture;
        unsigned colour;
        int offset, unk_18[2];
    } sprite; /* 0x48 */
    float unk_68, unk_6C, unk_70;
    float red, green, blue; /* 0x74 */
    float bright; /* 0x80 */
    int unk_84[5];
    float angle; /* 0x98 */
    int unk_9C[4];
} FountainTop;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth;
    short id, life;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w; /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    char pad_000000[0x17AFE0];
    char table[1];
} Net;

extern Net *g_work_ram;
extern Task *g_task_current;
extern Setup g_fountain_top_uv_sheet, g_fountain_top_alt_uv_sheet, g_fountain_stream_uv_sheet,
    g_fountain_spray_uv_sheet, g_fountain_ripple_uv_sheet;
extern int g_fountain_top_uv_sheet_count, g_fountain_top_alt_uv_sheet_count,
    g_fountain_stream_uv_sheet_count, g_fountain_spray_uv_sheet_count,
    g_fountain_ripple_uv_sheet_count;
extern Look g_fountain_ripple_ta_params, g_fountain_stream_ta_params;
extern Vec4 g_fountain_positions[4], g_fountain_upper_stream_positions[4],
    g_fountain_lower_stream_positions[4], g_fountain_upper_stream_points[],
    g_fountain_lower_stream_points[], g_fountain_stream_colors[];
extern float g_fountain_angles[4];
extern char g_fountain_ripple_strip[], g_fountain_ripple_uvs[], g_fountain_upper_stream_uvs[],
    g_fountain_lower_stream_uvs[], g_fountain_stream_strip[];
extern char k_task_name_fountain_view[], k_task_name_fountain_ripple[], k_task_name_fountain_top[],
    k_task_name_fountain_top_glow[], k_task_name_fountain_stream_up[],
    k_task_name_fountain_stream_down[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern int archive_get_entry(int file, int index), rand_lfsr(void), rand(void);
extern void texture_load_pal4(int file, int first, int kind, Work *image, char *table);
extern void palette_load(int palette, int first, int count, int mode);
extern void palette_set_brightness(int width, int from, int to);
extern void texture_build_glyph_uvs(Setup *setup, float width, float height);
extern float rand_lfsr_unit(void);
extern void fountain_view_task(void), fountain_ripple_update(void), fountain_top_update(void),
    fountain_top_glow_update(void), fountain_stream_update(void);
#define R() (rand() & 0x7fff)
#define ALIGN(p) ((char *)(((int)(p) + 31) & ~31))

#define RIPPLE_RATE 0.22f
#define RIPPLE_WIDTH 2.3f
#define RIPPLE_HEIGHT 2.1f
#define UPPER_STREAM_RATE 0.73f
#define LOWER_STREAM_RATE 0.68f
#define STREAM_FRAMES 16.0f
#define IMAGE_BANK 19
#define PALETTE_START 320
#define PALETTE_COLORS 16
#define PALETTE_BRIGHTNESS_LEVEL 288
#define FOUNTAIN_TOP_UV_SHEET_COUNT 32
#define FOUNTAINS_SIZE 512.0f
#define FOUNTAIN_TOP_ALT_UV_SHEET_COUNT 32
#define FOUNTAIN_STREAM_UV_SHEET_COUNT 16
#define FOUNTAIN_SPRAY_UV_SHEET_COUNT 9
#define FOUNTAINS_COLOUR 0xeeffffff
#define FOUNTAIN_RIPPLE_UV_SHEET_COUNT 16
#define FOUNTAIN_POSITIONS 4
#define RIPPLE_DEPTH 0.75f
#define RIPPLE_POINTS 24
#define RIPPLE_COLOUR 0xffeefff0
#define GLOW 0.4f
#define FOUNTAIN_ANGLES 4
#define TOP_SIZE 737.99994f
#define TOP_RED 245.0f
#define TOP_GREEN 169.0f
#define TOP_BLUE 163.0f
#define TOP_BRIGHT 160.0f
#define TOP_COLOUR 0xff000000
#define GLOW_RED 255.0f
#define GLOW_GREEN 276.0f
#define GLOW_BLUE 286.0f
#define GLOW_BRIGHT 294.0f
#define ANGLE_OFFSET (-0.4f)
#define FOUNTAIN_UPPER_STREAM_POSITIONS 4
#define STREAM_DEPTH 0.8f
#define STREAM_POINTS 10
#define STREAM_SCALE 1.03f
#define FOUNTAIN_LOWER_STREAM_POSITIONS 4
#define CHILD_Y_OFFSET (-0.9f)
#define FOUNTAINS_STREAM_SCALE 1.02f

/* Creates the four fountains of a stage. It loads the texture and palettes, builds the picture tables in "mem", and
 * then makes for each fountain two ripples, a top with its glow, a stream going up and one coming down. Returns the
 * memory that is still free. */
char *fountains_create(char *mem, int file)
{
    Task *task, *node, *child;
    Work *w;
    char *table, *heap;
    int i, j;
    Vec4 *position, *end;
    float *angle;
    float size;

    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, fountain_view_task, k_task_name_fountain_view);
    w = (Work *)(task + 1);
    /* Texture, palette and one table of picture frames per kind of part. */
    texture_load_pal4(archive_get_entry(file, 1), 1, IMAGE_BANK, w, g_work_ram->table);
    palette_load(archive_get_entry(file, 3), PALETTE_START, PALETTE_COLORS, 0);
    palette_set_brightness(PALETTE_START, PALETTE_COLORS, PALETTE_BRIGHTNESS_LEVEL);
    table = ALIGN(mem);
    mem = table + 512;
    g_fountain_top_uv_sheet_count = FOUNTAIN_TOP_UV_SHEET_COUNT;
    g_fountain_top_uv_sheet.data = table;
    w->small = table;
    size = FOUNTAINS_SIZE;
    texture_build_glyph_uvs(&g_fountain_top_uv_sheet, size, size);
    table = ALIGN(mem);
    mem = table + 512;
    g_fountain_top_alt_uv_sheet_count = FOUNTAIN_TOP_ALT_UV_SHEET_COUNT;
    g_fountain_top_alt_uv_sheet.data = table;
    w->small = table;
    texture_build_glyph_uvs(&g_fountain_top_alt_uv_sheet, 512.0f, 512.0f);
    table = ALIGN(mem);
    mem = table + 256;
    g_fountain_stream_uv_sheet_count = FOUNTAIN_STREAM_UV_SHEET_COUNT;
    g_fountain_stream_uv_sheet.data = table;
    w->stream = table;
    texture_build_glyph_uvs(&g_fountain_stream_uv_sheet, 512.0f, 512.0f);
    table = ALIGN(mem);
    mem = table + 144;
    g_fountain_spray_uv_sheet_count = FOUNTAIN_SPRAY_UV_SHEET_COUNT;
    g_fountain_spray_uv_sheet.data = table;
    w->spray = table;
    texture_build_glyph_uvs(&g_fountain_spray_uv_sheet, 512.0f, 512.0f);
    w->parameter = SC_PVR_TA_SPRITE_STRIPS_2;
    w->isp = SC_PVR_ISP_NO_DEPTH_WRITE;
    w->tsp = w->image->flags | SC_PVR_TSP_ADD;
    w->control = (w->texture & 0xf81fffff) | 0x2800000;
    w->colour = FOUNTAINS_COLOUR;
    w->offset = 0;
    table = ALIGN(mem);
    heap = 256 + table;
    g_fountain_ripple_uv_sheet_count = FOUNTAIN_RIPPLE_UV_SHEET_COUNT;
    g_fountain_ripple_uv_sheet.data = table;
    w->ripple = table;
    texture_build_glyph_uvs(&g_fountain_ripple_uv_sheet, 512.0f, 512.0f);
    g_fountain_ripple_ta_params.flags = w->image->flags | SC_PVR_TSP_ADD;
    g_fountain_ripple_ta_params.texture = w->texture;
    /* Ripples: two per fountain. */
    g_task_current = task;
    for (i = 0; i < FOUNTAIN_POSITIONS; i++) {
        position = &g_fountain_positions[i];
        if (0)
            task->z = 0.22f; /* SHC regalloc barrier: orders the constants */
        for (j = 0; j < 2; j++) {
            Ripple *ripple;

            node = task_create(SC_TASK_KIND_MESH, 1, fountain_ripple_update,
                               k_task_name_fountain_ripple);
            ripple = (Ripple *)(node + 1);
            ripple->index = i;
            node->unk_3C = j;
            node->x = position->x;
            node->y = -1.53f;
            node->z = position->z;
            node->w = 1.0f;
            ripple->depth = RIPPLE_DEPTH;
            ripple->unk_18 = 0.0f;
            ripple->unk_10 = 0.0f;
            ripple->angle = 0.0f;
            ripple->look = &g_fountain_ripple_ta_params;
            ripple->points = RIPPLE_POINTS;
            ripple->unk_21 = 2;
            ripple->unk_22 = 2;
            ripple->ring = (Vec4 *)heap;
            heap = heap + 384;
            ripple->colors = 0;
            ripple->uvs = g_fountain_ripple_uvs;
            ripple->strip = g_fountain_ripple_strip;
            ripple->u = 0.0f;
            ripple->v = 0.0f;
            ripple->unk_40 = 1.0f;
            ripple->unk_44 = 1.0f;
            ripple->unk_48 = 1.0f;
            ripple->unk_23 = 0;
            ripple->colour = RIPPLE_COLOUR;
            ripple->frames = w->ripple;
            ripple->phase = 0.0f;
            ripple->rate = RIPPLE_RATE;
            ripple->size[0] = RIPPLE_WIDTH;
            ripple->size[1] = RIPPLE_HEIGHT;
            if (j != 0)
                ripple->glow = GLOW;
            else
                ripple->glow = 0.0f;
            if (0)
                ripple->depth = 0.75f; /* SHC regalloc barrier: orders the constants */
        }
    }
    g_task_current = 0;
    /* Tops, each with a glow that copies its settings. */
    position = g_fountain_positions;
    for (i = 0; i < FOUNTAIN_ANGLES; i++) {
        FountainTop *top, *glow;
        int flags;

        g_task_current = task;
        node = task_create(SC_TASK_KIND_SPRITE, 1, fountain_top_update, k_task_name_fountain_top);
        top = (FountainTop *)(node + 1);
        g_task_current = 0;
        *(Vec4 *)&node->x = *position;
        top->size = TOP_SIZE;
        top->unk_24 = 1.2f;
        top->unk_28 = 1.0f;
        top->unk_2C = 1.0f;
        top->unk_30 = 1.1f;
        top->kind = 2;
        top->unk_35 = 0;
        top->unk_36 = 1;
        top->flip = rand_lfsr() & 1;
        top->frame = 0;
        top->part = &top->sprite;
        top->image = w->small;
        top->index = i;
        top->unk_68 = rand_lfsr_unit() * 64.0f;
        top->unk_6C = 0.5f;
        top->unk_70 = rand_lfsr_unit();
        top->red = TOP_RED;
        top->green = TOP_GREEN;
        top->blue = TOP_BLUE;
        top->bright = TOP_BRIGHT;
        flags = 0xc000000;
        top->sprite.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
        top->sprite.isp = SC_PVR_ISP_NO_DEPTH_WRITE;
        flags = flags | w->image->flags | 0x91a0c0;
        top->sprite.flags = flags;
        top->sprite.texture = w->texture;
        top->sprite.colour = TOP_COLOUR;
        top->sprite.offset = 0;
        g_task_current = node;
        child = task_create(SC_TASK_KIND_SPRITE, 1, fountain_top_glow_update,
                            k_task_name_fountain_top_glow);
        glow = (FountainTop *)(child + 1);
        *(Vec4 *)&child->x = *position;
        *glow = *top;
        glow->unk_28 = 1.015f;
        glow->unk_2C = 1.015f;
        glow->unk_30 = 1.2f;
        glow->red = GLOW_RED;
        glow->green = GLOW_GREEN;
        glow->blue = GLOW_BLUE;
        glow->bright = GLOW_BRIGHT;
        flags = SC_PVR_BLEND_ADD;
        glow->part = &glow->sprite;
        flags = flags | w->image->flags | 0x91a0c0;
        glow->sprite.flags = flags;
        glow->angle = g_fountain_angles[i] + ANGLE_OFFSET;
        g_task_current = 0;
        position++;
    }
    g_fountain_stream_ta_params.flags = w->image->flags | SC_PVR_TSP_ADD_UNSMOOTHED;
    g_fountain_stream_ta_params.texture = w->texture;
    /* Streams going up. */
    angle = g_fountain_angles;
    for (i = 0; i < FOUNTAIN_UPPER_STREAM_POSITIONS; i++) {
        Stream *stream;

        child = task_create(SC_TASK_KIND_MESH, 1, fountain_stream_update,
                            k_task_name_fountain_stream_up);
        stream = (Stream *)(child + 1);
        child->x = g_fountain_upper_stream_positions[i].x;
        child->y = g_fountain_upper_stream_positions[i].y;
        child->z = g_fountain_upper_stream_positions[i].z;
        child->w = 1.0f;
        stream->depth = STREAM_DEPTH;
        stream->unk_18 = 0.0f;
        stream->unk_10 = 0.0f;
        stream->angle = *angle++;
        stream->look = &g_fountain_stream_ta_params;
        stream->points = STREAM_POINTS;
        stream->unk_21 = 2;
        stream->unk_22 = 2;
        stream->ring = g_fountain_upper_stream_points;
        stream->colors = (char *)g_fountain_stream_colors;
        stream->uvs = g_fountain_upper_stream_uvs;
        stream->strip = g_fountain_stream_strip;
        stream->u = 0.0f;
        stream->v = 0.0f;
        stream->unk_40 = 1.0f;
        stream->unk_44 = 1.0f;
        stream->unk_48 = 1.0f;
        stream->unk_23 = 1;
        stream->frames = w->stream;
        stream->frame = R() * (STREAM_FRAMES / SC_RAND_MAX_F);
        stream->rate = UPPER_STREAM_RATE;
        stream->uv = heap;
        stream->scale = STREAM_SCALE;
        heap = heap + 40;
    }
    g_fountain_stream_ta_params.flags = w->image->flags | SC_PVR_TSP_ADD_UNSMOOTHED;
    g_fountain_stream_ta_params.texture = w->texture;
    /* Streams coming down; these sway, so each has its own points. */
    angle = g_fountain_angles;
    for (i = 0; i < FOUNTAIN_LOWER_STREAM_POSITIONS; i++) {
        Stream *stream;
        Vec4 *out, *from;

        child = task_create(SC_TASK_KIND_MESH, 1, fountain_stream_update,
                            k_task_name_fountain_stream_down);
        stream = (Stream *)(1 + child);
        child->x = g_fountain_lower_stream_positions[i].x;
        child->z = g_fountain_lower_stream_positions[i].z;
        child->y = g_fountain_lower_stream_positions[i].y + CHILD_Y_OFFSET;
        stream->unk_44 = 1.2f;
        child->w = 1.0f;
        stream->sways = 1;
        stream->depth = STREAM_DEPTH;
        stream->unk_18 = 0.0f;
        stream->unk_10 = 0.0f;
        stream->angle = *angle++;
        stream->look = &g_fountain_stream_ta_params;
        stream->points = STREAM_POINTS;
        stream->unk_21 = 2;
        stream->unk_22 = 2;
        stream->ring = (Vec4 *)heap;
        heap = heap + 160;
        from = g_fountain_lower_stream_points;
        out = stream->ring;
        for (j = 0; j < 10; j++)
            *out++ = *from++;
        stream->colors = (char *)g_fountain_stream_colors;
        stream->uvs = g_fountain_lower_stream_uvs;
        stream->strip = g_fountain_stream_strip;
        stream->u = 0.0f;
        stream->v = 0.0f;
        stream->unk_40 = 1.0f;
        stream->unk_48 = 1.0f;
        stream->unk_23 = 1;
        stream->frames = w->stream;
        stream->frame = (STREAM_FRAMES / SC_RAND_MAX_F) * R();
        stream->rate = LOWER_STREAM_RATE;
        stream->uv = heap;
        heap = heap + 40;
        stream->scale = FOUNTAINS_STREAM_SCALE;
    }
    return heap;
}
