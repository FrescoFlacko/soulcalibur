/* @unit 8c01c440-8c01c520 -round=zero -speed */
#include "game/battle.h"

typedef struct { int unk_0; int unk_4; int unk_8; int unk_C; } PadState;
extern MenuItem *g_debug_menu_items[];
extern int g_debug_menu_cursor[];
extern PadState *g_debug_menu_pad[];
extern unsigned short g_debug_menu_accept_mask[];
extern int g_debug_menu_x[];
extern int g_debug_menu_y[];
extern int g_debug_menu_count[];
extern unsigned char g_debug_menu_colors[][128];
extern PadState g_system[];

void debug_menu_open(MenuItem *item, int n, int x, int y, int pad, unsigned short mask)
{
    unsigned char *c;

    g_debug_menu_items[n] = item;
    g_debug_menu_cursor[n] = 0;
    g_debug_menu_pad[n] = &g_system[pad];
    g_debug_menu_accept_mask[n] = mask;
    g_debug_menu_x[n] = x;
    g_debug_menu_y[n] = y;
    g_debug_menu_count[n] = 0;
    item++;
    c = g_debug_menu_colors[n];
    while (item->text) {
        item++;
        c[3] = c[2] = c[1] = c[0] = 255;
        c += 4;
        g_debug_menu_count[n]++;
    }
    c = g_debug_menu_colors[n];
    c[1] = c[0] = 0;
    c[3] = c[2] = 255;
}

void debug_menu_set_cursor(int n, int v)
{
    g_debug_menu_cursor[n] = v;
}
