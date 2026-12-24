/* @unit 8c0cb8c0-8c0cbd60 -round=zero -speed */
/* Starts and stops the vibration of a pad.  Also draws a sprite from part of a texture. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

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
    if (pdVibMxIsReady(1))
        pdVibMxStop(1);
    if (pdVibMxIsReady(7))
        pdVibMxStop(7);
    if (pdVibMxIsReady(13))
        pdVibMxStop(13);
    if (pdVibMxIsReady(19))
        pdVibMxStop(19);
    if (pdVibMxIsReady(2))
        pdVibMxStop(2);
    if (pdVibMxIsReady(8))
        pdVibMxStop(8);
    if (pdVibMxIsReady(14))
        pdVibMxStop(14);
    if (pdVibMxIsReady(20))
        pdVibMxStop(20);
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
typedef struct {
    int list_address[2];
    unsigned int address;
} Writer;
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

/* Draws a sprite from a part of a texture. x, y, w and h are the place on the screen; u, v and uw, vh the first
 * and last texture coordinate. An alpha of 255 goes into the punch-through list, anything less into the
 * translucent one. */
void render_draw_sprite_uv(Picture *picture)
{
    register float x = picture->x;
    register float y = picture->y;
    unsigned int *head;
    register float z = picture->z;
    float width = picture->w;
    register float height = picture->h;
    int width_code;
    int id = picture->tex;
    register unsigned char alpha = picture->alpha;
    int texture_width = picture->tw;
    register float left_u = picture->u;
    register int texture_height = picture->th;
    Vertex *v;
    unsigned int *address;
    register float top_v = picture->v;
    register float right_u = picture->uw;
    float bottom_v = picture->vh;
    int height_code;
    Texture *texture = &g_texture_table[id];
    float unused_y1;
    unsigned int page;
    int pad[1];
    int u, unused_y2, unused_y3, unused_y4;
    float unused_y5;
    /* The codes for the size of the texture; an unknown size counts as 64. */
    switch (texture_width) {
    case 32:
        width_code = 16;
        break;
    case 64:
        goto u64;
    case 128:
        width_code = 32;
        if (0)
            break;
        else
            ; /* SHC regalloc barrier */
        break;
    case 256:
        width_code = 40;
        break;
    case 512:
        width_code = 48;
        break;
    default:
        debug_print_stub(g_sprite_texture_width_error_msg);
    u64:
        if (0)
            demo_gradient_bands_vertical(width_code); /* SHC regalloc barrier */
        if (0)
            right_u = left_u; /* SHC regalloc barrier */
        width_code = 24;
        break;
    }
    if (0)
        demo_gradient_bands_vertical(width_code); /* SHC regalloc barrier */
    switch (texture_height) {
    case 32:
        height_code = 2;
        break;
    case 64:
        goto v64;
    case 128:
        height_code = 4;
        break;
    case 256:
        height_code = 5;
        break;
    case 512:
        height_code = 6;
        break;
    default:
        debug_print_stub(g_sprite_texture_height_error_msg);
    v64:
        height_code = 3;
        break;
    }
    /* Write through the store queue at the end of the vertex buffer. */
    if (alpha == SC_COLOR_MAX) {
        address = (unsigned int *)&g_vertex_buffer_desc->list_address[0];
        QACR0 = QACR1 = *address >> 24;
        head = (unsigned int *)((*address & QUEUE_OFFSET) | STORE_QUEUE);
        head[0] = 0x8080000A;
        head[1] = SC_ISP_DEPTH_GREATER;
        head[2] = width_code | height_code | 0x20B1A0C0;
        head[3] = ((texture->address >> 3) & SC_TCW_ADDRESS) | texture->format;
    } else {
        address = &g_vertex_buffer_desc->address;
        QACR0 = QACR1 = *address >> 24;
        head = (unsigned int *)((*address & QUEUE_OFFSET) | STORE_QUEUE);
        head[0] = 0x8280000A;
        head[1] = SC_ISP_DEPTH_GREATER;
        head[2] = width_code | height_code | 0x94B1A0C0;
        head[3] = ((texture->address >> 3) & SC_TCW_ADDRESS) | texture->format;
    }
    prefetch(head);
    head += 8;
    v = (Vertex *)head;
    v[0].command = v[1].command = SC_TA_VERTEX;
    /* The four corners. */
    v->x = x;
    v->y = y;
    v->z = z;
    v->u = left_u;
    v->v = top_v;
    v->color = ((alpha << 24) | 0xFFFFFF);
    prefetch(v);
    v++;
    v->x = x + width;
    v->y = y;
    v->z = z;
    v->u = right_u;
    v->v = top_v;
    v->color = ((alpha << 24) | 0xFFFFFF);
    prefetch(v);
    v++;
    v->x = x;
    v->y = y + height;
    v->z = z;
    v->u = left_u;
    v->v = bottom_v;
    v->color = ((alpha << 24) | 0xFFFFFF);
    prefetch(v);
    v++;
    v->x = x + width;
    v->y = y + height;
    v->z = z;
    v->u = right_u;
    v->v = bottom_v;
    v->color = ((alpha << 24) | 0xFFFFFF);
    v->command = SC_TA_VERTEX_END;
    prefetch(v);
    v++;
    page = QUEUE_AREA;
    page &= *address;
    page |= (unsigned int)v & QUEUE_OFFSET;
    *address = page;
    if (0)
        wind_init_from_vector(pad); /* SHC regalloc barrier */
    if (0)
        wind_init_from_vector(head); /* SHC regalloc barrier */
}
