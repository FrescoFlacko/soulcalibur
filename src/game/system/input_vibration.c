/* @unit 8c0cb8c0-8c0cbd60 -round=zero -speed */
#include "game/opening_scene.h"
typedef struct {
    unsigned char unit;
    unsigned char flag;
    signed char power;
    unsigned char freq;
    unsigned char inc;
} VibParam;
extern int vibration_find_port(Fighter *p);
extern int pdVibMxIsReady(int port);
extern int pdVibMxStart(int port, VibParam *param);
extern int pdVibMxStop(int port);
void input_start_vibration(int player, int power, int freq)
{
    int port;
    VibParam param;
    if (player < 0 || player > 1)
        return;
    port = vibration_find_port(&g_fighters[player]);
    if (port == -1)
        return;
    if (power < -7)
        power = -7;
    if (power > 7)
        power = 7;
    if (freq < 7)
        freq = 7;
    if (freq > 59)
        freq = 59;
    if (pdVibMxIsReady(port)) {
        param.unit = 1;
        param.flag = 1;
        param.power = power;
        param.freq = freq;
        param.inc = 0;
        pdVibMxStart(port, &param);
    }
}
void input_stop_vibration(int player)
{
    int port;
    if (player < 0 || player > 1)
        return;
    port = vibration_find_port(&g_fighters[player]);
    if (port == -1)
        return;
    if (pdVibMxIsReady(port))
        pdVibMxStop(port);
}
void input_stop_all_vibration(void)
{
    if (pdVibMxIsReady(1)) pdVibMxStop(1);
    if (pdVibMxIsReady(7)) pdVibMxStop(7);
    if (pdVibMxIsReady(13)) pdVibMxStop(13);
    if (pdVibMxIsReady(19)) pdVibMxStop(19);
    if (pdVibMxIsReady(2)) pdVibMxStop(2);
    if (pdVibMxIsReady(8)) pdVibMxStop(8);
    if (pdVibMxIsReady(14)) pdVibMxStop(14);
    if (pdVibMxIsReady(20)) pdVibMxStop(20);
}
typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x20];
} Texture;
typedef struct {
    unsigned int command;
    float x, y, z, u, v;
    unsigned int color;
    unsigned int unk_1C;
} Vertex;
typedef struct { int list_address[2]; unsigned int address; } Writer;
extern Writer *g_vertex_buffer_desc;
extern Texture g_texture_table[];
extern char g_sprite_texture_width_error_msg[], g_sprite_texture_height_error_msg[];
typedef struct {
    float x, y, z, w, h;
    float tex;
    int tw, th;
    int unk_20;
    float u, v, uw, vh;
    unsigned char alpha;
} Picture;
extern void wind_init_from_vector();
extern void demo_gradient_bands_vertical();
void render_draw_sprite_uv(Picture *q)
{
    register float x = q->x;
    register float y = q->y;
    unsigned int *head;
    register float z = q->z;
    float w = q->w;
    register float h = q->h;
    int us;
    int id = q->tex;
    register unsigned char alpha = q->alpha;
    int tw = q->tw;
    register float uu = q->u;
    register int th = q->th;
    Vertex *v;
    unsigned int *address;
    register float vv = q->v;
    register float uw = q->uw;
    float vh = q->vh;
    int vs;
    Texture *tex = &g_texture_table[id];
    float g2;
    unsigned int page;
    int pad[1];
    int u, y2, y3, y4;
    float g;
    switch (tw) {
    case 32:
        us = 16;
        break;
    case 64:
        goto u64;
    case 128:
        us = 32;
        if (0) break; else ; /* SHC regalloc barrier */
        break;
    case 256:
        us = 40;
        break;
    case 512:
        us = 48;
        break;
    default:
        debug_print_stub(g_sprite_texture_width_error_msg);
    u64:
    if (0) demo_gradient_bands_vertical(us); /* SHC regalloc barrier */
    if (0) uw = uu; /* SHC regalloc barrier */
        us = 24;
        break;
    }
    if (0) demo_gradient_bands_vertical(us); /* SHC regalloc barrier */
    switch (th) {
    case 32:
        vs = 2;
        break;
    case 64:
        goto v64;
    case 128:
        vs = 4;
        break;
    case 256:
        vs = 5;
        break;
    case 512:
        vs = 6;
        break;
    default:
        debug_print_stub(g_sprite_texture_height_error_msg);
    v64:
        vs = 3;
        break;
    }
    if (alpha == 255) {
        address = (unsigned int *)&g_vertex_buffer_desc->list_address[0];
        *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
        head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
        head[0] = 0x8080000A;
        head[1] = 0x88000000;
        head[2] = us | vs | 0x20B1A0C0;
        head[3] = ((tex->address >> 3) & 0x1FFFFF) | tex->format;
    } else {
        address = &g_vertex_buffer_desc->address;
        *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
        head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
        head[0] = 0x8280000A;
        head[1] = 0x88000000;
        head[2] = us | vs | 0x94B1A0C0;
        head[3] = ((tex->address >> 3) & 0x1FFFFF) | tex->format;
    }
    prefetch(head);
    head += 8;
    v = (Vertex *)head;
    v[0].command = v[1].command = 0xE0000000;
    v->x = x;
    v->y = y;
    v->z = z;
    v->u = uu;
    v->v = vv;
    v->color = ((alpha << 24) | 0xFFFFFF);
    prefetch(v);
    v++;
    v->x = x + w;
    v->y = y;
    v->z = z;
    v->u = uw;
    v->v = vv;
    v->color = ((alpha << 24) | 0xFFFFFF);
    prefetch(v);
    v++;
    v->x = x;
    v->y = y + h;
    v->z = z;
    v->u = uu;
    v->v = vh;
    v->color = ((alpha << 24) | 0xFFFFFF);
    prefetch(v);
    v++;
    v->x = x + w;
    v->y = y + h;
    v->z = z;
    v->u = uw;
    v->v = vh;
    v->color = ((alpha << 24) | 0xFFFFFF);
    v->command = 0xF0000000;
    prefetch(v);
    v++;
    page = 0xFC000000;
    page &= *address;
    page |= (unsigned int)v & 0x3FFFFFF;
    *address = page;
    if (0) wind_init_from_vector(pad); /* SHC regalloc barrier */
    if (0) wind_init_from_vector(head); /* SHC regalloc barrier */
}
