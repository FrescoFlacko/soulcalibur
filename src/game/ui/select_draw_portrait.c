/* @unit 8c0e6880-8c0e6e60 -round=zero -speed */
/* Character select: the large portrait and the light that crosses it. */
#include "game/sc_ui_defs.h"

#define PICTURE_WIDTH 238.0f
#define PICTURE_HEIGHT 220.0f
#define PICTURE_TSP 0x94B000ED
#define MARKER_WIDTH 85.0f
#define MARKER_HEIGHT 64.0f
#define MARKER_TEXTURE_SIZE 128.0f
#define MARKER_TSP 0x94B000E4
#define BLINK_FRAMES 5
#define MARKER_1P_PALETTE 784
#define MARKER_2P_PALETTE 800
#define PALETTE_COLORS 16
#define FLARE_TSP 0x84B020ED
#define FLARE_SIZE 2500.0f
#define FLARE_VIEW_SCALE 756.0f

typedef struct {
    float x, y;
    float w, h;
    float u, v;
    float du, dv;
    float z;
    unsigned int *color;
    unsigned int tsp, tcw;
} TaRect;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char unk_0C[0x1C - 0x0C];
    unsigned int addr;
    char unk_20[0x40 - 0x20];
} TexEntry;

#define TEX_ADDR(t) (((t)->addr >> 3 & 0x1FFFFF) | (t)->format)

typedef struct {
    float x, y;
    float w, h;
    float z;
    float u, v;
    float du, dv;
    float light0_x;
    float light0_y;
    float light0_power;
    float light0_scale;
    float light1_x;
    float light1_y;
    float light1_power;
    float light1_scale;
    float base_alpha;
    float min_alpha;
    float max_alpha;
    unsigned int tsp, tcw;
} SoftPicture;

typedef struct {
    unsigned int c[4];
} Colors;

extern const Colors g_select_portrait_colors;
extern TexEntry g_texture_table[];
extern int g_select_portrait_texture_id;
extern void render_rect_translucent_textured(TaRect *r);
extern void render_draw_soft_edge_picture(SoftPicture *p);

/* Draws a large portrait whose edges fade out, with an ornament over it. side is 1 or 2: it chooses the palette of
 * the texture and in which corners the picture fades. */
void select_draw_portrait(int texture_id, int side, float x, float y, float scale)
{
    SoftPicture picture;
    TaRect rect;
    Colors colors;
    TexEntry *texture;

    colors = g_select_portrait_colors;
    x -= scale * (PICTURE_WIDTH / 2.0f);
    y -= scale * (PICTURE_HEIGHT / 2.0f);
    texture = &g_texture_table[texture_id];
    picture.x = x;
    picture.y = y;
    picture.z = 0.4f;
    picture.w = scale * PICTURE_WIDTH;
    picture.h = scale * PICTURE_HEIGHT;
    picture.u = 0.0f;
    picture.v = 0.0f;
    picture.du = 0.92968f;
    picture.dv = 0.85937f;
    if (side == 1) {
        /* Two lights with negative power darken opposite corners. */
        picture.light0_x = -0.3f;
        picture.light0_y = -0.3f;
        picture.light0_power = -1.6f;
        picture.light0_scale = 0.9f;
        picture.light1_x = 1.5f;
        picture.light1_y = 1.2f;
        picture.light1_power = -1.6f;
        picture.light1_scale = 0.9f;
    } else {
        picture.light0_x = 1.3f;
        picture.light0_y = -0.3f;
        picture.light0_power = -1.6f;
        picture.light0_scale = 0.9f;
        picture.light1_x = -0.5f;
        picture.light1_y = 1.2f;
        picture.light1_power = -1.6f;
        picture.light1_scale = 0.9f;
    }
    picture.base_alpha = 3.7f;
    picture.min_alpha = 0.7f;
    picture.max_alpha = 1.0f;
    picture.tsp = PICTURE_TSP;
    picture.tcw = TEX_ADDR(texture) | side * 16 << 21;
    render_draw_soft_edge_picture(&picture);
    /* The ornament: five pieces of one texture round the portrait. */
    rect.u = 0.0f;
    rect.v = 0.0f;
    rect.color = colors.c;
    rect.x = x + -31.0f;
    rect.y = y + -16.0f;
    rect.z = 0.41f;
    rect.w = 256.0f;
    rect.h = 64.0f;
    rect.du = 1.0f;
    rect.dv = 0.25f;
    texture = &g_texture_table[g_select_portrait_texture_id];
    rect.tsp = PICTURE_TSP;
    rect.tcw = TEX_ADDR(texture) | 0x06000000;
    render_rect_translucent_textured(&rect);
    rect.y += 192;
    rect.v = 0.75f;
    render_rect_translucent_textured(&rect);
    rect.y -= 128.0f;
    rect.w = 64.0f;
    rect.h = 128.0f;
    rect.v = 0.25f;
    rect.du = 0.25f;
    rect.dv = 0.5f;
    render_rect_translucent_textured(&rect);
    rect.x += 256.0f;
    rect.y -= 64.0f;
    rect.u = 0.25f;
    render_rect_translucent_textured(&rect);
    rect.y += 128.0f;
    rect.u = 0.5f;
    render_rect_translucent_textured(&rect);
}

typedef struct {
    float x, y, z;
    int side;
} PlayerMarker;

typedef struct {
    Colors c[2];
} SideColors;

typedef struct {
    unsigned int n[2];
} SideFlags;

typedef struct {
    float y[2];
} SideOffset;

typedef struct {
    char unk_000[0x54];
    unsigned int frame;
    char unk_058[0x3A0 - 0x58];
    int tex[2];
    char palette[2][5][0x20];
} SelectTex;

typedef union {
    int w;
    struct {
        unsigned char b, g, r, a;
    } c;
} Color;

typedef struct {
    float x, y, z;
} Vec3;

extern SelectTex g_mode_work;
extern const SideColors g_select_player_marker_colors;
extern const SideFlags g_select_player_marker_palettes;
extern const SideOffset g_select_player_marker_y_offsets;
extern TexEntry g_effect_glow_texture;
extern void palette_load(char *p, int a, int b, int c);

void select_draw_player_marker(PlayerMarker *marker)
{
    int blink_frame;
    TaRect rect;
    SideColors colors;
    register unsigned int *side_color = (unsigned int *)&colors;
    SideFlags flags;
    unsigned int *side_palette;
    float offsets[2];
    register TexEntry *entry;

    colors = g_select_player_marker_colors;
    entry = &g_texture_table[g_mode_work.tex[marker->side]];
    side_palette = (unsigned int *)&flags;
    flags = g_select_player_marker_palettes;
    *(SideOffset *)offsets = g_select_player_marker_y_offsets;
    rect.x = marker->x + -42.0f;
    rect.y = marker->y + offsets[marker->side];
    rect.z = marker->z;
    rect.w = MARKER_WIDTH;
    rect.h = MARKER_HEIGHT;
    rect.u = 0.0f;
    rect.v = 0.0f;
    rect.du = rect.w / MARKER_TEXTURE_SIZE;
    rect.dv = rect.h / MARKER_TEXTURE_SIZE;
    rect.color = side_color + marker->side * 4;
    rect.tsp = MARKER_TSP;
    rect.tcw = TEX_ADDR(entry) | side_palette[marker->side] << 21;
    render_rect_translucent_textured(&rect);
    blink_frame = (int)(g_mode_work.frame >> 1) % BLINK_FRAMES;
    palette_load(g_mode_work.palette[0][blink_frame], MARKER_1P_PALETTE, PALETTE_COLORS, 0);
    palette_load(g_mode_work.palette[1][blink_frame], MARKER_2P_PALETTE, PALETTE_COLORS, 0);
}

void select_draw_light_flare(Vec3 *light, int alpha)
{
    TaRect rect;
    float iz, s, x, y;
    Color corner_color[4];
    TexEntry *entry;

    corner_color[0].w = corner_color[1].w = corner_color[2].w = corner_color[3].w = -1;
    corner_color[0].c.a = corner_color[1].c.a = corner_color[2].c.a = corner_color[3].c.a = alpha;
    if (light->z > 0.0f) {
        iz = 1.0f / light->z;
        s = FLARE_VIEW_SCALE * iz;
        x = SC_SCREEN_CENTER_X + light->x * s;
        y = SC_SCREEN_CENTER_Y + light->y * s;
    }
    rect.x = x;
    rect.y = y;
    rect.z = iz;
    rect.w = iz * FLARE_SIZE;
    rect.h = iz * FLARE_SIZE;
    rect.u = 0.25f;
    rect.v = 0.25f;
    rect.du = 0.125f;
    rect.dv = 0.125f;
    rect.color = (unsigned int *)corner_color;
    entry = &g_effect_glow_texture;
    rect.tsp = FLARE_TSP;
    rect.tcw = TEX_ADDR(entry) | 0xE00000;
    render_rect_translucent_textured(&rect);
}
