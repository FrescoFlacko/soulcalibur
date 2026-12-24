/* @unit 8c0f2400-8c0f26e0 -round=zero -speed */
/* A triangle marker, small portraits made from large ones, and byte swapping. */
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

void menu_draw_triangle_marker(Vec3 *center, float size, int color, int texture)
{
    Vec4 v[3];
    int colors[3];
    float third = math_floor(size / 3.0f);
    float w = math_floor(size / 2.0f);

    colors[0] = colors[1] = colors[2] = color;
    v[0].z = v[1].z = v[2].z = center->z;
    v[0].x = center->x;
    v[0].y = center->y - third * 2.0f;
    v[1].x = center->x - w;
    v[1].y = center->y + third;
    v[2].x = center->x + w;
    v[2].y = center->y + third;
    render_fill_polygon(3, v, colors, texture, 0);
}

unsigned int menu_average_yuv_pair(Texel *texel)
{
    Texel *next_texel = texel + 1;
    Texel average;
    Texel *out = &average;

    out->b = (texel->b + next_texel->b) / 2;
    out->r = (texel->r + next_texel->r) / 2;
    out->g = (texel->g + texel->a) / 2;
    out->a = (next_texel->g + next_texel->a) / 2;
    return *(unsigned int *)out;
}

unsigned int menu_average_yuv_square(Texel *texel, register int stride)
{
    union {
        Texel c;
        unsigned int w;
    } average;

    average.c.b = (texel->b + texel[1].b + texel[stride].b + texel[stride + 1].b) / 4;
    average.c.r = (texel->r + texel[1].r + texel[stride].r + texel[stride + 1].r) / 4;
    average.c.g = (texel->g + texel->a + texel[stride].g + texel[stride].a) / 4;
    average.c.a = (texel[1].g + texel[1].a + texel[stride + 1].g + texel[stride + 1].a) / 4;
    return average.w;
}

void menu_make_small_portrait(void *surface, int portrait, unsigned int *buffer)
{
    unsigned int v;
    unsigned int *out;
    Texel *texel;
    int y;
    int k;

    y = 0;
    while (y < 64) {
        out = &buffer[y * 16];
        for (k = 0; k < 16; k++) {
            texel = g_portrait_data[portrait] + y * 64 + k * 2;
            v = menu_average_yuv_square(texel, 32);
            *out = v;
            out++;
        }
        y = y + 1;
    }
    kmLoadTexture(surface, buffer + 96, 0, 0);
}

void select_abort_loading(void)
{
    file_queue_abort();
    bgm_stop();
    SwitchToPassport();
}

unsigned int math_swap_bytes(unsigned int value)
{
    unsigned int swapped;
    unsigned int copy;
    char *from = (char *)&copy;
    char *to;

    *(unsigned int *)from = value;
    to = (char *)&swapped;
    to[3] = from[0];
    to[2] = from[1];
    to[1] = from[2];
    to[0] = from[3];
    return *(unsigned int *)to;
}
