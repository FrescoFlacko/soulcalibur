/* @unit 8c0e83e0-8c0e89e0 @data 8c1364e0-8c136528 -round=zero -speed */
#include "game/menu_item.h"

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
extern char g_select_title_style[], g_select_versus_title[], g_select_scale_fmt[], g_select_score_style[];
extern char g_select_score_fmt[], g_select_draw_label_text[], g_select_two_digit_fmt[], g_select_third_costume_shadow_fmt[];
extern char g_select_third_costume_fmt[], g_select_character_name_shadow_fmt[], g_select_color_fmt[], g_select_character_name_fmt[];
extern char g_select_weapon_name_style[], g_select_weapon_name_fmt[];
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void select_draw_handicap_gauge(Gauge *g, int side);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_bottom_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_character_icon(Portrait *p);

void select_draw_versus_screen(void)
{
    Box b;
    int i, m;
    float y;

    text_set_proportional(1);
    b.x = 70.0f;
    b.y = 47.0f;
    b.w = 500.0f;
    b.h = 40.0f;
    b.z = 100.0f;
    menu_draw_rounded_outline(&b, 15.0f, 0xFF000000);
    b.x--;
    b.y--;
    b.z += 1.0f;
    menu_draw_rounded_box(&b, 15.0f, 0xB0000080);
    text_printf(g_select_title_style, 255, 11, 0.6f);
    text_printf_centered(320.0f, 58.0f, g_select_versus_title, 150.0f);
    text_printf(g_select_scale_fmt, 1.0f);
    b.x = 60.0f;
    b.y = 92.0f;
    b.w = 520.0f;
    b.h = 120.0f;
    b.z = 100.0f;
    menu_draw_rounded_box(&b, 20.0f, 0x80101010);
    b.x = 265.0f;
    b.y = 193.0f;
    b.w = 110.0f;
    b.h = 50.0f;
    menu_draw_bottom_rounded_box(&b, 20.0f, 0x80101010);
    text_printf(g_select_score_style, 255, 0);
    text_printf_centered(320.0f, 132.0f, g_select_score_fmt, 150.0f, g_battle_mode_work.win[0], g_battle_mode_work.win[1]);
    m = b.x > 100.0f ? 1 : 0;
    text_printf_centered(320.0f, 187.0f, g_select_draw_label_text);
    text_printf_centered(320.0f, 211.0f, g_select_two_digit_fmt, g_profile_page_index);
    for (i = 0; i < 2; i++) {
        Pick *k = &g_mode_work.pick[i];
        Portrait p;
        char *name;
        float x;

        p.u = 62.0f;
        p.v = 88.0f;
        p.x = (float)i * 320.0f + 160.0f;
        p.y = 152.0f;
        p.z = 200.0f;
        p.tex = g_mode_work.portrait[k->fighter * 2 + (k->costume & 1)];
        p.su = 1.0f;
        p.alpha = 1.0f;
        p.sv = 0.9f;
        menu_draw_character_icon(&p);
        if (k->costume == 2 && k->fighter) {
            text_printf_centered(p.x + 2.0f, p.y + 32.0f, g_select_third_costume_shadow_fmt, 6, 32, 210.0f);
            text_printf_centered(p.x, p.y + 30.0f, g_select_third_costume_fmt, 255, 215.0f);
        }
        x = (float)(i * 320 + 160) + (float)i * 20.0f - 8.0f;
        y = 218.0f;
        m = p.x > 320.0f ? 1 : 0;
        if (k->fighter)
            name = g_character_profile_table[k->fighter].name;
        else
            name = g_versus_random_label;
        text_printf_centered(x, y, g_select_character_name_shadow_fmt, 100.0f, 16, name);
        if (k->panel_state == 2) {
            if (g_system_paused == 0) {
                k->blink++;
                k->blink %= 10;
            }
            if (k->blink >= 5)
                text_printf(g_select_color_fmt, 2);
            else
                text_printf(g_select_color_fmt, 7);
        } else {
            text_printf(g_select_color_fmt, 7);
        }
        text_printf_centered(x - 2.0f, 216.0f, g_select_character_name_fmt, 150.0f, 255, name);
        m = p.tex == (int)select_draw_handicap_gauge ? 1 : 0;
        if (k->weapon != -1) {
            text_printf(g_select_weapon_name_style, 1, 255);
            text_printf_centered((float)i * 320.0f + 160.0f, 194.0f, g_select_weapon_name_fmt, 300.0f, 16, g_select_weapon_labels[k->weapon]);
            text_printf_centered((float)i * 320.0f + 158.0f, 192.0f, g_select_weapon_name_fmt, 302.0f, 255, g_select_weapon_labels[k->weapon]);
        }
    }
    {
        Gauge g[2] = {
            { 160.0f, 250.0f, 100.0f, 200.0f, 20.0f, 100, 130, 80, 0 },
            { 480.0f, 250.0f, 100.0f, 200.0f, 20.0f, 100, 130, 80, 0 },
        };

        for (i = 0; i < 2; i++) {
            Pick *k = &g_mode_work.pick[i];

            k->handicap = (float)((g_option_items + k->side)[24].value + 8) * 10.0f;
            g[i].cur = k->handicap;
            if (k->handicap_state) {
                g[i].mode = k->handicap_state - 1;
                select_draw_handicap_gauge(&g[i], i);
            }
        }
    }
    text_set_proportional(0);
}
