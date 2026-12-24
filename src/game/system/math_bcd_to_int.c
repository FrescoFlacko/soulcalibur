/* @unit 8c0cca20-8c0ccbe0 -round=zero -speed */
/* Small number helpers, the length of a text, and a rectangle with a colour per corner. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float x, y, w, h, z;
} Rect;
typedef struct {
    unsigned int cmd;
    float x, y, z;
    int unk_10[2];
    int color;
    int unk_1C;
} Vert;

extern unsigned int *g_vertex_buffer_desc;

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)

int math_bcd_to_int(unsigned int bcd)
{
    register int sum = 0;
    register unsigned int i = 0;
    register unsigned int j;
    register int digit;

    while (bcd) {
        digit = bcd & 15;
        for (j = 0; j < i; j++)
            digit *= 10;
        bcd >>= 4;
        sum += digit;
        i++;
    }
    return sum;
}

int math_sign_int(int value)
{
    if (value < 0)
        return -1;
    return value > 0;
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
    int length = 0;

    while (text[length] && length < 256)
        length++;
    return length;
}

void render_draw_gouraud_rect(Rect *rect, int *color, int list, unsigned int mode)
{
    unsigned int *address;
    unsigned int out;
    unsigned int page;
    register Vert *next;
    Vert *v;
    register float left;
    float top, right, bottom;

    if (list == 0)
        mode = 0x20000000;
    else if (mode == 0)
        mode = SC_BLEND_ALPHA;
    address = &g_vertex_buffer_desc[list];
    QACR0 = QACR1 = *address >> 24;
    out = (*address & QUEUE_OFFSET) | STORE_QUEUE;
    ((unsigned int *)out)[0] = 0x80860002;
    ((unsigned int *)out)[1] = SC_ISP_DEPTH_GEQUAL;
    ((unsigned int *)out)[2] = mode | 0xB000C0;
    ((unsigned int *)out)[3] = 0;
    prefetch((void *)out);
    left = rect->x;
    top = rect->y;
    right = left + rect->w;
    bottom = top + rect->h;
    next = (Vert *)out + 1;
    v = next;
    next = v + 1;
    v->cmd = next->cmd = SC_TA_VERTEX;
    v->z = next->z = rect->z;
    v->x = left;
    v->y = top;
    v->color = *color++;
    prefetch(v);
    v++;
    v->x = right;
    v->y = top;
    v->color = *color++;
    prefetch(v);
    v++;
    v->x = left;
    v->y = bottom;
    v->color = *color++;
    prefetch(v);
    v++;
    v->cmd = SC_TA_VERTEX_END;
    v->x = right;
    v->y = bottom;
    v->color = *color;
    prefetch(v);
    v++;
    page = QUEUE_AREA;
    page &= *address;
    page |= (unsigned int)v & QUEUE_OFFSET;
    *address = page;
}
