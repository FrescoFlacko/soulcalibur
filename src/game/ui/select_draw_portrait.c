/* @unit 8c0e6880-8c0e6e60 -round=zero -speed */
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

void select_draw_portrait(int n, int side, float x, float y, float scale)
{
    SoftPicture p;
    TaRect r;
    Colors c;
    TexEntry *t;

    c = g_select_portrait_colors;
    x -= scale * 119.0f;
    y -= scale * 110.0f;
    t = &g_texture_table[n];
    p.x = x;
    p.y = y;
    p.z = 0.4f;
    p.w = scale * 238.0f;
    p.h = scale * 220.0f;
    p.u = 0.0f;
    p.v = 0.0f;
    p.du = 0.92968f;
    p.dv = 0.85937f;
    if (side == 1) {
        p.light0_x = -0.3f;
        p.light0_y = -0.3f;
        p.light0_power = -1.6f;
        p.light0_scale = 0.9f;
        p.light1_x = 1.5f;
        p.light1_y = 1.2f;
        p.light1_power = -1.6f;
        p.light1_scale = 0.9f;
    } else {
        p.light0_x = 1.3f;
        p.light0_y = -0.3f;
        p.light0_power = -1.6f;
        p.light0_scale = 0.9f;
        p.light1_x = -0.5f;
        p.light1_y = 1.2f;
        p.light1_power = -1.6f;
        p.light1_scale = 0.9f;
    }
    p.base_alpha = 3.7f;
    p.min_alpha = 0.7f;
    p.max_alpha = 1.0f;
    p.tsp = 0x94B000ED;
    p.tcw = TEX_ADDR(t) | side * 16 << 21;
    render_draw_soft_edge_picture(&p);
    r.u = 0.0f;
    r.v = 0.0f;
    r.color = c.c;
    r.x = x + -31.0f;
    r.y = y + -16.0f;
    r.z = 0.41f;
    r.w = 256.0f;
    r.h = 64.0f;
    r.du = 1.0f;
    r.dv = 0.25f;
    t = &g_texture_table[g_select_portrait_texture_id];
    r.tsp = 0x94B000ED;
    r.tcw = TEX_ADDR(t) | 0x06000000;
    render_rect_translucent_textured(&r);
    r.y += 192;
    r.v = 0.75f;
    render_rect_translucent_textured(&r);
    r.y -= 128.0f;
    r.w = 64.0f;
    r.h = 128.0f;
    r.v = 0.25f;
    r.du = 0.25f;
    r.dv = 0.5f;
    render_rect_translucent_textured(&r);
    r.x += 256.0f;
    r.y -= 64.0f;
    r.u = 0.25f;
    render_rect_translucent_textured(&r);
    r.y += 128.0f;
    r.u = 0.5f;
    render_rect_translucent_textured(&r);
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

void select_draw_player_marker(PlayerMarker *p) {
    int n;
    TaRect r;
    SideColors c;
    register unsigned int *pc = (unsigned int *)&c;
    SideFlags f;
    unsigned int *pf;
    float o[2];
    register TexEntry *t;

    c = g_select_player_marker_colors;
    t = &g_texture_table[g_mode_work.tex[p->side]];
    pf = (unsigned int *)&f;
    f = g_select_player_marker_palettes;
    *(SideOffset *)o = g_select_player_marker_y_offsets;
    r.x = p->x + -42.0f;
    r.y = p->y + o[p->side];
    r.z = p->z;
    r.w = 85.0f;
    r.h = 64.0f;
    r.u = 0.0f;
    r.v = 0.0f;
    r.du = r.w / 128.0f;
    r.dv = r.h / 128.0f;
    r.color = pc + p->side * 4;
    r.tsp = 0x94B000E4;
    r.tcw = TEX_ADDR(t) | pf[p->side] << 21;
    render_rect_translucent_textured(&r);
    n = (int)(g_mode_work.frame >> 1) % 5;
    palette_load(g_mode_work.palette[0][n], 784, 16, 0);
    palette_load(g_mode_work.palette[1][n], 800, 16, 0);
}

void select_draw_light_flare(Vec3 *p, int alpha)
{
    TaRect q;
    float iz, s, x, y;
    Color c[4];
    TexEntry *t;

    c[0].w = c[1].w = c[2].w = c[3].w = -1;
    c[0].c.a = c[1].c.a = c[2].c.a = c[3].c.a = alpha;
    if (p->z > 0.0f) {
        iz = 1.0f / p->z;
        s = 756.0f * iz;
        x = 320.0f + p->x * s;
        y = 240.0f + p->y * s;
    }
    q.x = x;
    q.y = y;
    q.z = iz;
    q.w = iz * 2500.0f;
    q.h = iz * 2500.0f;
    q.u = 0.25f;
    q.v = 0.25f;
    q.du = 0.125f;
    q.dv = 0.125f;
    q.color = (unsigned int *)c;
    t = &g_effect_glow_texture;
    q.tsp = 0x84B020ED;
    q.tcw = TEX_ADDR(t) | 0xE00000;
    render_rect_translucent_textured(&q);
}
