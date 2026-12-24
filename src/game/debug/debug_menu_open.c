/* @unit 8c01c440-8c01c520 -round=zero -speed */
/* Opens the debug menu and places its cursor. */
#include "game/battle.h"

typedef struct {
    int unk_0;
    int unk_4;
    int unk_8;
    int unk_C;
} PadState;
extern MenuItem *g_debug_menu_items[];
extern int g_debug_menu_cursor[];
extern PadState *g_debug_menu_pad[];
extern unsigned short g_debug_menu_accept_mask[];
extern int g_debug_menu_x[];
extern int g_debug_menu_y[];
extern int g_debug_menu_count[];
extern unsigned char g_debug_menu_colors[][128];
extern PadState g_system[];

void debug_menu_open(MenuItem *item, int index, int x, int y, int pad, unsigned short mask)
{
    unsigned char *part;

    g_debug_menu_items[index] = item;
    g_debug_menu_cursor[index] = 0;
    g_debug_menu_pad[index] = &g_system[pad];
    g_debug_menu_accept_mask[index] = mask;
    g_debug_menu_x[index] = x;
    g_debug_menu_y[index] = y;
    g_debug_menu_count[index] = 0;
    item++;
    part = g_debug_menu_colors[index];
    while (item->text) {
        item++;
        part[3] = part[2] = part[1] = part[0] = 255;
        part += 4;
        g_debug_menu_count[index]++;
    }
    part = g_debug_menu_colors[index];
    part[1] = part[0] = 0;
    part[3] = part[2] = 255;
}

void debug_menu_set_cursor(int index, int cursor)
{
    g_debug_menu_cursor[index] = cursor;
}
