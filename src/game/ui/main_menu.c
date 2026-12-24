/* @unit 8c0f2f80-8c0f41e0 -round=zero -speed */
/* The main menu: its items, windows, lists and glow. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define ITEM_COUNT 13
#define VISIBLE_ROWS 6
#define ROW_HEIGHT 26.0f
#define FIRST_ROW_Y 242.0f
#define LIST_CENTER_Y 304.0f
#define WINDOW_HALF_WIDTH 200.0f
#define WINDOW_HALF_HEIGHT 49.0f
#define WINDOW_CORNER 10.0f
#define WINDOW_OUTLINE_COLOR 0xFF637393
#define WINDOW_COLOR 0xE0000000
#define SWING_FRAMES 180.0f
#define SWING_ANGLE 0.4f
#define SCROLL_SPEED 4.0f
#define GLOW_STRIP 0x80840002 /* smooth colours, no texture */
#define GLOW_TSP 0x849000C0 /* added to the picture, by alpha */

#define PAGE_WAITS 0 /* g_main_menu_state->mode: waits for input */
#define PAGE_SCROLLS 1 /* goes to the next item */
#define PAGE_OPENS 2
#define PAGE_CLOSES 3
#define ENTRY_STARTS 1 /* an item that starts something */
#define ENTRY_OPENS_PAGE 2

#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    unsigned short visible;
    unsigned short mark;
} MenuItem;

extern MenuItem g_main_menu_items[];
extern MenuItem g_main_menu_item_extra[];
extern int g_menu_unlock_modes[];
extern int g_menu_unlock_items[];
extern int save_count_cleared_characters(void);
extern int save_is_extra_mode_unlocked(int id);
extern int save_is_mode_seen(int id);

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    unsigned int cmd;
    float x, y, z;
    float u, v;
    unsigned int color;
    unsigned int offset;
} TaVertex;

typedef struct {
    unsigned int word[8];
} TaHeader;

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)

extern unsigned int *g_vertex_buffer_desc;

void menu_refresh_unlocked_items(void)
{
    unsigned int i;

    for (i = 0; i < ITEM_COUNT; i++) {
        int item = g_menu_unlock_items[i];

        if (save_is_extra_mode_unlocked(g_menu_unlock_modes[i])) {
            g_main_menu_items[item].visible = 1;
            if (save_is_mode_seen(g_menu_unlock_modes[i]) == 0)
                g_main_menu_items[item].mark = 2;
            else
                g_main_menu_items[item].mark = 1;
        } else {
            g_main_menu_items[item].visible = 0;
            g_main_menu_items[item].mark = 0;
        }
    }
    if (save_count_cleared_characters() <= 0 && g_main_menu_item_extra->mark != 0) {
        g_main_menu_items[19].visible = 1;
        g_main_menu_items[19].mark = 0;
    }
}

/* Draws a glow of added light behind a row of the menu: six vertices above the middle line and six below,
 * brightest at the centre and dark at the edges. shift moves the bright spot sideways, -1 to the left edge and 1
 * to the right one. */
void menu_draw_center_glow(Box *box, unsigned int color, register float shift)
{
    float mid_x;
    register float mid_y, right, bottom;
    register unsigned int command;
    register TaVertex *header;
    register unsigned int next_free;
    TaVertex *vertex;
    register unsigned int *buffer;
    register unsigned int dim;
    register unsigned int black;

    mid_x = box->x + box->w / 2.0f * (shift + 1.0f);
    mid_y = box->y + box->h / 2.0f;
    right = box->x;
    bottom = box->y;
    bottom += box->h;
    right += box->w;
    buffer = &g_vertex_buffer_desc[SC_LIST_TRANSLUCENT];
    QACR0 = QACR1 = *buffer >> 24;
    black = 0;
    command = SC_TA_VERTEX;
    header = (TaVertex *)((*buffer & QUEUE_OFFSET) | command);
    /* The polygon header. */
    ((TaHeader *)header)->word[0] = GLOW_STRIP;
    ((TaHeader *)header)->word[1] = SC_ISP_DEPTH_GEQUAL;
    ((TaHeader *)header)->word[2] = GLOW_TSP;
    ((TaHeader *)header)->word[3] = black;
    prefetch((void *)header);
    header++;
    vertex = header;
    header++;
    vertex->cmd = header->cmd = command;
    vertex->z = header->z = box->z;
    /* Upper half, as one strip. */
    vertex->x = box->x;
    vertex->y = box->y;
    vertex->color = black;
    prefetch(vertex);
    vertex++;
    vertex->x = box->x;
    vertex->y = mid_y;
    dim = color >> 2;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->x = mid_x;
    vertex->y = box->y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->x = mid_x;
    vertex->y = mid_y;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    vertex->x = right;
    vertex->y = box->y;
    vertex->color = black;
    prefetch(vertex);
    vertex++;
    vertex->cmd = SC_TA_VERTEX_END;
    vertex->x = right;
    vertex->y = mid_y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    /* Lower half. */
    vertex->cmd = (vertex + 1)->cmd = command;
    vertex->x = box->x;
    vertex->y = mid_y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->x = box->x;
    vertex->y = bottom;
    vertex->color = black;
    prefetch(vertex);
    vertex++;
    vertex->x = mid_x;
    vertex->y = mid_y;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    vertex->x = mid_x;
    vertex->y = bottom;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    vertex->x = right;
    vertex->y = mid_y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->cmd = SC_TA_VERTEX_END;
    vertex->x = right;
    vertex->y = bottom;
    vertex->color = black;
    prefetch(vertex);
    vertex++;
    /* Write the new end of the vertex buffer back. */
    next_free = QUEUE_AREA;
    next_free &= *buffer;
    next_free |= (unsigned int)vertex & QUEUE_OFFSET;
    *buffer = next_free;
}

typedef struct {
    unsigned int c[4];
} BoxColors;


extern BoxColors g_menu_window_edge_colors_top;
extern BoxColors g_menu_window_edge_colors_bottom;
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void render_gradient_box(Box *box, unsigned int *color, int a, int b);


/* As menu_draw_center_glow(), but blended over the picture instead of added, and with edges at a quarter of the
 * colour rather than black: the bar behind a title. */
void menu_draw_title_glow(Box *box, unsigned int color, float shift)
{
    float mid_x;
    register float mid_y;
    register float right;
    float bottom;
    unsigned int command;
    TaVertex *header;
    register unsigned int next_free;
    TaVertex *vertex;
    unsigned int *buffer;
    register unsigned int dim;

    mid_x = box->x + box->w / 2.0f * (shift + 1.0f);
    mid_y = box->y + box->h / 2.0f;
    right = box->x;
    right += box->w;
    bottom = box->y;
    bottom += box->h;
    buffer = &g_vertex_buffer_desc[SC_LIST_TRANSLUCENT];
    QACR0 = QACR1 = *buffer >> 24;
    command = SC_TA_VERTEX;
    header = (TaVertex *)((*buffer & QUEUE_OFFSET) | command);
    /* The polygon header. */
    ((TaHeader *)header)->word[0] = GLOW_STRIP;
    ((TaHeader *)header)->word[1] = SC_ISP_DEPTH_GEQUAL;
    ((TaHeader *)header)->word[2] = SC_TSP_ALPHA_COLOR;
    ((TaHeader *)header)->word[3] = 0;
    prefetch((void *)header);
    header++;
    vertex = (TaVertex *)header;
    vertex->cmd = (vertex + 1)->cmd = command;
    vertex->z = (vertex + 1)->z = box->z;
    /* Upper half, as one strip. */
    vertex->x = box->x;
    vertex->y = box->y;
    dim = color >> 2;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->x = box->x;
    vertex->y = mid_y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->x = mid_x;
    vertex->y = box->y;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    vertex->x = mid_x;
    vertex->y = mid_y;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    vertex->x = right;
    vertex->y = box->y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->cmd = SC_TA_VERTEX_END;
    vertex->x = right;
    vertex->y = mid_y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    /* Lower half. */
    vertex->cmd = (vertex + 1)->cmd = command;
    vertex->x = box->x;
    vertex->y = mid_y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->x = box->x;
    vertex->y = bottom;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->x = mid_x;
    vertex->y = mid_y;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    vertex->x = mid_x;
    vertex->y = bottom;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    vertex->x = right;
    vertex->y = mid_y;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    vertex->cmd = SC_TA_VERTEX_END;
    vertex->x = right;
    vertex->y = bottom;
    vertex->color = dim;
    prefetch(vertex);
    vertex++;
    /* Write the new end of the vertex buffer back. */
    next_free = QUEUE_AREA;
    next_free &= *buffer;
    next_free |= (unsigned int)vertex & QUEUE_OFFSET;
    *buffer = next_free;
}

void menu_draw_window(float open, float z)
{
    Box box;
    BoxColors top_colors;
    BoxColors bottom_colors;
    float half_height;
    unsigned int color = WINDOW_OUTLINE_COLOR;

    box.x = SC_SCREEN_CENTER_X - open * WINDOW_HALF_WIDTH;
    box.y = -(half_height = open * WINDOW_HALF_HEIGHT) + 278.0f;
    box.w = open * (WINDOW_HALF_WIDTH * 2);
    box.h = open * (WINDOW_HALF_HEIGHT * 2) + ROW_HEIGHT;
    box.z = z + 0.5f;
    menu_draw_rounded_outline(&box, WINDOW_CORNER, color);
    box.x++;
    box.y++;
    box.w -= 2.0f;
    box.h -= 2.0f;
    menu_draw_rounded_box(&box, WINDOW_CORNER, WINDOW_COLOR);
    top_colors = g_menu_window_edge_colors_top;
    bottom_colors = g_menu_window_edge_colors_bottom;
    box.x += 10.0f;
    box.w -= 15.0f;
    box.y = LIST_CENTER_Y - half_height;
    box.h -= 25.0f;
    box.h /= 2.0f;
    box.z = 100.0f;
    render_gradient_box(&box, top_colors.c, SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
    box.y += box.h;
    render_gradient_box(&box, bottom_colors.c, SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
}

typedef struct {
    short type;
    short next;
    short id;
    short unk_06;
    char *help;
    char *name;
} Entry;

typedef struct {
    int count;
    int parent;
    int parent_sel;
    Entry *entries;
    char *title;
} Menu;

void menu_collect_visible_items(int *out, Menu *menu, int i, int total, int half)
{
    int left = half;
    int j = i;
    int k;
    Entry *entry = menu->entries;
    for (;;) {
        k = j % menu->count;
        if (g_main_menu_items[entry[k].id].visible == 1) {
            out[left] = k;
            if (left == 0)
                break;
            left--;
        }
        j--;
        if (j < 0)
            j = menu->count - 1;
    }
    i++;
    left = half + 1;
    for (;;) {
        if (i >= menu->count)
            i = 0;
        k = i % menu->count;
        if (g_main_menu_items[entry[k].id].visible == 1) {
            out[left] = k;
            if (left == (total - 1))
                break;
            left++;
        }
        i = i + 1;
    }
}

typedef struct {
    int menu;
    int sel;
    float scroll;
    float angle;
    float t;
    int time;
    int mode;
    int count;
    int dir;
    int pad;
    int state;
    int unk_2C;
    int start_param;
    int dialog;
} MenuWork;

typedef struct {
    int state;
    int unk_04;
} Result;

typedef union {
    unsigned int word;
    unsigned char b[4];
} PrintColor;

typedef struct {
    float y;
    float z;
    unsigned int color;
    int flags;
    float margin_y;
    float margin_x;
    float scale_x[2];
    float scale_y[2];
    int unk_28;
    int unk_2C;
    short line_count;
    short delay;
    short unk_34;
    short hidden;
} HelpState;

typedef struct {
    char unk_00[0x30];
} HelpText;

typedef struct {
    unsigned short held;
    unsigned short trigger;
    unsigned short unk_04;
    unsigned short repeat;
    char unk_08[0x86DC - 0x08];
} Pad;

extern struct {
    short visible, mark;
} g_main_menu_item_last;
extern MenuWork *g_main_menu_state;
extern Menu g_main_menu_pages[];
extern Box g_menu_list_title_box;
extern Box g_menu_list_cursor_shadow_box;
extern Box g_menu_list_cursor_box;
extern char g_menu_list_text_style[];
extern char g_menu_list_depth_style[];
extern char g_menu_list_title_fmt[];
extern char g_menu_list_shadow_text_style[];
extern char g_menu_list_new_mark_style[];
extern char g_menu_list_new_mark_text[];
extern char g_menu_list_restore_style[];
extern char g_menu_list_locked_alpha_fmt[];
extern char g_menu_list_argb_fmt[];
extern char g_menu_list_cursor_glyph_text[];
extern char g_menu_list_help_style[];
extern PrintColor g_text_state;
extern int g_system_tick;
extern int g_system_language;
extern int g_menu_list_state;
extern short g_menu_help_hidden;
extern char *g_menu_need_pad_messages[];
extern char *g_menu_need_clear_messages[];
extern char *g_menu_unavailable_messages[];
extern int g_menu_locked_dialog[];
extern Pad g_fighters_pad[];
extern int g_help_text_enabled;
extern int g_render_scratch;
extern int g_system_menu_start_param;
extern HelpText g_main_menu_help[];
extern HelpState g_help_state;
extern void text_printf(char *fmt, ...);
extern void text_set_alpha(unsigned int a, int b);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_set_spacing(int font);
extern void text_set_position(float x, float y);
extern float text_measure(char *text, ...);
extern void kmSetUserClipping(unsigned int **p, int a, int x0, int y0, int x1, int y1);
extern int menu_window_open(int *table, int a, int b, int parent);
extern void menu_window_free(int id);
extern Result menu_window_update(int id, float z);
extern void scroll_reset(void);
extern void menu_load_title_background(void);
extern void help_init(void);
extern void help_draw(HelpText *p, int a);
extern int input_count_connected_pads(void);
extern void sound_play_se(int a, int b, int c, int d);
extern float math_sin_turns(float t);
extern void save_mark_mode_seen(int id);

/* Draws one page of the main menu with item sel in the middle. open runs from 0 to 1 while the window opens; the
 * title and the items appear only when it is fully open. */
void menu_draw_list(Menu *menu, int sel, float open)
{
    Entry *entries;
    float x;
    float y;
    float center_y;
    float step;
    int row_count;
    int i;
    int id;
    int state;
    MenuWork *state_work;

    if (open == 1.0f) {
        Box title_box;

        /* The title, with one colour for the top page and another for the pages below it. */
        title_box = g_menu_list_title_box;
        text_printf(g_menu_list_text_style, 1, 1, 1.0f);
        text_printf(g_menu_list_depth_style, 255, 0.1f);
        text_set_alpha(0x0C000000, SC_COLOR_MAX);
        text_printf_centered(SC_SCREEN_CENTER_X, 231.0f, g_menu_list_title_fmt, menu->title);
        text_set_alpha(SC_BLEND_ALPHA, SC_COLOR_MAX);
        if (menu->parent == -1)
            menu_draw_title_glow(&title_box, 0xF070D0C0, 0.0f);
        else
            menu_draw_title_glow(&title_box, 0xF030F090, 0.0f);
    }
    menu_draw_window(open, 0.0f);
    if (open == 1.0f) {
        int visible[6];

        x = SC_SCREEN_CENTER_X;
        y = FIRST_ROW_Y;
        step = ROW_HEIGHT;
        row_count = VISIBLE_ROWS;
        entries = menu->entries;
        menu_collect_visible_items(&visible[0], menu, sel, VISIBLE_ROWS, 2);
        kmSetUserClipping(&g_vertex_buffer_desc, 2, 4, 8, 15, 10);
        {
            Box cursor_box;

            /* Glow behind the cursor. */
            cursor_box = g_menu_list_cursor_shadow_box;
            state_work = g_main_menu_state;
            switch (state_work->mode) {
            case PAGE_WAITS:
                menu_draw_center_glow(&cursor_box, 0x80404040, -(state_work->angle * 1.0f));
                break;
            case PAGE_SCROLLS:
                menu_draw_center_glow(&cursor_box, 0x20202020, 0.0f);
                break;
            }
        }
        {
            /* A large, slanted shadow of the chosen item. */
            float skew;
            float slope;
            char *text;

            center_y = y + g_main_menu_state->scroll;
            skew = -(g_main_menu_state->angle * 800.0f) / 98.0f * 0.1f;
            slope = 0.3f;
            text_printf(g_menu_list_shadow_text_style, 1, 1, 1.5f);
            text_printf(g_menu_list_depth_style, 16, 0.2f);
            text_set_spacing(2);
            center_y += 52.0f;
            text = entries[visible[2]].name;
            g_text_state.b[3] = 4;
            text_printf_centered(x - skew * (center_y + -LIST_CENTER_Y),
                                 center_y + slope * (center_y + -LIST_CENTER_Y), text);
        }
        center_y = y + g_main_menu_state->scroll;
        text_printf(g_menu_list_text_style, 1, 1, 1.0f);
        /* The six visible rows. New items (mark 2) have a flickering mark, locked ones (mark 0) are faint. */
        for (i = 0; i < row_count; i++) {
            char *text = entries[visible[i]].name;

            text_set_spacing(7);
            if (g_main_menu_items[entries[visible[i]].id].mark == 2) {
                float text_width = text_measure(text);

                int mark_color = g_system_tick % 7;

                text_printf(g_menu_list_new_mark_style, mark_color, 0.7f, 1.0f, 100.0f, 255);
                g_text_state.b[3] = 4;
                text_printf_centered(x - text_width / 2.0f + -16.0f, center_y,
                                     g_menu_list_new_mark_text);
                text_set_spacing((g_system_tick + 3) % 7);
            }
            text_printf(g_menu_list_depth_style, 255, 0.1f);
            text_printf(g_menu_list_restore_style, 1.0f, 1.0f);
            if (g_main_menu_items[entries[visible[i]].id].mark == 0)
                text_printf(g_menu_list_locked_alpha_fmt, 96);
            else
                text_printf(g_menu_list_argb_fmt, entries[visible[i]].help);
            g_text_state.b[3] = 4;
            text_printf_centered(x, center_y, text);
            if (0) /* SHC regalloc barrier */
                text_printf(visible);
            center_y += step;
        }
        g_text_state.b[3] = 4;
        text_printf_centered(SC_SCREEN_CENTER_X, 280.0f, g_menu_list_cursor_glyph_text);
        /* A window explains why the chosen item is locked. */
        id = entries[visible[2]].id;
        state = g_menu_list_state;
        state_work = g_main_menu_state;
        if (g_main_menu_items[id].mark == 0) {
            if (state == 0) {
                state_work->dialog = menu_window_open(g_menu_locked_dialog, 0, -1, 0);
                g_menu_list_state = 1;
                g_menu_help_hidden = 1;
            } else {
                Result result;

                result = menu_window_update(state_work->dialog, 1000.0f);
                if (result.state == SC_WINDOW_ACTIVE) {
                    char **messages;
                    char *text;
                    int language;
                    float text_width;

                    if (id == 1)
                        messages = g_menu_need_pad_messages;
                    else if (id == 19)
                        messages = g_menu_need_clear_messages;
                    else
                        messages = g_menu_unavailable_messages;
                    text_printf(g_menu_list_help_style, 1100.0f, 7);
                    language = g_system_language - 1;
                    if (language < 0 || language > 3)
                        language = 0;
                    text = messages[language];
                    text_width = text_measure(text);
                    text_set_position(SC_SCREEN_CENTER_X - text_width * 0.5f, 368.0f);
                    text_printf(text);
                    text_printf(g_menu_list_restore_style, 1.0f, 1.0f);
                }
            }
        } else if (state == 1) {
            menu_window_free(state_work->dialog);
            g_menu_list_state = 0;
            g_menu_help_hidden = 0;
        }
        {
            Box cursor_box;

            /* Glow over the cursor. */
            cursor_box = g_menu_list_cursor_box;
            switch (g_main_menu_state->mode) {
            case PAGE_WAITS:
                menu_draw_center_glow(&cursor_box, 0xE0808000, g_main_menu_state->angle);
                break;
            case PAGE_SCROLLS:
                menu_draw_center_glow(&cursor_box, 0x20202000, 0.0f);
                break;
            }
        }
    }
}

void menu_init_main(int reset)
{
    HelpState *help_state;

    if (reset) {
        scroll_reset();
        menu_load_title_background();
    }
    g_main_menu_state->menu = 0;
    g_main_menu_state->sel = 0;
    g_main_menu_state->scroll = 0.0f;
    g_main_menu_state->mode = PAGE_WAITS;
    g_main_menu_state->count = 0;
    g_main_menu_state->state = 0;
    g_main_menu_state->time = 0;
    g_main_menu_state->t = 1.0f;
    g_main_menu_state->start_param = g_system_menu_start_param;
    g_main_menu_state->unk_2C = 0;
    g_main_menu_item_last.visible = g_main_menu_item_last.mark = 0;
    g_menu_list_state = 0;
    menu_refresh_unlocked_items();
    help_init();
    help_state = &g_help_state;
    help_state->color = 0xA0000000;
    help_state->y = 360.0f;
    help_state->hidden = 0;
}

/* Runs the main menu for one frame. Returns 0 while the player is choosing, the number of the item in the frame it
 * is chosen, then 18 while the choice is confirmed and 19 after 30 frames.
 * The four modes are PAGE_*. */
int menu_update_main(int active)
{
    int i;
    int dir;
    Entry *entries;
    MenuWork *w;
    Menu *page = &g_main_menu_pages[g_main_menu_state->menu];

    /* Versus needs two controllers. */
    if (input_count_connected_pads() >= 2) {
        if (g_main_menu_state->state == 0)
            g_main_menu_items[1].mark = save_is_mode_seen(SC_RULE_VERSUS) == 0 ? 2 : 1;
    } else {
        g_main_menu_items[1].mark = 0;
    }
    if (active && g_main_menu_state->state == 0) {
        switch (g_main_menu_state->mode) {
        case PAGE_WAITS:
            entries = page->entries;
            for (i = 0; i < 2; i++) {
                Pad *pad = &g_fighters_pad[i];

                if (pad->trigger & (SC_PAD_DECIDE | SC_PAD_START | SC_PAD_Y)) {
                    switch (entries[g_main_menu_state->sel].type) {
                    case ENTRY_STARTS:
                        if (g_main_menu_items[entries[g_main_menu_state->sel].id].mark) {
                            g_main_menu_state->state = 1;
                            g_main_menu_state->pad = i;
                            sound_play_se(SC_SE_BANK_MENU, i + SC_SE_DECIDE_1P, 0,
                                          i + SC_SE_VOICE_DECIDE_1P);
                            i = 3;
                        }
                        break;
                    case ENTRY_OPENS_PAGE:
                        if (g_main_menu_items[entries[g_main_menu_state->sel].id].mark) {
                            sound_play_se(SC_SE_BANK_MENU, i + SC_SE_DECIDE_1P, 0,
                                          i + SC_SE_VOICE_DECIDE_1P);
                            g_main_menu_state->mode = PAGE_CLOSES;
                            g_main_menu_state->t = 0.99f;
                            g_main_menu_state->menu = entries[g_main_menu_state->sel].next;
                            g_main_menu_state->sel = page->parent_sel;
                            i = 3;
                        }
                        break;
                    case 3:
                        if (g_main_menu_items[entries[g_main_menu_state->sel].id].mark) {
                        }
                        break;
                    }
                } else if (pad->trigger & SC_PAD_CANCEL) {
                    if (page->parent != -1) {
                        sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
                        g_main_menu_state->menu = page->parent;
                        g_main_menu_state->sel = page->parent_sel;
                        g_main_menu_state->mode = PAGE_CLOSES;
                        g_main_menu_state->t = 0.99f;
                        i = 3;
                    }
                } else {
                    dir = ((pad->repeat & SC_PAD_DOWN) != 0) - ((pad->repeat & SC_PAD_UP) != 0);
                    if (dir) {
                        g_main_menu_state->mode = PAGE_SCROLLS;
                        g_main_menu_state->count = 0;
                        g_main_menu_state->dir = dir;
                        sound_play_se(SC_SE_BANK_MENU, i + SC_SE_CURSOR_1P, 0,
                                      i + SC_SE_VOICE_CURSOR_1P);
                    }
                }
            }
            g_main_menu_state->time++;
            g_main_menu_state->angle =
                math_sin_turns(g_main_menu_state->time / SWING_FRAMES) * SWING_ANGLE;
            break;
        case PAGE_SCROLLS:
            entries = page->entries;
            /* Seven frames of scrolling, then step over the hidden items. */
            g_main_menu_state->count++;
            g_main_menu_state->scroll -= g_main_menu_state->dir * SCROLL_SPEED;
            if (g_main_menu_state->count > VISIBLE_ROWS) {
                g_main_menu_state->mode = PAGE_WAITS;
                do {
                    g_main_menu_state->sel += g_main_menu_state->dir;
                    if (g_main_menu_state->sel < 0)
                        g_main_menu_state->sel = page->count - 1;
                    if (g_main_menu_state->sel >= page->count)
                        g_main_menu_state->sel = 0;
                } while (g_main_menu_items[entries[g_main_menu_state->sel].id].visible != 1);
                if (0) /* SHC regalloc barrier */
                    g_main_menu_state->scroll = 0.0f;
                g_main_menu_state->scroll = 0.0f;
            }
            break;
        case PAGE_OPENS:
            g_main_menu_state->t += 0.1f;
            if (g_main_menu_state->t >= 1.0f) {
                g_main_menu_state->t = 1.0f;
                g_main_menu_state->mode = PAGE_WAITS;
            }
            break;
        case PAGE_CLOSES:
            g_main_menu_state->t -= 0.1f;
            if (g_main_menu_state->t <= 0.0f) {
                g_main_menu_state->t = 0.0f;
                g_main_menu_state->mode = PAGE_OPENS;
            }
            break;
        }
    }
    menu_draw_list(&g_main_menu_pages[g_main_menu_state->menu], g_main_menu_state->sel,
                   g_main_menu_state->t);
    if (g_help_text_enabled != 0 && g_main_menu_state->t == 1.0f) {
        Entry *entry = page->entries;
        int id;

        entry += g_main_menu_state->sel;
        id = entry->id;
        /* The help line of the chosen item. */
        help_draw(&g_main_menu_help[id], g_render_scratch);
    }
    switch (g_main_menu_state->state) {
    case 0:
        return 0;
    case 1: {
        int id;

        /* The mode is no longer new. */
        g_main_menu_state->state++;
        id = page->entries[g_main_menu_state->sel].id;
        for (i = 0; i < ITEM_COUNT; i++) {
            if (id == g_menu_unlock_items[i])
                save_mark_mode_seen(g_menu_unlock_modes[i]);
        }
        return page->entries[g_main_menu_state->sel].next;
    }
    default:
        if (g_main_menu_state->state > 30)
            return SC_MENU_CONFIRMED;
        g_main_menu_state->state++;
        return SC_MENU_CONFIRMING;
    }
}
