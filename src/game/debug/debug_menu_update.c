/* @unit 8c01c520-8c01c800 -round=zero -speed */
#include "game/battle.h"

typedef struct { unsigned char b, g, r, a; } Rgba;
typedef struct { unsigned short held; unsigned short pressed; } PadState;
extern MenuItem *g_debug_menu_items[];
extern int g_debug_menu_cursor[];
extern PadState *g_debug_menu_pad[];
extern unsigned short g_debug_menu_accept_mask[];
extern int g_debug_menu_x[];
extern int g_debug_menu_y[];
extern int g_debug_menu_count[];
extern Rgba g_debug_menu_colors[][32];
extern System g_system;
extern char k_fmt_debug_menu_title[], k_fmt_debug_menu_item[], k_fmt_title_namco_url[];
extern char *g_namco_url_table[];
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);

int debug_menu_update(int n)
{
    MenuItem *item = g_debug_menu_items[n];
    Rgba *c = g_debug_menu_colors[n];
    unsigned int ret = -1;
    float y;
    unsigned short key = g_debug_menu_pad[n]->pressed;
    float x;
    int i;

    if (key & 0x2000)
        g_debug_menu_cursor[n]--;
    if (key & 0x1000)
        g_debug_menu_cursor[n]++;
    if (g_debug_menu_cursor[n] < 0)
        g_debug_menu_cursor[n] = g_debug_menu_count[n] - 1;
    if (g_debug_menu_cursor[n] >= g_debug_menu_count[n])
        g_debug_menu_cursor[n] = 0;
    if (g_debug_menu_accept_mask[n] & key)
        ret = item[g_debug_menu_cursor[n] + 1].value;
    x = (float)g_debug_menu_x[n] * 14.0f;
    y = (float)g_debug_menu_y[n] * 16.0f;
    text_printf(k_fmt_debug_menu_title, x, y, 1.0f, 0xff00e8e8, item->text);
    y = y + 32.0f;
    item++;
    for (i = 0; i < g_debug_menu_count[n]; i++, item++) {
        if (i == g_debug_menu_cursor[n]) {
            float s;
            float co;
            c->g = 0.8f * (float)c->g;
            c->b = c->g;
            fsca(0x500 * g_system.frame, &s, &co);
        } else {
            c->g = -(0.92f * (float)(255 - c->g)) + 255.0f;
            c->b = c->g;
        }
        text_printf(k_fmt_debug_menu_item, x, y, *((int *)c), item->text);
        c++;
        y += 16.0f;
    }
    return ret;
}

void title_draw_namco_urls(void)
{
    char **name = g_namco_url_table;
    float y = 414.54542f;
    int i;

    for (i = 0; i < 2; i++) {
        text_printf_centered(320.0f, y, k_fmt_title_namco_url, 1.0f, 0xffe8e8e8, 1, *name++, 0);
        y += 20.0f;
    }
}
