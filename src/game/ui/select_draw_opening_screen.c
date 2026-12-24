/* @unit 8c0e7940-8c0e83e0 @data 8c136408-8c13643c -round=zero -speed */
/* Character select: the screen that casts the opening movie. */
#include "game/sc_ui_defs.h"

#define SCENE_COUNT 8
#define LAST_SCENE 7
#define LINE_COLOR 0xFF00D000
#define GROUP_STEP_X 213
#define GROUP_STEP_Y 60
#define GROUP_CORNER 8.0f
#define NAME_BOX_CORNER 5.0f
#define NAME_BOX_COLOR 0xFF000040

/* The title panel at the top of the screen. */
#define TITLE_X 70.0f
#define TITLE_Y 27.0f
#define TITLE_WIDTH 500.0f
#define TITLE_HEIGHT 40.0f
#define TITLE_CORNER 15.0f /* corner radius */
#define TITLE_TEXT_Y 38.0f
#define TITLE_TEXT_DEPTH 150.0f
#define TITLE_COLOR 0xB0000080
#define PORTRAIT_WIDTH 62.0f
#define PORTRAIT_HEIGHT 88.0f

extern int strlen(const char *s);

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    float x, y, z;
    float u, v;
    float su, sv;
    float alpha;
    int tex;
} Portrait;

typedef union {
    unsigned int w;
    struct {
        unsigned char b, g, r, a;
    } c;
} Color;

typedef struct {
    char unk_00[0x2C];
    int group;
    char unk_30[0x7C - 0x30];
    int member_index;
    char unk_80[0x90 - 0x80];
    int choosing_member;
    char unk_94[0x9C - 0x94];
} Pick;

typedef struct {
    char unk_000[0x60];
    int exit_timer;
    Pick pick[2];
    char unk_19C[0x1AC - 0x19C];
    int cur;
    char unk_1B0[0x4EC - 0x1B0];
    int portrait[144];
} Select;

typedef struct {
    char unk_000[0xAC];
    int frame;
    char unk_0B0[0x118 - 0x0B0];
    int paused;
} SysState;

extern Select g_mode_work;
extern SysState g_system;
extern int g_opening_group_sizes[];
extern int g_opening_group_first_slots[];
extern char *g_opening_section_titles[];
extern void *g_select_opening_help;
extern char *g_opening_group_names[];
extern int g_render_scratch;
extern unsigned char g_opening_cast_fighters[];
extern unsigned char g_opening_cast_costumes[];

extern char g_select_title_style[];
extern char g_select_opening_direction_title[];
extern char g_select_scale_fmt[];
extern char g_select_finish_text_fmt[];
extern char g_select_third_costume_shadow_fmt[];
extern char g_select_play_text_style[];
extern char g_select_color_fmt[];
extern char g_select_play_text[];
extern char g_select_group_name_style[];
extern char g_select_string_fmt[];

extern float math_sin_turns(float x);
extern void render_fill_box(Box *b, unsigned int color, int mode);
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_gradient_box(Box *b, float r, unsigned int *col, int *round);
extern void menu_draw_character_icon(Portrait *p);
extern void help_draw(void *p, int a);

/* Draws the screen on which the player casts the fighters of the opening movie: eight groups of portraits joined
 * by a line in the order of the movie, and the button that plays it (group 7). */
void select_draw_opening_screen(void)
{
    Color line_col;
    Select *sel = &g_mode_work;
    Pick *pick = &sel->pick[sel->cur];

    line_col.w = LINE_COLOR;
    line_col.c.g = math_sin_turns(g_system.frame / 150.0f) * 60.0f + 140.0f;
    line_col.c.r = math_sin_turns(g_system.frame / 78.0f + 32.0f) * 50.0f + 100.0f;

    text_set_proportional(1);
    if (0) /* SHC regalloc barrier */ {
        sel->cur = g_system.frame;
    }
    if (0) {
        sel->cur = 0;
    }

    {
        Box box;
        float x;
        /* The title. */
        box.x = TITLE_X;
        box.y = TITLE_Y;
        box.w = TITLE_WIDTH;
        box.h = TITLE_HEIGHT;
        box.z = 100.0f;
        if (0) /* SHC regalloc barrier */
            box.x = 70.0f;
        menu_draw_rounded_outline(&box, TITLE_CORNER, SC_COLOR_BLACK);
        box.x--;
        box.y--;
        box.z += 1.0f;
        menu_draw_rounded_box(&box, TITLE_CORNER, TITLE_COLOR);

        text_printf(g_select_title_style, 255, 11, 0.6f);
        text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, g_select_opening_direction_title,
                             TITLE_TEXT_DEPTH);
        text_printf(g_select_scale_fmt, 1.0f);

        /* The line through the groups, pulsing green. */
        x = 105.0f;
        box.w = 10.0f;
        box.h = 175.0f;
        box.x = x - box.w / 2.0f;
        box.y = 90.0f;
        box.z = 80.0f;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        box.y -= 20.0f;
        box.h += 20.0f;
        x = 211.0f;
        box.x = x - box.w / 2.0f;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        x = 318.0f;
        box.x = x - box.w / 2.0f;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        x = 424.5f;
        box.x = x - box.w / 2.0f;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        x = 531.0f;
        box.x = x - box.w / 2.0f;
        box.h = 100.0f;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        box.w = 106.5f;
        box.h = 5.0f;
        box.x = 105.0f;
        box.y = 264.0f - box.h;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        box.x += 213.0f;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        box.x = 213.0f;
        box.y = 70.0f;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        box.x += 213.0f;
        render_fill_box(&box, line_col.w, SC_LIST_OPAQUE);

        text_printf_centered(531.0f, 170.0f, g_select_finish_text_fmt, line_col.c.g, 2, 100.0f);
    }

    {
        Portrait portrait;
        Box box;
        float spacing = 34.0f;
        unsigned int box_colors[9] = {0xE0E0E020, 0xE0E0E020, 0xE0E0E020, 0xE0E0E020, 0,
                                      0,          0,          0,          0};
        int round[4] = {0, 0, 0, 0};
        int i;
        float row_y;

        portrait.u = PORTRAIT_WIDTH;
        portrait.v = PORTRAIT_HEIGHT;
        portrait.z = 110.0f;
        portrait.su = 0.5f;
        portrait.alpha = 1.0f;
        portrait.sv = 1.0f;

        for (i = 0; i < SCENE_COUNT; i++) {
            int group;
            int count;
            float row_x;
            float center_x, center_y;
            if (i == LAST_SCENE)
                group = 8;
            else
                group = i;
            count = g_opening_group_sizes[i];
            center_x = (float)((group / 3) * GROUP_STEP_X + 105);
            center_y = (float)((group % 3) * GROUP_STEP_Y + 107);

            /* The groups: a box, pulsing for the chosen one, and the portraits. The portrait being changed
             * flickers. */
            box.w = spacing * (float)count + 10.0f;
            box.h = 50.0f;
            box.x = center_x - box.w / 2.0f;
            box.y = center_y - box.h / 2.0f;
            box.z = 100.0f;
            if (0) /* SHC regalloc barrier */
                box.x = 8.0f;
            menu_draw_rounded_outline(&box, 8.0f, 0xFF000000);
            box.x--;
            box.y--;
            box.z += 1.0f;
            {
                unsigned int background;
                if (i != LAST_SCENE) {
                    Color pulse;
                    pulse.w = SC_COLOR_LIGHT_GREY;
                    if (pick->group == i) {
                        pulse.c.b = math_sin_turns(g_system.frame / 150.0f) * 60.0f + 190.0f;
                        pulse.c.g = math_sin_turns(g_system.frame / 150.0f) * 60.0f + 190.0f;
                    }
                    background = pulse.w;
                } else {
                    background = 0xFF303030;
                    for (;;) {
                        break;
                    }
                }
                menu_draw_rounded_box(&box, GROUP_CORNER, background);
            }

            if (pick->group == i) {
                Color pulse;
                int j = 0;
                box.w *= 1.3f;
                box.h *= 1.2f;
                box.x = center_x - box.w / 2.0f;
                box.y = center_y - box.h / 2.0f;
                box.z = 120.0f;
                pulse.w = 0xE0E0E0E0;
                pulse.c.r = math_sin_turns(g_system.frame / 8.0f) * 120.0f + 128.0f;
                pulse.c.b = math_sin_turns(g_system.frame / 8.0f) * 120.0f + 128.0f;
                for (j = 0; j < 4; j++)
                    box_colors[j] = pulse.w;
                menu_draw_gradient_box(&box, GROUP_CORNER, box_colors, round);
                if (0) /* SHC regalloc barrier */ {
                    float one_pixel;
                    one_pixel = 1.0f;
                    box.x = one_pixel;
                }
            }

            if (i != LAST_SCENE) {
                int j = 0;
                row_x = (float)((1 - (count % 2)) * 20) - (float)(count / 2) * spacing;
                row_y = center_y - 2.0f;

                for (; j < count; j++) {
                    int fighter;
                    int costume;
                    {
                        float portrait_x = row_x + spacing * (float)j + center_x - 2.0f;
                        portrait.x = portrait_x;
                    }
                    portrait.y = row_y;
                    fighter = g_opening_cast_fighters[g_opening_group_first_slots[i] + j];
                    costume = g_opening_cast_costumes[g_opening_group_first_slots[i] + j];
                    if (pick->group == i && pick->member_index == j && pick->choosing_member) {
                        if (g_system.frame % 2)
                            portrait.tex = -2;
                        else
                            portrait.tex = sel->portrait[fighter * 2 + (costume & 1)];
                    } else {
                        portrait.tex = sel->portrait[fighter * 2 + (costume & 1)];
                    }
                    menu_draw_character_icon(&portrait);
                    if (costume == SC_COSTUME_EXTRA && fighter != 0) {
                        text_printf_centered(portrait.x, portrait.y,
                                             g_select_third_costume_shadow_fmt, 4, 255,
                                             portrait.z + 10.0f);
                    }
                }
            } else {
                text_printf(g_select_play_text_style, 0, 255, 110.0f, 0.6f);
                if (sel->exit_timer > 0) {
                    text_printf(g_select_color_fmt, ((g_system.frame / 5) % 2) * 2);
                }
                text_printf_centered(center_x, center_y - 12.0f, g_select_play_text);
                text_printf(g_select_scale_fmt, 1.0f);
            }
        }
        if (0) /* SHC regalloc barrier */
            portrait.y = row_y;
    }

    {
        Box box;
        /* The name of the group. */
        box.w = 500.0f;
        box.x = SC_SCREEN_CENTER_X - box.w / 2.0f;
        box.y = 265.0f;
        box.z = 100.0f;
        box.h = 25.0f;
        menu_draw_rounded_outline(&box, NAME_BOX_CORNER, SC_COLOR_LIGHT_GREY);
        box.x--;
        box.y--;
        box.z += 1.0f;
        menu_draw_rounded_box(&box, NAME_BOX_CORNER, NAME_BOX_COLOR);
        text_printf(g_select_group_name_style, 255, 0, 110.0f);
        text_printf_centered(SC_SCREEN_CENTER_X, 272.0f, g_select_string_fmt,
                             g_opening_section_titles[pick->group]);
        if (pick->choosing_member == 0) {
            strlen(g_opening_group_names[pick->group]);
            if (g_system.paused == 0) {
                help_draw(&g_select_opening_help, g_render_scratch);
            }
        }
    }
}
