/* @unit 8c0eac40-8c0eb340 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    float x, y, z;
    float w, h;
    float scale;
    float light;
    float alpha;
    int tex;
} Portrait;

typedef union {
    unsigned int w;
    unsigned char b[4];
} Color;

typedef struct {
    void *pad;
    int side;
    int flags;
    int state;
    void (*func)(void);
    short fighter;
    short costume;
    short weapon;
    short last_fighter;
    short last_costume;
    char unk_1E[0x3C - 0x1E];
    unsigned int pulse_frame;
    char unk_40[0x44 - 0x40];
    short fighters[8];
    short costumes[8];
    char unk_64[0x7C - 0x64];
    int count;
    int size;
    int random_from;
    int panel_state;
    int unk_8C;
    int size_state;
    int unk_94;
    int unk_98;
} Pick;

typedef struct {
    char unk_000[0x64];
    Pick pick[2];
    char unk_19C[0x4EC - 0x19C];
    int portraits[44];
} SelectScene;

extern SelectScene g_mode_work;
extern int g_system_paused;
extern int g_system_tick;
extern int g_select_team_flicker;
extern char *g_select_weapon_labels[];

extern char g_select_title_style[], g_select_scale_fmt[], g_select_third_costume_shadow_fmt[], g_select_third_costume_fmt[];
extern char g_select_weapon_name_style[], g_select_weapon_name_fmt[], g_select_prompt_shadow_style[], g_select_prompt_scale_style[];
extern char g_select_font_medium_code[], g_select_team_title[], g_select_team_versus_mark_fmt[];
extern char g_select_team_size_style[], g_select_team_size_fmt[], g_select_team_single_text[], g_select_team_suffix_text[];

extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_set_proportional(int n);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_character_icon(Portrait *p);
extern void select_draw_arrow(Vec4 *p, unsigned int color, int right, float w, float h);
extern float math_sin_turns(float a);

void select_draw_team_screen(void)
{
    Portrait s;
    Box b;
    Vec4 pos;
    Color col;
    int i, j;

    b.x = 70.0f;
    b.y = 47.0f;
    b.w = 500.0f;
    b.h = 40.0f;
    b.z = 100.0f;
    menu_draw_rounded_outline(&b, 15.0f, 0xFF000000);
    --b.x;
    --b.y;
    b.z = b.z + 1.0f;
    menu_draw_rounded_box(&b, 15.0f, 0xB0000080);

    text_printf(g_select_title_style, 255, 11, 0.6f);
    text_printf_centered(320.0f, 58.0f, g_select_team_title, 150.0f);
    text_printf(g_select_scale_fmt, 1.0f);
    text_printf_centered(320.0f, 150.0f, g_select_team_versus_mark_fmt, 11, 170.0f);

    g_select_team_flicker++;
    g_select_team_flicker &= 1;

    for (i = 0; i < 2; i++) {
        Pick *p = &g_mode_work.pick[i];

        text_printf(g_select_font_medium_code);
        text_printf(g_select_prompt_shadow_style, 6, 255, 4);
        text_printf(g_select_prompt_scale_style, 1.0f, 0, 100.0f);
        text_set_proportional(1);

        b.x = i * 320.0f + 46.0f;
        b.y = 93.0f;
        b.w = 231.0f;
        b.h = 171.0f;
        b.z = 100.0f;
        menu_draw_rounded_box(&b, 15.0f, 0x80101010);

        if (p->panel_state != 0) {
            if ((p->flags & 4) && p->size_state == 1) {
                int n;
                int a;

                if (g_system_paused != 0)
                    n = 5;
                else
                    n = g_system_tick % 10;
                if (n > 5)
                    n = 4;
                else
                    n = 6;
                text_printf(g_select_team_size_style, n, 250.0f);
                if (p->size > 1)
                    text_printf_centered(i * 320 + 160, 140.0f, g_select_team_size_fmt, p->size);
                else
                    text_printf_centered(i * 320 + 160, 140.0f, g_select_team_single_text);
                text_printf_centered(i * 320 + 160, 194.0f, g_select_team_suffix_text);

                pos.y = b.y + b.h / 2.0f;
                pos.z = 250.0f;
                col.w = 0xFFF0F0F0;
                a = math_sin_turns(p->pulse_frame / 60.0f) * 255.0f;
                if (a < 0)
                    a = -a;
                col.b[3] = a;
                if (g_system_paused == 0)
                    p->pulse_frame++;
                if (p->size > 1) {
                    pos.x = i * 320 + 75.0f;
                    select_draw_arrow(&pos, col.w, 0, 16.0f, 32.0f);
                }
                if (p->size < 8) {
                    pos.x = i * 320 + 245.0f;
                    select_draw_arrow(&pos, col.w, 1, 16.0f, 32.0f);
                }
            }

            if (p->weapon != -1) {
                text_printf(g_select_weapon_name_style, 6, 255);
                text_printf_centered(i * 320.0f + 160.0f, 268.0f, g_select_weapon_name_fmt, 300.0f, 16, g_select_weapon_labels[p->weapon]);
                text_printf_centered(i * 320.0f + 158.0f, 266.0f, g_select_weapon_name_fmt, 302.0f, 255, g_select_weapon_labels[p->weapon]);
            }

            for (j = 0; j < p->size; j++) {
                s.x = i * 320.0f - (j / 4) * 216.0f + j * 54.0f + 80.0f;
                s.y = (j / 4) * 75.0f + 140.0f;
                s.z = 200.0f;
                s.scale = 0.8387f;
                s.light = 0.9f;
                s.alpha = 1.0f;
                if (!(p->flags & 4) || (j >= p->random_from && p->random_from >= 0)) {
                    s.tex = g_mode_work.portraits[0];
                } else if (p->fighters[j] >= 0) {
                    s.tex = g_mode_work.portraits[p->fighters[j] * 2 + (p->costumes[j] & 1)];
                } else {
                    s.tex = -1;
                    if (j == p->count && p->panel_state == 2)
                        s.tex -= g_select_team_flicker + 1;
                }
                s.w = 62.0f;
                s.h = 88.0f;
                menu_draw_character_icon(&s);
                if (p->costumes[j] == 2 && p->fighters[j] != 0) {
                    text_printf_centered(s.x + 2.0f, s.y + 22.0f, g_select_third_costume_shadow_fmt, 6, 32, 210.0f);
                    text_printf_centered(s.x, s.y + 20.0f, g_select_third_costume_fmt, 255, 215.0f);
                }
            }
        }
    }
    text_set_proportional(0);
}
