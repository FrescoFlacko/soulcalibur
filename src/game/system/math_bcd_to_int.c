/* @unit 8c0cca20-8c0ccbe0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct { float x, y, w, h, z; } Rect;
typedef struct { unsigned int cmd; float x, y, z; int unk_10[2]; int color; int unk_1C; } Vert;

extern unsigned int *g_vertex_buffer_desc;

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)

int math_bcd_to_int(unsigned int n)
{
    register int sum = 0;
    register unsigned int i = 0;
    register unsigned int j;
    register int d;

    while (n) {
        d = n & 15;
        for (j = 0; j < i; j++)
            d *= 10;
        n >>= 4;
        sum += d;
        i++;
    }
    return sum;
}

int math_sign_int(int n)
{
    if (n < 0)
        return -1;
    return n > 0;
}

float math_sign_float(float x)
{
    if (x < 0.0f)
        return -1.0f;
    if (x > 0.0f)
        return 1.0f;
    return 0.0f;
}

/* Length of a string, at most 256. */
int text_length_max256(char *text)
{
    int n = 0;

    while (text[n] && n < 256)
        n++;
    return n;
}

void render_draw_gouraud_rect(Rect *r, int *color, int list, unsigned int mode)
{
    unsigned int *address;
    unsigned int out;
    unsigned int page;
    register Vert *n;
    Vert *v;
    register float x0;
    float y0, x1, y1;

    if (list == 0)
        mode = 0x20000000;
    else if (mode == 0)
        mode = 0x94000000;
    address = &g_vertex_buffer_desc[list];
    QACR0 = QACR1 = *address >> 24;
    out = (*address & 0x3FFFFFF) | 0xE0000000;
    ((unsigned int *)out)[0] = 0x80860002;
    ((unsigned int *)out)[1] = 0xC8000000;
    ((unsigned int *)out)[2] = mode | 0xB000C0;
    ((unsigned int *)out)[3] = 0;
    prefetch((void *)out);
    x0 = r->x;
    y0 = r->y;
    x1 = x0 + r->w;
    y1 = y0 + r->h;
    n = (Vert *)out + 1;
    v = n;
    n = v + 1;
    v->cmd = n->cmd = 0xE0000000;
    v->z = n->z = r->z;
    v->x = x0;
    v->y = y0;
    v->color = *color++;
    prefetch(v);
    v++;
    v->x = x1;
    v->y = y0;
    v->color = *color++;
    prefetch(v);
    v++;
    v->x = x0;
    v->y = y1;
    v->color = *color++;
    prefetch(v);
    v++;
    v->cmd = 0xF0000000;
    v->x = x1;
    v->y = y1;
    v->color = *color;
    prefetch(v);
    v++;
    page = 0xFC000000;
    page &= *address;
    page |= (unsigned int)v & 0x3FFFFFF;
    *address = page;
}
