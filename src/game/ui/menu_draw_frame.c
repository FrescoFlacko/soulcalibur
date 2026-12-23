/* @unit 8c0f1fa0-8c0f2400 -round=zero -speed */
typedef struct {
    float x, y, z, w;
} Point;

typedef struct {
    float x, y;
    float w, h;
    float z;
    unsigned int *color;
} Panel;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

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

typedef struct {
    unsigned int c[4];
} Colors;

#define TEX_ADDR(t) (((t)->addr >> 3 & 0x1FFFFF) | (t)->format)

typedef struct {
    float x, y, z;
    float w, h;
    float scale;
    float light;
    float alpha;
    int tex;
} Portrait;

typedef union {
    unsigned int argb;
    unsigned char b[4];
} PackedArgb;

typedef struct {
    Colors c[3][2];
} BlankColors;

extern TexEntry g_texture_table[];
extern BlankColors g_menu_blank_icon_colors;
extern void render_gradient_box(Box *box, Colors *colors, int mode, int flags);
extern void render_rect_translucent_textured(TaRect *r);
extern void render_submit_color_strip(Point *p, unsigned int *color, int n, int list, unsigned int a, unsigned int b, unsigned int c);
extern void render_fill_box(Box *b, unsigned int *color, int n);

void menu_draw_slanted_bar(Box *p, unsigned int *color, float slant)
{
    Point v[4];
    float x2 = p->x + p->w;
    float y2 = p->y + p->h;

    v[0].z = v[1].z = v[2].z = v[3].z = p->z;
    v[0].x = p->x;
    v[0].y = p->y;
    v[1].x = p->x + slant;
    v[1].y = y2;
    v[2].x = x2;
    v[2].y = p->y;
    v[3].x = x2 + slant;
    v[3].y = y2;
    render_submit_color_strip(v, color, 4, 2, 0x80880002, 0xC8000000, 0x949000C0);
}

void menu_draw_frame(Panel *p)
{
    Box b;

    b.x = p->x;
    b.y = p->y;
    b.z = p->z;
    b.w = p->w + 1.0f;
    b.h = 1.0f;
    render_fill_box(&b, p->color, 0);
    b.y = p->y + p->h;
    render_fill_box(&b, p->color, 0);
    b.w = 1.0f;
    b.h = p->h;
    b.y = p->y;
    render_fill_box(&b, p->color, 0);
    b.x = p->x + p->w;
    render_fill_box(&b, p->color, 0);
}

void menu_draw_character_icon(Portrait *p)
{
    TaRect r;
    unsigned int c[4];
    PackedArgb color;
    Panel b;
    TexEntry *t = &g_texture_table[p->tex];
    unsigned int i;

    color.b[3] = (int)(p->alpha * 255.0f);
    color.b[2] = (int)(p->light * 255.0f);
    color.b[1] = (int)(p->light * 255.0f);
    color.b[0] = (int)(p->light * 255.0f);
    for (i = 0; i < 4; i++)
        c[i] = color.argb;
    r.x = p->x;
    r.y = p->y;
    r.z = p->z;
    r.w = p->w * p->scale;
    r.h = p->h * p->scale;
    r.x -= r.w / 2.0f;
    r.y -= r.h / 2.0f;
    r.u = 0.0f;
    r.v = 0.0f;
    r.du = p->w / 64.0f;
    r.dv = p->h / 128.0f;
    r.color = c;
    r.tsp = 0x94B020DC;
    r.tcw = TEX_ADDR(t);
    if (p->tex >= 0) {
        render_rect_translucent_textured(&r);
    } else {
        Box e;
        BlankColors blank;
        int n;
        unsigned int *q;

        blank = g_menu_blank_icon_colors;
        n = -p->tex - 1;
        e.x = r.x;
        e.y = r.y;
        e.z = r.z;
        e.w = r.w;
        e.h = r.h / 2.0f;
        render_gradient_box(&e, q = blank.c[n][0].c, 2, 0);
        e.y = r.y + e.h;
        render_gradient_box(&e, q + 4, 2, 0);
    }
    color.b[3] = 255;
    color.b[2] = (int)(p->light * 99.0f);
    color.b[1] = (int)(p->light * 115.0f);
    color.b[0] = (int)(p->light * 147.0f);
    b.x = r.x;
    b.y = r.y;
    b.z = p->z + 1.0f;
    b.w = p->w * p->scale;
    b.h = p->h * p->scale;
    b.color = (unsigned int *)color.argb;
    menu_draw_frame(&b);
    b.x++;
    b.y++;
    b.w -= 2.0f;
    b.h -= 2.0f;
    color.b[3] = 255;
    color.b[2] = (int)(p->light * 16.0f);
    color.b[1] = (int)(p->light * 16.0f);
    color.b[0] = (int)(p->light * 32.0f);
    b.color = (unsigned int *)color.argb;
    menu_draw_frame(&b);
}
