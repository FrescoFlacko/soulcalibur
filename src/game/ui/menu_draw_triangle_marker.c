/* @unit 8c0f2400-8c0f26e0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    unsigned char b, g, r, a;
} Texel;

extern Texel *g_portrait_data[];
extern void file_queue_abort(void);
extern void bgm_stop(void);
extern void SwitchToPassport(void);
extern int kmLoadTexture(void *surface, void *texture, int make_mipmaps, int dither);
extern float math_floor(float x);
extern void render_fill_polygon(int n, Vec4 *v, int *color, int tex, int mode);

void menu_draw_triangle_marker(Vec3 *p, float size, int color, int tex)
{
    Vec4 v[3];
    int c[3];
    float h = math_floor(size / 3.0f);
    float w = math_floor(size / 2.0f);

    c[0] = c[1] = c[2] = color;
    v[0].z = v[1].z = v[2].z = p->z;
    v[0].x = p->x;
    v[0].y = p->y - h * 2.0f;
    v[1].x = p->x - w;
    v[1].y = p->y + h;
    v[2].x = p->x + w;
    v[2].y = p->y + h;
    render_fill_polygon(3, v, c, tex, 0);
}

unsigned int menu_average_yuv_pair(Texel *p)
{
    Texel *q = p + 1;
    Texel t;
    Texel *r = &t;

    r->b = (p->b + q->b) / 2;
    r->r = (p->r + q->r) / 2;
    r->g = (p->g + p->a) / 2;
    r->a = (q->g + q->a) / 2;
    return *(unsigned int *)r;
}

unsigned int menu_average_yuv_square(Texel *p, register int stride)
{
    union {
        Texel c;
        unsigned int w;
    } t;

    t.c.b = (p->b + p[1].b + p[stride].b + p[stride + 1].b) / 4;
    t.c.r = (p->r + p[1].r + p[stride].r + p[stride + 1].r) / 4;
    t.c.g = (p->g + p->a + p[stride].g + p[stride].a) / 4;
    t.c.a = (p[1].g + p[1].a + p[stride + 1].g + p[stride + 1].a) / 4;
    return t.w;
}

void menu_make_small_portrait(void *surface, int n, unsigned int *buf)
{
    unsigned int v;
    unsigned int *d;
    Texel *s;
    int y;
    int k;

    y = 0;
    while (y < 64) {
        d = &buf[y * 16];
        for (k = 0; k < 16; k++) {
            s = g_portrait_data[n] + y * 64 + k * 2;
            v = menu_average_yuv_square(s, 32);
            *d = v;
            d++;
        }
        y = y + 1;
    }
    kmLoadTexture(surface, buf + 96, 0, 0);
}

void select_abort_loading(void)
{
    file_queue_abort();
    bgm_stop();
    SwitchToPassport();
}

unsigned int math_swap_bytes(unsigned int n)
{
    unsigned int r;
    unsigned int v;
    char *s = (char *)&v;
    char *d;

    *(unsigned int *)s = n;
    d = (char *)&r;
    d[3] = s[0];
    d[2] = s[1];
    d[1] = s[2];
    d[0] = s[3];
    return *(unsigned int *)d;
}
