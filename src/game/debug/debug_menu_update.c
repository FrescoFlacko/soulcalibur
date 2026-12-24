/* @unit 8c01c520-8c01c800 -round=zero -speed */
/* Runs the debug menu; also draws the Namco web addresses on the title screen. */
#include "game/battle.h"
#include "game/sc_ui_defs.h"

typedef struct {
    unsigned char b, g, r, a;
} Rgba;
typedef struct {
    unsigned short held;
    unsigned short pressed;
} PadState;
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

int debug_menu_update(int index)
{
    MenuItem *item = g_debug_menu_items[index];
    Rgba *rgba = g_debug_menu_colors[index];
    unsigned int result = -1;
    float y;
    unsigned short key = g_debug_menu_pad[index]->pressed;
    float x;
    int i;

    if (key & SC_PAD_UP)
        g_debug_menu_cursor[index]--;
    if (key & SC_PAD_DOWN)
        g_debug_menu_cursor[index]++;
    if (g_debug_menu_cursor[index] < 0)
        g_debug_menu_cursor[index] = g_debug_menu_count[index] - 1;
    if (g_debug_menu_cursor[index] >= g_debug_menu_count[index])
        g_debug_menu_cursor[index] = 0;
    if (g_debug_menu_accept_mask[index] & key)
        result = item[g_debug_menu_cursor[index] + 1].value;
    x = (float)g_debug_menu_x[index] * 14.0f;
    y = (float)g_debug_menu_y[index] * 16.0f;
    text_printf(k_fmt_debug_menu_title, x, y, 1.0f, SC_COLOR_CYAN, item->text);
    y = y + 32.0f;
    item++;
    for (i = 0; i < g_debug_menu_count[index]; i++, item++) {
        if (i == g_debug_menu_cursor[index]) {
            float sine;
            float cosine;
            rgba->g = 0.8f * (float)rgba->g;
            rgba->b = rgba->g;
            fsca(0x500 * g_system.frame, &sine, &cosine);
        } else {
            rgba->g = -(0.92f * (float)(255 - rgba->g)) + SC_COLOR_MAX_F;
            rgba->b = rgba->g;
        }
        text_printf(k_fmt_debug_menu_item, x, y, *((int *)rgba), item->text);
        rgba++;
        y += 16.0f;
    }
    return result;
}

void title_draw_namco_urls(void)
{
    char **name = g_namco_url_table;
    float y = 414.54542f;
    int i;

    for (i = 0; i < 2; i++) {
        text_printf_centered(SC_SCREEN_CENTER_X, y, k_fmt_title_namco_url, 1.0f, SC_COLOR_WHITE, 1,
                             *name++, 0);
        y += 20.0f;
    }
}
