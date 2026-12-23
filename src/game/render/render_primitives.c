/* @unit 8c0631c0-8c0639a0 @fill NOP -round=zero -speed */

#define prefetch(p) _builtin_prefetch(p)
#define QACR0 (*(unsigned *)0xff000038)
#define QACR1 (*(unsigned *)0xff00003c)

typedef struct {
    float x, y, w, h, z;
} Box;

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    unsigned pcw;
    unsigned isp;
    unsigned tsp;
    unsigned tcw;
    unsigned color;
    unsigned pad[3];
} Header;

typedef struct {
    unsigned pcw;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    unsigned pad[4];
} Sprite;

typedef struct {
    unsigned pcw;
    float x, y, z;
    unsigned pad0, pad1;
    unsigned color;
    unsigned pad2;
} Vertex;

extern unsigned *g_vertex_buffer_desc;
extern Header g_render_box_header;

#pragma inline_asm(rsqrt2_asm)
static float rsqrt2_asm(float x, float y)
{
    FLDI0 FR6
    FLDI0 FR7
    FIPR FV4, FV4
    FSRRA FR7
    FMOV FR7, FR0
}

#pragma inline_asm(copy32_asm)
static void copy32_asm(void *src, void *dst)
{
    FSCHG
    FMOV @R4+, DR0
    FMOV @R4+, DR2
    FMOV @R4+, DR4
    FMOV @R4+, DR6
    ADD #32, R5
    FMOV DR6, @-R5
    FMOV DR4, @-R5
    FMOV DR2, @-R5
    FMOV DR0, @-R5
    FSCHG
}

float math_inverse_length_2d(float x, float y)
{
    return rsqrt2_asm(x, y);
}

void render_fill_box(Box *box, unsigned color, int list)
{
    register unsigned **tbl;
    unsigned *sq;
    unsigned cur;
    Header *h;
    Sprite *s;
    float x, y;

    tbl = &g_vertex_buffer_desc;
    sq = *tbl + list;
    cur = *sq;
    QACR0 = QACR1 = cur >> 24;
    h = (Header *)((cur & 0x03ffffff) | 0xe0000000);
    copy32_asm(&g_render_box_header, h);
    h->color = color;
    prefetch(h);

    s = (Sprite *)(h + 1);
    s->z0 = s->z1 = s->z2 = box->z;
    x = box->x;
    s->x0 = s->x3 = x;
    s->x1 = s->x2 = x + box->w;
    y = box->y;
    s->y0 = s->y1 = y;
    s->y2 = s->y3 = y + box->h;
    s->pcw = 0xf0000000;
    prefetch(s);
    prefetch((char *)s + 32);
    *sq = cur + 96;
}

void render_gradient_box(Box *box, unsigned *colors, unsigned mode, unsigned blend)
{
    unsigned gouraud;
    unsigned *sq;
    Header *h;
    Vertex *v0;
    float x0, y0, x1, y1;

    gouraud = mode >> 16;
    if (gouraud != 0) {
        if (gouraud == 1) {
            gouraud = 0x00020000;
        } else {
            gouraud = 0x00030000;
        }
        mode &= 7;
    }
    if (blend == 0) {
        if (mode == 0) {
            blend = 0x20000000;
        } else {
            blend = 0x94000000;
        }
    }

    sq = g_vertex_buffer_desc + mode;
    QACR0 = QACR1 = *sq >> 24;
    h = (Header *)((*sq & 0x03ffffff) | 0xe0000000);
    h->pcw = gouraud | 0x80880002;
    h->isp = 0xc8800000;
    h->tsp = blend | 0x009020c0;
    h->tcw = 0;
    prefetch(h);

    x0 = box->x;
    y0 = box->y;
    x1 = x0 + box->w;
    y1 = y0 + box->h;
    if (0) box->y = y0; /* SHC regalloc barrier */
    h++;
    v0 = (Vertex *)h;
    v0[0].pcw = v0[1].pcw = 0xe0000000;
    v0[0].z = v0[1].z = box->z;

    v0->x = x0;
    v0->y = y0;
    v0->color = *colors++;
    prefetch(v0);
    v0++;

    v0->x = x1;
    v0->y = y0;
    v0->color = *colors++;
    prefetch(v0);
    v0++;

    v0->x = x0;
    v0->y = y1;
    v0->color = *colors++;
    prefetch(v0);
    v0++;

    v0->pcw = 0xf0000000;
    v0->x = x1;
    v0->y = y1;
    v0->color = *colors;
    prefetch(v0);
    v0++;

    {
        register unsigned mask = 0xfc000000;
        *sq = (*sq & mask) | ((unsigned)v0 & 0x03ffffff);
    }
}

void render_line(register Vec3 *p0, Vec3 *p1, unsigned color, int list)
{
    unsigned **tbl;
    register unsigned *sq;
    register unsigned cur;
    register Header *h;
    register Sprite *s;
    float dx, dy, inv;
    float x, y;

    tbl = &g_vertex_buffer_desc;
    sq = *tbl + list;
    cur = *sq;
    QACR0 = QACR1 = cur >> 24;
    h = (Header *)((cur & 0x03ffffff) | 0xe0000000);
    copy32_asm(&g_render_box_header, h);
    h->color = color;
    prefetch(h);

    s = (Sprite *)(h + 1);
    s->z0 = s->z1 = s->z2 = p0->z;
    dy = p1->x - p0->x;
    dx = p0->y - p1->y;
    inv = rsqrt2_asm(dx, dy);
    dx *= inv;
    dy = dy * inv;

    y = p0->y;
    x = p0->x;
    s->x0 = x - dx;
    s->y0 = y - dy;
    s->x3 = dx + x;
    s->y3 = dy + y;

    x = p1->x;
    y = p1->y;
    s->x1 = x - dx;
    s->y1 = y - dy;
    s->x2 = dx + x;
    s->y2 = dy + y;

    s->pcw = 0xf0000000;
    prefetch(s);
    prefetch((char *)s + 32);
    *sq = cur + 96;
}

void render_line_wide(Vec3 *p0, Vec3 *p1, unsigned color, int list, register int width)
{
    unsigned **tbl;
    register unsigned *sq;
    register unsigned cur;
    register Header *h;
    register Sprite *s;
    float dx, dy, inv;
    float x, y;

    tbl = &g_vertex_buffer_desc;
    sq = *tbl + list;
    cur = *sq;
    QACR0 = QACR1 = cur >> 24;
    h = (Header *)((cur & 0x03ffffff) | 0xe0000000);
    copy32_asm(&g_render_box_header, h);
    h->color = color;
    prefetch(h);

    s = (Sprite *)(h + 1);
    s->z0 = s->z1 = s->z2 = p0->z;
    dy = p1->x - p0->x;
    dx = p0->y - p1->y;
    if (width > 1) {
        width = width >> 1;
    } else {
        width = 1;
    }
    inv = rsqrt2_asm(dx, dy) * (float)width;
    dx *= inv;
    dy = dy * inv;

    y = p0->y;
    x = p0->x;
    if (0) s->x0 = x; /* SHC regalloc barrier */
    s->x0 = x - dx;
    s->y0 = y - dy;
    s->x3 = dx + x;
    s->y3 = dy + y;

    x = p1->x;
    y = p1->y;
    s->x1 = x - dx;
    s->y1 = y - dy;
    s->x2 = dx + x;
    s->y2 = dy + y;
    if (0) s->x2 = p0->x; /* SHC regalloc barrier */

    s->pcw = 0xf0000000;
    prefetch(s);
    prefetch((char *)s + 32);
    *sq = cur + 96;
}

void render_box_outline(Box *box, unsigned color, int list)
{
    Box tmp;

    tmp.x = box->x;
    tmp.y = box->y;
    tmp.z = box->z;
    tmp.w = box->w;
    tmp.h = 1.0f;
    render_fill_box(&tmp, color, list);

    tmp.y = box->y + box->h - 1.0f;
    render_fill_box(&tmp, color, list);

    tmp.y = box->y;
    tmp.w = 1.0f;
    tmp.h = box->h;
    render_fill_box(&tmp, color, list);

    tmp.x += box->w - 1.0f;
    render_fill_box(&tmp, color, list);
}

unsigned render_submit_packet(unsigned **table, void *src, int list, unsigned size)
{
    unsigned *sq;
    unsigned cur;
    unsigned char *dst;
    int is64;

    sq = *table + list;
    cur = *sq;
    QACR0 = QACR1 = cur >> 24;
    dst = (unsigned char *)((cur & 0x03ffffff) | 0xe0000000);
    copy32_asm(src, dst);
    is64 = size & 64;
    if (is64) {
        copy32_asm((unsigned char *)src + 32, dst + 32);
    }
    prefetch(dst);
    if (is64) {
        prefetch(dst + 32);
    }
    return cur + size;
}

void render_line_gradient(Vec3 *p0, Vec3 *p1, unsigned color0, unsigned color1, unsigned blend, int width)
{
    int z_mode;
    int list;
    unsigned *sq;
    Header *h;
    Vertex *v0;
    float dx, dy, inv;
    register float scale;
    float x0, y0, x1, y1;

    z_mode = 0;
    if (width < 0) {
        z_mode = 1;
        width = -1 - width;
    }
    if ((color0 >> 24) == 0xff && (color1 >> 24) == 0xff) {
        list = 0;
        blend = 0x20000000;
    } else {
        list = 2;
        if (blend == 0) {
            blend = 0x94000000;
        }
    }

    sq = g_vertex_buffer_desc + list;
    QACR0 = QACR1 = *sq >> 24;
    h = (Header *)((*sq & 0x03ffffff) | 0xe0000000);
    h->pcw = 0x80840002;
    h->isp = 0xc8000000;
    h->tsp = blend | 0x0091a0c0;
    h->tcw = 0;
    prefetch(h);

    h++;
    v0 = (Vertex *)h;
    v0[0].pcw = v0[1].pcw = 0xe0000000;
    v0[0].color = color0;
    v0[1].color = color1;
    if (z_mode) {
        v0[0].z = p0->z;
        v0[1].z = p1->z;
    } else {
        v0[0].z = v0[1].z = p0->z;
    }

    dy = p1->x - p0->x;
    dx = p0->y - p1->y;
    if (width > 1) {
        width >>= 1;
        scale = (float)width;
    } else if (width == 1) {
        scale = 1.0f;
    } else {
        scale = 0.5f;
    }

    inv = rsqrt2_asm(dx, dy) * scale;
    dx *= inv;
    dy = dy * inv;

    y0 = p0->y;
    x0 = p0->x;
    v0->x = x0 - dx;
    v0->y = y0 - dy;
    prefetch(v0);
    v0++;

    x1 = p1->x;
    y1 = p1->y;
    v0->x = x1 - dx;
    v0->y = y1 - dy;
    prefetch(v0);
    v0++;

    v0->x = dx + x0;
    v0->y = dy + y0;
    prefetch(v0);
    v0++;

    v0->pcw = 0xf0000000;
    v0->x = dx + x1;
    v0->y = dy + y1;
    prefetch(v0);
    v0++;
    if (0) { /* SHC regalloc barrier */
        v0->x = p0->x + x0 + y0;
        v0->color = width;
    }

    {
        register unsigned mask = 0xfc000000;
        *sq = (*sq & mask) | ((unsigned)v0 & 0x03ffffff);
    }
}
