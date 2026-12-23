/* @unit 8c06bfc0-8c06c0e0 @fill NOP -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    unsigned cmd, isp, tsp, tex, col, pad[3];
} Header;

typedef struct {
    char pad[0xbc];
    unsigned tsp;
    unsigned tex;
} SplashGroupTask;

typedef struct {
    unsigned *ptr;
} GroupWork;

extern int g_task_prewarming;
extern SplashGroupTask *g_task_current;
extern GroupWork *g_task_current_work;
extern Header *g_task_sq_ptr;
extern float g_task_light_level;
extern unsigned *g_vertex_buffer_desc;
extern void *g_view_matrix;
extern void *g_vec4_origin;

extern void math_load_matrix_and_translate(void *, void *);

void rain_body_splash_group_draw(void)
{
    SplashGroupTask *obj;

    for (;;) { break; }
    obj = g_task_current;
    if (g_task_prewarming == 0) {
        union {
            unsigned u;
            unsigned char b[4];
        } col = { 0xbbffee };
        Header *h = g_task_sq_ptr;

        h->cmd = 0xa0800009;
        h->isp = 0x8a400000;
        h->tsp = obj->tsp;
        h->tex = obj->tex;
        col.b[3] = (unsigned char)(int)(g_task_light_level * 187.0f);
        h->col = col.u;
        h->pad[0] = 0;
        prefetch(h);
        g_task_sq_ptr = h + 1;
    }
}

void rain_splash_group_noop(void)
{
}

void rain_ripple_group_draw(void)
{
    register unsigned *src;

    src = g_task_current_work->ptr;
    if (g_task_prewarming == 0) {
        unsigned *list = g_vertex_buffer_desc + 2;
        unsigned *dst;
        unsigned rest;
        src += 26;
        *(unsigned *)0xff000038 = *(unsigned *)0xff00003c = *list >> 24;
        dst = (unsigned *)((*list & 0x3ffffff) | 0xe0000000);
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
        prefetch(dst);
        dst += 8;
        rest = 0xfc000000;
        rest &= *list;
        rest |= (unsigned)dst & 0x3ffffff;
        *list = rest;
    }
    math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
}
