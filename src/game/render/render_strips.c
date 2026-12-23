/* @unit 8c0ef6c0-8c0f09c0 @data 8c136eb8-8c136ec8 -round=zero -speed */
#include "game/raw_access.h"

/* Triangle strips written to the tile accelerator through the store queues. */
typedef struct {
    unsigned int cmd;
    float x, y, z;
    float u, v;
    unsigned int color;
    unsigned int offset;
} TaVertex;

typedef struct {
    unsigned int word[8];
} TaHeader;

typedef struct {
    float x, y, z, w;
} Point;

typedef struct {
    float u, v;
    float unk_8, unk_C;
} TexCoord;

typedef struct {
    float x, y;
    float w, h;
    float u, v;
    float du, dv;
    float z;
    unsigned int *color;
    unsigned int tsp, tcw;
} TaRect;

typedef union {
    unsigned int argb;
    unsigned char b[4];
} PackedArgb;

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)

extern unsigned int *g_vertex_buffer_desc;     /* write position of each list, area in the top bits */

void render_submit_color_strip(Point *p, unsigned int *color, int n, int list, unsigned int a, unsigned int b, unsigned int c)
{
    register unsigned int *pos = &g_vertex_buffer_desc[list];
    TaVertex *q;
    register unsigned int h;
    register int i;
    register int m;

    QACR0 = QACR1 = *pos >> 24;
    h = *pos;
    h &= 0x3FFFFFF;
    h |= 0xE0000000;
    ((TaHeader *)h)->word[0] = a;
    ((TaHeader *)h)->word[1] = b;
    ((TaHeader *)h)->word[2] = c;
    ((TaHeader *)h)->word[3] = 0;
    prefetch((void *)h);
    h += 32;
    q = (TaVertex *)h;
    q->cmd = (q + 1)->cmd = 0xE0000000;
    for (i = 0, m = n - 1; i < m; i++) {
        q->x = p->x;
        q->y = p->y;
        q->z = p->z;
        q->color = *color++;
        prefetch(q);
        q++;
        p++;
    }
    q->cmd = 0xF0000000;
    q->x = p->x;
    q->y = p->y;
    q->z = p->z;
    q->color = *color;
    prefetch(q);
    q++;
    h = 0xFC000000;
    h &= *pos;
    h |= (unsigned int)q & 0x3FFFFFF;
    *pos = h;
}

void render_submit_texture_strip(Point *p, TexCoord *t, unsigned int *color, int n, int list, unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
    register unsigned int *pos = &g_vertex_buffer_desc[list];
    TaVertex *q;
    register unsigned int h;
    register int i;
    register int m;

    QACR0 = QACR1 = *pos >> 24;
    h = *pos;
    h &= 0x3FFFFFF;
    h |= 0xE0000000;
    ((TaHeader *)h)->word[0] = a;
    ((TaHeader *)h)->word[1] = b;
    ((TaHeader *)h)->word[2] = c;
    ((TaHeader *)h)->word[3] = d;
    prefetch((void *)h);
    h += 32;
    q = (TaVertex *)h;
    q->cmd = (q + 1)->cmd = 0xE0000000;
    for (i = 0, m = n - 1; i < m; i++) {
        q->x = p->x;
        q->y = p->y;
        q->z = p->z;
        q->u = t->u;
        q->v = t->v;
        q->color = *color++;
        prefetch(q);
        p++;
        q++;
        t++;
    }
    q->cmd = 0xF0000000;
    q->x = p->x;
    q->y = p->y;
    q->z = p->z;
    q->u = t->u;
    q->v = t->v;
    q->color = *color;
    prefetch(q);
    q++;
    h = 0xFC000000;
    h &= *pos;
    h |= (unsigned int)q & 0x3FFFFFF;
    *pos = h;
}

void render_submit_texture_rect(TaRect *r, register unsigned int offset, int list, unsigned int a, unsigned int b)
{
    unsigned int *pos = &g_vertex_buffer_desc[list];
    TaVertex *h;
    register unsigned int n;
    TaVertex *q;

    QACR0 = QACR1 = *pos >> 24;
    h = (TaVertex *)((*pos & 0x3FFFFFF) | 0xE0000000);
    ((TaHeader *)h)->word[0] = a;
    ((TaHeader *)h)->word[1] = b;
    ((TaHeader *)h)->word[2] = r->tsp;
    ((TaHeader *)h)->word[3] = r->tcw;
    prefetch(h);
    h++;
    q = h;
    h++;
    q->cmd = h->cmd = 0xE0000000;
    q->offset = h->offset = offset;
    q->z = h->z = r->z;
    q->x = r->x;
    q->y = r->y;
    q->u = r->u;
    q->v = r->v;
    q->color = r->color[0];
    prefetch(q);
    q++;
    q->x = r->x + r->w;
    q->y = r->y;
    q->u = r->u + r->du;
    q->v = r->v;
    q->color = r->color[1];
    prefetch(q);
    q++;
    q->x = r->x;
    q->y = r->y + r->h;
    q->u = r->u;
    q->v = r->v + r->dv;
    q->color = r->color[2];
    prefetch(q);
    q++;
    q->cmd = 0xF0000000;
    q->x = r->x + r->w;
    q->y = r->y + r->h;
    q->u = r->u + r->du;
    q->v = r->v + r->dv;
    q->color = r->color[3];
    prefetch(q);
    q++;
    n = 0xFC000000;
    n &= *pos;
    n |= (unsigned int)q & 0x3FFFFFF;
    *pos = n;
}

void render_strip_opaque(Point *p, unsigned int *color, int n)
{
    render_submit_color_strip(p, color, n, 0, 0x80880002, 0xC8000000, 0x20800000);
}

void render_strip_opaque_clipped(Point *p, unsigned int *color, int n)
{
    render_submit_color_strip(p, color, n, 0, 0x808A0002, 0xC8000000, 0x20800000);
}

void render_strip_translucent(Point *p, unsigned int *color, int n)
{
    render_submit_color_strip(p, color, n, 2, 0x80880002, 0xC8000000, 0x949000C0);
}

void render_strip_translucent_clipped(Point *p, unsigned int *color, int n)
{
    render_submit_color_strip(p, color, n, 2, 0x808A0002, 0xC8000000, 0x949000C0);
}

void render_strip_opaque_depth_always(Point *p, register unsigned int *color, int n)
{
    render_submit_color_strip(p, color, n, 0, 0x80880002, 0xE8000000, 0x20800000);
}

void render_strip_translucent_textured(Point *p, TexCoord *t, unsigned int *color, int n, unsigned int c, unsigned int d)
{
    render_submit_texture_strip(p, t, color, n, 2, 0x8288000A, 0xC8000000, c, d);
}

void render_strip_opaque_textured(Point *p, TexCoord *t, unsigned int *color, int n, unsigned int c, unsigned int d)
{
    render_submit_texture_strip(p, t, color, n, 0, 0x8088008A, 0xC8000000, c, d);
}

void render_rect_translucent_textured(register TaRect *r)
{
    render_submit_texture_rect(r, 0, 2, 0x8280000A, 0x88000000);
}

void render_rect_opaque_textured(TaRect *r)
{
    render_submit_texture_rect(r, 0, 0, 0x8080000A, 0x88000000);
}

void render_rect_translucent_offset(TaRect *r, unsigned char alpha)
{
    register PackedArgb c;

    c.argb = 0;
    c.b[3] = alpha;
    render_submit_texture_rect(r, c.argb, 2, 0x8280000E, 0x88000000);
}

void render_rect_opaque_offset(TaRect *r, unsigned char alpha)
{
    PackedArgb c;

    c.argb = 0;
    c.b[3] = alpha;
    render_submit_texture_rect(r, c.argb, 0, 0x8080000E, 0x88000000);
}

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

/* Draws the soft-edge overlay: two falloff sources on a 17x17 grid, blurred, then 16x16 strips with the result as alpha. */
void render_draw_soft_edge_picture(SoftPicture *p)
{
    float grid1[17][17];
    float grid2[17][17];
    Point v[4];
    TexCoord uv[4];
    float min_d, max_d;
    float step_x, step_y;
    int x, y;

    min_d = 600.0f / p->w / p->h;
    max_d = 2900.0f / p->w / p->h;
    step_x = 1.0f / 16.0f;
    step_y = 1.0f / 16.0f;

    for (y = 0; y <= 16; y++) {
        for (x = 0; x <= 16; x++) {
            float fx = (float)x * step_x;
            float fy = (float)y * step_y;
            float a, b, val;

            if (p->light0_power != 0.0f) {
                float d = (fx - p->light0_x) * (fx - p->light0_x)
                        + (fy - p->light0_y) * (fy - p->light0_y);

                if (d < min_d)
                    d -= d - min_d;
                if (d > max_d)
                    d += d - max_d;
                a = p->light0_scale / d * p->light0_power;
            } else {
                a = 0.0f;
            }
            if (p->light1_power != 0.0f) {
                float d = (fx - p->light1_x) * (fx - p->light1_x)
                        + (fy - p->light1_y) * (fy - p->light1_y);

                if (d < min_d)
                    d -= d - min_d;
                if (d > max_d)
                    d += d - max_d;
                b = p->light1_scale / d * p->light1_power;
            } else {
                b = 0.0f;
            }
            val = p->base_alpha + a + b;
            if (val < p->min_alpha)
                val = p->min_alpha;
            if (val > p->max_alpha)
                val = p->max_alpha;
            grid1[y][x] = val;
        }
    }

    for (y = 0; y <= 16; y++) {
        for (x = 0; x <= 16; x++) {
            int xm, xp, ym, yp;

            if (x != 0)
                xm = x - 1;
            else
                xm = 0;
            if (x != 16)
                xp = x + 1;
            else
                xp = 16;
            if (y != 0)
                ym = y - 1;
            else
                ym = 0;
            if (y != 16)
                yp = y + 1;
            else
                yp = 16;

            grid2[y][x] = (grid1[ym][xm] + grid1[ym][x] + grid1[ym][xp]
                         + grid1[y][xm]  + grid1[y][x]  + grid1[y][xp]
                         + grid1[yp][xm] + grid1[yp][x] + grid1[yp][xp]) / 9.0f;
        }
    }

    {
        struct { unsigned char b, g, r, a; } col[4] = {
            { 0xE8, 0xE8, 0xE8, 0xFF }, { 0xE8, 0xE8, 0xE8, 0xFF }, { 0xE8, 0xE8, 0xE8, 0xFF }, { 0xE8, 0xE8, 0xE8, 0xFF }
        };
        float x0, y0, u0, v0, x1, y1, u1, v1;
        float dx, dy, du, dv;

        dx = p->w / 16.0f;
        dy = p->h / 16.0f;
        du = p->du / 16.0f;
        dv = p->dv / 16.0f;
        v[0].z = v[1].z = v[2].z = v[3].z = p->z;

        for (y = 0; y < 16; y++) {
            float *g0 = grid2[y];
            float *g1 = grid2[y + 1];
            for (x = 0; x < 16; x++, g0++, g1++) {
                x0 = p->x + (float)x * dx;
                x1 = x0 + dx;
                y0 = p->y + (float)y * dy;
                y1 = y0 + dy;
                u0 = p->u + (float)x * du;
                u1 = u0 + du;
                v0 = p->v + (float)y * dv;
                v1 = v0 + dv;

                v[0].x = x0;
                v[0].y = y0;
                v[1].x = x0;
                v[1].y = y1;
                v[2].x = x1;
                v[2].y = y0;
                v[3].x = x1;
                v[3].y = y1;

                uv[0].u = u0;
                uv[0].v = v0;
                uv[1].u = u0;
                uv[1].v = v1;
                uv[2].u = u1;
                uv[2].v = v0;
                uv[3].u = u1;
                uv[3].v = v1;

                col[0].a = (unsigned char)(g0[0] * 255.0f);
                col[1].a = (unsigned char)(g1[0] * 255.0f);
                col[2].a = (unsigned char)(g0[1] * 255.0f);
                col[3].a = (unsigned char)(g1[1] * 255.0f);

                render_submit_texture_strip(v, uv, (unsigned int *)col, 4, 2, 0x8288000A, 0xC8000000, p->tsp, p->tcw);
            }
        }
    }
}