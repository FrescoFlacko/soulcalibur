/* @unit 8c0e7940-8c0e83e0 @data 8c136408-8c13643c -round=zero -speed */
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

void select_draw_opening_screen(void)
{
    Color line_col;
    Select *sel = &g_mode_work;
    Pick *pick = &sel->pick[sel->cur];

    line_col.w = 0xFF00D000;
    line_col.c.g = math_sin_turns(g_system.frame / 150.0f) * 60.0f + 140.0f;
    line_col.c.r = math_sin_turns(g_system.frame / 78.0f + 32.0f) * 50.0f + 100.0f;

    text_set_proportional(1);
    if (0) /* SHC regalloc barrier */ { sel->cur = g_system.frame; } if (0) { sel->cur = 0; }

    {
        Box b;
        float x;
        b.x = 70.0f;
        b.y = 27.0f;
        b.w = 500.0f;
        b.h = 40.0f;
        b.z = 100.0f;
        if (0) /* SHC regalloc barrier */ b.x = 70.0f;
        menu_draw_rounded_outline(&b, 15.0f, 0xFF000000);
        b.x--;
        b.y--;
        b.z += 1.0f;
        menu_draw_rounded_box(&b, 15.0f, 0xB0000080);

        text_printf(g_select_title_style, 255, 11, 0.6f);
        text_printf_centered(320.0f, 38.0f, g_select_opening_direction_title, 150.0f);
        text_printf(g_select_scale_fmt, 1.0f);

        x = 105.0f;
        b.w = 10.0f;
        b.h = 175.0f;
        b.x = x - b.w / 2.0f;
        b.y = 90.0f;
        b.z = 80.0f;
        render_fill_box(&b, line_col.w, 0);

        b.y -= 20.0f;
        b.h += 20.0f;
        x = 211.0f;
        b.x = x - b.w / 2.0f;
        render_fill_box(&b, line_col.w, 0);

        x = 318.0f;
        b.x = x - b.w / 2.0f;
        render_fill_box(&b, line_col.w, 0);

        x = 424.5f;
        b.x = x - b.w / 2.0f;
        render_fill_box(&b, line_col.w, 0);

        x = 531.0f;
        b.x = x - b.w / 2.0f;
        b.h = 100.0f;
        render_fill_box(&b, line_col.w, 0);

        b.w = 106.5f;
        b.h = 5.0f;
        b.x = 105.0f;
        b.y = 264.0f - b.h;
        render_fill_box(&b, line_col.w, 0);

        b.x += 213.0f;
        render_fill_box(&b, line_col.w, 0);

        b.x = 213.0f;
        b.y = 70.0f;
        render_fill_box(&b, line_col.w, 0);

        b.x += 213.0f;
        render_fill_box(&b, line_col.w, 0);

        text_printf_centered(531.0f, 170.0f, g_select_finish_text_fmt, line_col.c.g, 2, 100.0f);
    }

    {
        Portrait p;
        Box b;
        float step = 34.0f;
        unsigned int col[9] = { 0xE0E0E020, 0xE0E0E020, 0xE0E0E020, 0xE0E0E020, 0, 0, 0, 0, 0 };
        int round[4] = { 0, 0, 0, 0 };
        int i;
        float y0;

        p.u = 62.0f;
        p.v = 88.0f;
        p.z = 110.0f;
        p.su = 0.5f;
        p.alpha = 1.0f;
        p.sv = 1.0f;

        for (i = 0; i < 8; i++) {
int idx; int count; float x0; float cx, cy; if (i == 7) idx = 8; else idx = i; count = g_opening_group_sizes[i]; cx = (float)((idx / 3) * 213 + 105); cy = (float)((idx % 3) * 60 + 107);

            b.w = step * (float)count + 10.0f;
            b.h = 50.0f;
            b.x = cx - b.w / 2.0f;
            b.y = cy - b.h / 2.0f;
            b.z = 100.0f;
            if (0) /* SHC regalloc barrier */ b.x = 8.0f; menu_draw_rounded_outline(&b, 8.0f, 0xFF000000);
            b.x--;
            b.y--;
            b.z += 1.0f;
            {
                unsigned int bg;
                if (i != 7) {
                    Color c;
                    c.w = 0xFFE0E0E0;
                    if (pick->group == i) {
                        c.c.b = math_sin_turns(g_system.frame / 150.0f) * 60.0f + 190.0f;
                        c.c.g = math_sin_turns(g_system.frame / 150.0f) * 60.0f + 190.0f;
                    }
                    bg = c.w;
                } else {
                    bg = 0xFF303030; for (;;) { break; }
                }
                menu_draw_rounded_box(&b, 8.0f, bg);
            }

            if (pick->group == i) {
                Color c;
                int j = 0;
                b.w *= 1.3f;
                b.h *= 1.2f;
                b.x = cx - b.w / 2.0f;
                b.y = cy - b.h / 2.0f;
                b.z = 120.0f;
                c.w = 0xE0E0E0E0;
                c.c.r = math_sin_turns(g_system.frame / 8.0f) * 120.0f + 128.0f;
                c.c.b = math_sin_turns(g_system.frame / 8.0f) * 120.0f + 128.0f;
                for (j = 0; j < 4; j++)
                    col[j] = c.w;
                menu_draw_gradient_box(&b, 8.0f, col, round); if (0) /* SHC regalloc barrier */ { float _f0; _f0 = 1.0f; b.x = _f0; }
            }

            if (i != 7) {
                int j = 0;
                x0 = (float)((1 - (count % 2)) * 20) - (float)(count / 2) * step;
                y0 = cy - 2.0f;

                for (; j < count; j++) {
                    int fighter;
                    int costume;
                    { float t = x0 + step * (float)j + cx - 2.0f; p.x = t; }
                    p.y = y0;
                    fighter = g_opening_cast_fighters[g_opening_group_first_slots[i] + j];
                    costume = g_opening_cast_costumes[g_opening_group_first_slots[i] + j];
                    if (pick->group == i && pick->member_index == j && pick->choosing_member) {
                        if (g_system.frame % 2) p.tex = -2;
                        else p.tex = sel->portrait[fighter * 2 + (costume & 1)];
                    } else {
                        p.tex = sel->portrait[fighter * 2 + (costume & 1)];
                    }
                    menu_draw_character_icon(&p);
                    if (costume == 2 && fighter != 0) {
                        text_printf_centered(p.x, p.y, g_select_third_costume_shadow_fmt, 4, 255, p.z + 10.0f);
                    }
                }
            } else {
                text_printf(g_select_play_text_style, 0, 255, 110.0f, 0.6f);
                if (sel->exit_timer > 0) {
                    text_printf(g_select_color_fmt, ((g_system.frame / 5) % 2) * 2);
                }
                text_printf_centered(cx, cy - 12.0f, g_select_play_text);
                text_printf(g_select_scale_fmt, 1.0f);
            }
        }
        if (0) /* SHC regalloc barrier */ p.y = y0;
    }

    {
        Box b;
        b.w = 500.0f;
        b.x = 320.0f - b.w / 2.0f;
        b.y = 265.0f;
        b.z = 100.0f;
        b.h = 25.0f;
        menu_draw_rounded_outline(&b, 5.0f, 0xFFE0E0E0);
        b.x--;
        b.y--;
        b.z += 1.0f;
        menu_draw_rounded_box(&b, 5.0f, 0xFF000040);
        text_printf(g_select_group_name_style, 255, 0, 110.0f);
        text_printf_centered(320.0f, 272.0f, g_select_string_fmt, g_opening_section_titles[pick->group]);
        if (pick->choosing_member == 0) {
            strlen(g_opening_group_names[pick->group]);
            if (g_system.paused == 0) {
                help_draw(&g_select_opening_help, g_render_scratch);
            }
        }
    }
}
