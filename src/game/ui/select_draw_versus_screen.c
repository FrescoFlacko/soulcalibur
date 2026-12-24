/* @unit 8c0e83e0-8c0e89e0 @data 8c1364e0-8c136528 -round=zero -speed */
/* Character select: the screen for two players. */
#include "game/menu_item.h"
#include "game/sc_ui_defs.h"

/* The title panel at the top of the screen. */
#define TITLE_X 70.0f
#define TITLE_Y 47.0f
#define TITLE_WIDTH 500.0f
#define TITLE_HEIGHT 40.0f
#define TITLE_CORNER 15.0f /* corner radius */
#define TITLE_COLOR 0xB0000080
#define TITLE_TEXT_Y 58.0f
#define TITLE_TEXT_DEPTH 150.0f
#define PANEL_COLOR 0x80101010
#define PANEL_CORNER 20.0f
#define PORTRAIT_WIDTH 62.0f
#define PORTRAIT_HEIGHT 88.0f
#define PLAYER_STEP 320.0f /* from the left player's half to the right one's */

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

typedef struct {
    float x, y, z;
    float w, h;
    int cur;
    int max;
    int unk_1C;
    int mode;
} Gauge;

typedef struct {
    int unk_00;
    int side;
    int unk_08[3];
    short fighter;
    short costume;
    short weapon;
    char unk_1A[0x38 - 0x1A];
    float handicap;
    int unk_3C;
    unsigned int blink;
    char unk_44[0x88 - 0x44];
    int panel_state;
    int unk_8C;
    int handicap_state;
    char unk_94[0x9C - 0x94];
} Pick;

typedef struct {
    char unk_000[0x64];
    Pick pick[2];
    char unk_19C[0x4EC - 0x19C];
    int portrait[144];
} Select;

typedef struct {
    char *name;
    char unk_04[108 - 4];
} FighterInfo;

extern Select g_mode_work;
typedef struct {
    int win[2];
    int draw;
} Score;
extern Score g_battle_mode_work;
extern int g_profile_page_index;
extern int g_system_paused;
extern FighterInfo g_character_profile_table[];
extern char g_versus_random_label[];
extern char *g_select_weapon_labels[];
extern char g_select_title_style[], g_select_versus_title[], g_select_scale_fmt[],
    g_select_score_style[];
extern char g_select_score_fmt[], g_select_draw_label_text[], g_select_two_digit_fmt[],
    g_select_third_costume_shadow_fmt[];
extern char g_select_third_costume_fmt[], g_select_character_name_shadow_fmt[],
    g_select_color_fmt[], g_select_character_name_fmt[];
extern char g_select_weapon_name_style[], g_select_weapon_name_fmt[];
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void select_draw_handicap_gauge(Gauge *g, int side);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_bottom_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_character_icon(Portrait *p);

/* Draws the versus select: the wins and draws so far, and for each player the icon, the name, the weapon and the
 * handicap gauge. */
void select_draw_versus_screen(void)
{
    Box box;
    int i, unused;
    float y;

    text_set_proportional(1);
    /* The title. */
    box.x = TITLE_X;
    box.y = TITLE_Y;
    box.w = TITLE_WIDTH;
    box.h = TITLE_HEIGHT;
    box.z = 100.0f;
    menu_draw_rounded_outline(&box, TITLE_CORNER, SC_COLOR_BLACK);
    box.x--;
    box.y--;
    box.z += 1.0f;
    menu_draw_rounded_box(&box, TITLE_CORNER, TITLE_COLOR);
    text_printf(g_select_title_style, 255, 11, 0.6f);
    text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, g_select_versus_title, TITLE_TEXT_DEPTH);
    text_printf(g_select_scale_fmt, 1.0f);
    /* The score. */
    box.x = 60.0f;
    box.y = 92.0f;
    box.w = 520.0f;
    box.h = 120.0f;
    box.z = 100.0f;
    menu_draw_rounded_box(&box, PANEL_CORNER, PANEL_COLOR);
    box.x = 265.0f;
    box.y = 193.0f;
    box.w = 110.0f;
    box.h = 50.0f;
    menu_draw_bottom_rounded_box(&box, PANEL_CORNER, PANEL_COLOR);
    text_printf(g_select_score_style, 255, 0);
    text_printf_centered(SC_SCREEN_CENTER_X, 132.0f, g_select_score_fmt, 150.0f,
                         g_battle_mode_work.win[0], g_battle_mode_work.win[1]);
    unused = box.x > 100.0f ? 1 : 0;
    text_printf_centered(SC_SCREEN_CENTER_X, 187.0f, g_select_draw_label_text);
    text_printf_centered(SC_SCREEN_CENTER_X, 211.0f, g_select_two_digit_fmt, g_profile_page_index);
    for (i = 0; i < 2; i++) {
        Pick *pick = &g_mode_work.pick[i];
        Portrait portrait;
        char *name;
        float x;

        portrait.u = PORTRAIT_WIDTH;
        portrait.v = PORTRAIT_HEIGHT;
        portrait.x = (float)i * PLAYER_STEP + 160.0f;
        portrait.y = 152.0f;
        portrait.z = 200.0f;
        portrait.tex = g_mode_work.portrait[pick->fighter * 2 + (pick->costume & 1)];
        portrait.su = 1.0f;
        portrait.alpha = 1.0f;
        portrait.sv = 0.9f;
        menu_draw_character_icon(&portrait);
        if (pick->costume == SC_COSTUME_EXTRA && pick->fighter) {
            text_printf_centered(portrait.x + 2.0f, portrait.y + 32.0f,
                                 g_select_third_costume_shadow_fmt, 6, 32, 210.0f);
            text_printf_centered(portrait.x, portrait.y + 30.0f, g_select_third_costume_fmt, 255,
                                 215.0f);
        }
        x = (float)(i * 320 + 160) + (float)i * 20.0f - 8.0f;
        y = 218.0f;
        unused = portrait.x > SC_SCREEN_CENTER_X ? 1 : 0;
        if (pick->fighter)
            name = g_character_profile_table[pick->fighter].name;
        else
            name = g_versus_random_label;
        text_printf_centered(x, y, g_select_character_name_shadow_fmt, 100.0f, 16, name);
        if (pick->panel_state == 2) {
            if (g_system_paused == 0) {
                pick->blink++;
                pick->blink %= 10;
            }
            if (pick->blink >= 5)
                text_printf(g_select_color_fmt, 2);
            else
                text_printf(g_select_color_fmt, 7);
        } else {
            text_printf(g_select_color_fmt, 7);
        }
        text_printf_centered(x - 2.0f, 216.0f, g_select_character_name_fmt, 150.0f, 255, name);
        unused = portrait.tex == (int)select_draw_handicap_gauge ? 1 : 0;
        if (pick->weapon != -1) {
            text_printf(g_select_weapon_name_style, 1, 255);
            text_printf_centered((float)i * PLAYER_STEP + 160.0f, 194.0f, g_select_weapon_name_fmt,
                                 300.0f, 16, g_select_weapon_labels[pick->weapon]);
            text_printf_centered((float)i * PLAYER_STEP + 158.0f, 192.0f, g_select_weapon_name_fmt,
                                 302.0f, 255, g_select_weapon_labels[pick->weapon]);
        }
    }
    {
        Gauge gauges[2] = {
            {160.0f, 250.0f, 100.0f, 200.0f, 20.0f, 100, 130, 80, 0},
            {480.0f, 250.0f, 100.0f, 200.0f, 20.0f, 100, 130, 80, 0},
        };

        for (i = 0; i < 2; i++) {
            Pick *pick = &g_mode_work.pick[i];

            pick->handicap = (float)((g_option_items + pick->side)[24].value + 8) * 10.0f;
            /* The handicap is an option setting of -8 to 8, shown in steps of ten. */
            gauges[i].cur = pick->handicap;
            if (pick->handicap_state) {
                gauges[i].mode = pick->handicap_state - 1;
                select_draw_handicap_gauge(&gauges[i], i);
            }
        }
    }
    text_set_proportional(0);
}
