/* @unit 8c0eb340-8c0ec620 @data 8c1367b8-8c136828 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    unsigned int unk_00;
    unsigned int unk_04;
    unsigned int format;
    unsigned int unk_0C;
    unsigned int unk_10;
    unsigned int unk_14;
    unsigned int unk_18;
    unsigned int addr;
    unsigned int unk_20[8];
} TexEntry;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    int id;
    float scale;
    float rx, ry;
    float unk_10;
    float unk_14;
    float unk_18;
    float rot;
    float x, y, z;
    float unk_2C;
    float unk_30;
    float light;
    int variant;
    int flag;
    Vec4 p0;
    Vec4 p1;
} StageIcon;

typedef struct {
    char unk_00[0x94];
    int stage_state;
    int unk_98;
} Pick;

typedef struct {
    char unk_000[0x50];
    int timer_on;
    unsigned int frame;
    char unk_058[0x64 - 0x58];
    Pick pick[2];
    char unk_19C[0x1B4 - 0x19C];
    int stage;
    int variant;
    char unk_1BC[0x5BC - 0x1BC];
    int stage_tex[40][3];
    char unk_79C[0x91C - 0x79C];
    float stage_rot[20];
    int stage_list[20];
    int nstage;
    int stage_slide_frame;
    int full_panels;
    int screen_kind;
    int panel_mode;
    char unk_9D0[0x9EC - 0x9D0];
    int preview_stage;
} SelectScene;

typedef struct {
    char unk_0000[0x78BC];
    Vec4 position;
    char unk_78CC[0x86DC - 0x78CC];
} Player;

extern SelectScene g_mode_work;
extern Player g_fighters[];
extern TexEntry g_texture_table[];
extern int g_system_paused;
extern int g_system_tick;
typedef struct { short x, y; } S2; extern S2 *g_stage_center_point;
extern char *g_stage_variant_labels[];
extern int g_stage_icon_shapes[];

extern char g_select_small_text_style[], g_select_scale_fmt[];
typedef struct { char s[8]; } Str8;
extern Str8 g_select_color_fmt;
extern Str8 g_select_string_fmt;
extern Str8 g_select_stage_name_style;
extern char g_select_new_mark_style[], g_select_text_scale_xy_fmt[];
extern char g_select_stage_prompt_text[], g_select_stage_prompt_front_style[], g_select_stage_player_style[], g_select_stage_player_fmt[];
extern char g_select_stage_small_style[], g_select_stage_variant_press_fmt[], g_select_stage_variant_name_fmt[];
extern char g_select_stage_random_name[], g_select_stage_random_preview_fmt[], g_select_stage_please_wait_fmt[];
extern char g_select_stage_new_mark_fmt[], g_select_stage_question_scaled_fmt[], g_select_stage_question_fmt[];

extern int stage_is_unlocked(int id);
extern void stage_place_fighters(int id);
extern char **stage_get_data(int id);
extern int stage_get_variant_id(int stage, int variant);
extern float math_sin_turns(float a);
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_set_alpha(unsigned int a, int b);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void scroll_draw(void);
extern int save_is_stage_seen(int id);
extern void select_draw_your_choice_label(float x, float y, float z);
extern void select_draw_stage_model(StageIcon *p);
extern void select_draw_opening_screen(void);
extern void select_draw_versus_screen(void);
extern void select_draw_timer(void);
extern void select_draw_prompt(void);
extern void select_draw_mode_name(void);
extern void select_draw_player_panels(void);
extern void select_draw_simple_screen(void);
extern void select_draw_team_screen(void);
extern void render_submit_texture_strip(Vec4 *v, Vec4 *uv, unsigned int *c, int n, int kind, unsigned int a, unsigned int b, unsigned int tsp, unsigned int tcw);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box_opaque(Box *b, float r, unsigned int color);
extern void menu_draw_gradient_box_opaque(Box *b, float r, unsigned int *col, int *round);

void select_draw_stage_screen(void)
{
    int rows = g_mode_work.nstage / 4 + (g_mode_work.nstage % 4 != 0);
    float y0 = 155 - rows * 25;
    float h0 = rows * 50 + 120;
    int i, j;

    for (i = 0; i < 2; i++) {
        Pick *p = &g_mode_work.pick[i];
        int side = 1 - i;
        int stage = g_mode_work.stage_list[g_mode_work.stage];
        float dx;
        char **info;

        if (p->stage_state == 0)
            continue;
                g_mode_work.stage_slide_frame++;
        if (g_mode_work.stage_slide_frame > 30)
            g_mode_work.stage_slide_frame = 30;
        if (side == 0)
            dx = -(g_mode_work.stage_slide_frame * (640.0f / 30.0f)) + 640.0f;
        else
            dx = g_mode_work.stage_slide_frame * (640.0f / 30.0f) + -640.0f;
        info = stage_get_data(stage_get_variant_id(stage, g_mode_work.variant));
        {
            Box b;
            b.x = dx + side * 320.0f + 20.0f;
            b.y = y0;
            b.w = 280.0f;
            b.h = h0;
            b.z = 500.0f;
            menu_draw_rounded_outline(&b, 10.0f, 0xFFE0E0E0);
            ++b.x;
            ++b.y;
            b.z += 10.0f;
            b.w -= 2.0f;
            b.h -= 2.0f;
            menu_draw_rounded_box_opaque(&b, 10.0f, 0xFF080808);

            b.x = dx + 255.0f;
            b.y = y0 + h0 + -80.0f;
            b.w = 150.0f;
            b.h = 80.0f;
            b.z = 490.0f;
            menu_draw_rounded_outline(&b, 10.0f, 0xFFE0E0E0);
            ++b.x;
            ++b.y;
            b.z += 20.0f;
            b.w -= 2.0f;
            b.h -= 2.0f;
            menu_draw_rounded_box_opaque(&b, 10.0f, 0xFF080808);

            select_draw_your_choice_label(i * 320.0f - dx + 160.0f, 250.0f, 600.0f);

            if (g_mode_work.stage_slide_frame >= 30) {
                int frame;
                int s0, s1;
                float name_y;
                float px, py, cx;

                text_set_proportional(1);
                text_printf(g_select_small_text_style, 1, 128, 600.0f);
                text_printf_centered(side * 360.0f + 140.0f, y0 + 25.0f, g_select_stage_prompt_text);
                if (i == 0)
                    text_printf(g_select_color_fmt.s, 6);
                else
                    text_printf(g_select_color_fmt.s, 4);
                text_printf(g_select_stage_prompt_front_style, 255, 610.0f);
                text_printf_centered(side * 360.0f + 140.0f, y0 + 25.0f, g_select_stage_prompt_text);

                if (g_system_paused != 0)
                    frame = 30;
                else
                    frame = g_system_tick;
                text_printf(g_select_stage_player_style, 1.5f, (unsigned char)(math_sin_turns((frame % 60) / 60.0f) * 40.0f + 200.0f));
                text_printf_centered(side * 108.0f + 266.0f, y0 + 12.0f, g_select_stage_player_fmt, i + 1);
                text_printf(g_select_stage_small_style, 1.0f, 255);

                s0 = stage_get_variant_id(stage, 0);
                s1 = stage_get_variant_id(stage, 1);
                if (s0 != s1 && stage_is_unlocked(s1) != 0) {
                    text_printf_centered(side * 320.0f - side * 80.0f + 200.0f, y0 + h0 + -40.0f, g_select_stage_variant_press_fmt, 4);
                    text_printf_centered(side * 320.0f - side * 80.0f + 200.0f, y0 + h0 + -20.0f, g_select_stage_variant_name_fmt, g_stage_variant_labels[stage]);
                    name_y = y0 + h0 + -60.0f;
                } else {
                    name_y = y0 + h0 + -40.0f;
                }

                if (p->stage_state == 2) {
                    if (g_mode_work.frame % 10 < 5)
                        text_printf(g_select_stage_name_style.s, 2, 255, 600.0f);
                    else
                        text_printf(g_select_stage_name_style.s, 5, 255, 600.0f);
                } else {
                    text_printf(g_select_stage_name_style.s, 5, 255, 600.0f);
                }

                if (stage == 0)
                    text_printf_centered(side * 320.0f - side * 80.0f + 200.0f, name_y, g_select_string_fmt.s, g_select_stage_random_name);
                else
                    text_printf_centered(side * 320.0f - side * 80.0f + 200.0f, name_y, g_select_string_fmt.s, *info);

                px = i * 320.0f + 32.0f;
                py = 100.0f;
                cx = px + 128.0f;
                if (stage == 0) {
                    text_printf_centered(cx, 140.0f, g_select_stage_random_preview_fmt, 4, 255, 550.0f);
                } else if (stage_get_variant_id(stage, g_mode_work.variant) < g_mode_work.preview_stage) {
                    Vec4 v[8];
                    Vec4 uv[4];
                    unsigned int c[4];
                    unsigned int tsp = 0x94B000EA, tcw;
                    TexEntry *t;

                    c[0] = c[1] = c[2] = c[3] = 0xFFFFFFFF;
                    v[0].z = v[1].z = v[2].z = v[3].z = v[4].z = v[5].z = v[6].z = v[7].z = 550.0f;
                    v[0].x = px;          v[0].y = py;
                    v[1].x = px + 256.0f; v[1].y = py;
                    v[2].x = px;          v[2].y = 132.0f;
                    v[3].x = px + 256.0f; v[3].y = 132.0f;
                    v[4].x = px;          v[4].y = 164.0f;
                    v[5].x = px + 256.0f; v[5].y = 164.0f;
                    v[6].x = px;          v[6].y = 196.0f;
                    v[7].x = px + 256.0f; v[7].y = 196.0f;
                    uv[0].x = 0.0f; uv[0].y = 0.0f;
                    uv[1].x = 1.0f; uv[1].y = 0.0f;
                    uv[2].x = 0.0f; uv[2].y = 1.0f;
                    uv[3].x = 1.0f; uv[3].y = 1.0f;
                    t = &g_texture_table[g_mode_work.stage_tex[stage_get_variant_id(stage, g_mode_work.variant)][0]];
                    tcw = ((t->addr >> 3) & 0x1FFFFF) | t->format;
                    render_submit_texture_strip(v, uv, c, 4, 2, 0x8288000A, 0xC8000000, tsp, tcw);
                    t = &g_texture_table[g_mode_work.stage_tex[stage_get_variant_id(stage, g_mode_work.variant)][1]];
                    tcw = ((t->addr >> 3) & 0x1FFFFF) | t->format;
                    render_submit_texture_strip(v + 2, uv, c, 4, 2, 0x8288000A, 0xC8000000, tsp, tcw);
                    t = &g_texture_table[g_mode_work.stage_tex[stage_get_variant_id(stage, g_mode_work.variant)][2]];
                    tcw = ((t->addr >> 3) & 0x1FFFFF) | t->format;
                    render_submit_texture_strip(v + 4, uv, c, 4, 2, 0x8288000A, 0xC8000000, tsp, tcw);
                } else {
                    text_printf_centered(cx, 140.0f, g_select_stage_please_wait_fmt, 6, 255, 550.0f);
                }

                {
                    Box b2;
                    unsigned int cols[9];
                    int round[4] = { 1, 1, 1, 1 };
                    cols[4] = cols[5] = cols[6] = cols[7] = 0;
                    cols[8] = 0xFF1B1478;
                    cols[1] = 0xFFE0E0E0;
                    cols[3] = 0xFFD0D0D0;
                    cols[0] = cols[2] = 0xFF808080;
                    b2.x = px + -7.0f;
                    b2.y = 93.0f;
                    b2.w = 270.0f;
                    b2.h = 110.0f;
                    b2.z = 540.0f;
                    menu_draw_gradient_box_opaque(&b2, 10.0f, cols, round);
                }
            }
        }
        {
            StageIcon icon = { 0, 0.5f, 0.0f, 0.0f, 500.0f, 0.1f, 0.0f, 0.0f, 160.0f, 200.0f, 1000.0f, 4096.0f, -6.0f, 0.7f };
            for (j = 0; j < g_mode_work.nstage; j++) {
                int sid = g_mode_work.stage_list[j];

                stage_place_fighters(sid);
                icon.p0 = g_fighters[0].position;
                icon.p1 = g_fighters[1].position;
                icon.rx = -g_stage_center_point->x / 1000.0f;
                icon.ry = -g_stage_center_point->y / 1000.0f;
                icon.x = (float)((j % 4) * 54 + 70) + side * 320.0f + dx;
                icon.y = (float)((j / 4) * 50) + y0 + 90.0f;
                icon.id = g_stage_icon_shapes[sid];
                icon.variant = stage_get_variant_id(sid, 0);
                icon.rot = g_mode_work.stage_rot[j];
                if (j != 0) {
                    int a0 = stage_get_variant_id(sid, 0);
                    int c;
                    int a1 = stage_get_variant_id(sid, 1);

                    if (save_is_stage_seen(a0) == 0 || (sid == stage && g_mode_work.variant == 1 && save_is_stage_seen(a1) == 0)) {
                        c = g_system_tick % 7;

                        text_set_alpha(0x94000000, 255);
                        text_printf(g_select_new_mark_style, c, 0.9f, 1.2f, 255);
                        text_printf_centered(icon.x, icon.y, g_select_stage_new_mark_fmt, 2000.0f, 255);
                        text_printf(g_select_text_scale_xy_fmt, 1.0f, 1.0f);
                    } else if (save_is_stage_seen(a1) == 0 && stage_is_unlocked(a1) != 0) {
                        c = (g_system_tick / 3) % 7;

                        text_set_alpha(0x94000000, 96);
                        text_printf(g_select_new_mark_style, c, 0.9f, 1.2f, 96);
                        text_printf_centered(icon.x, icon.y, g_select_stage_new_mark_fmt, 2000.0f, 255);
                        text_printf(g_select_text_scale_xy_fmt, 1.0f, 1.0f);
                    }
                }
                text_set_alpha(0x94000000, 255);
                if (sid == stage) {
                    icon.scale = 2.3f;
                    icon.z = 1200.0f;
                    icon.light = 1.0f;
                    icon.flag = 0;
                    icon.variant = stage_get_variant_id(sid, g_mode_work.variant);
                    if (g_system_paused == 0)
                        g_mode_work.stage_rot[j] += 0.003f;
                    select_draw_stage_model(&icon);
                    if (sid != 0) {
                        icon.flag = 1;
                    } else {
                        icon.flag = 0;
                        text_printf_centered(icon.x, icon.y + -40.0f, g_select_stage_question_scaled_fmt, 11, 255, 2000.0f, 1.1f);
                        text_printf(g_select_scale_fmt, 1.0f);
                    }
                    icon.x = (1 - side) * 320 + 160;
                    icon.y = 360.0f;
                    icon.scale = 4.0f;
                } else {
                    icon.scale = 1.2f;
                    icon.z = 1000.0f;
                    icon.light = 0.7f;
                    icon.flag = 0;
                    if (g_system_paused == 0)
                        g_mode_work.stage_rot[j] += 0.001f;
                }
                if (sid == 0) {
                    if (sid == stage)
                        text_printf_centered(icon.x, icon.y + -60.0f, g_select_stage_question_scaled_fmt, 11, 255, 2000.0f, 1.5f);
                    else
                        text_printf_centered(icon.x, icon.y + -40.0f, g_select_stage_question_fmt, 11, 160, 1200.0f);
                    text_printf(g_select_scale_fmt, 1.0f);
                }
                icon.rot = g_mode_work.stage_rot[j];
                select_draw_stage_model(&icon);
            }
        }
        if (0) /* SHC regalloc barrier */ { (void)*(volatile int *)0x10040; (void)*(volatile int *)0x10040; (void)*(volatile int *)0x10040; (void)*(volatile int *)0x10040; (void)*(volatile int *)0x10040; (void)*(volatile int *)0x1009d; (void)*(volatile int *)0x1009d; (void)*(volatile int *)0x1009d; (void)*(volatile int *)0x1016d; (void)*(volatile int *)0x10198; (void)*(volatile int *)0x10198; (void)*(volatile int *)0x10198; (void)*(volatile int *)0x1022c; (void)*(volatile int *)0x1022c; (void)*(volatile int *)0x1022c; (void)*(volatile int *)0x102ff; (void)*(volatile int *)0x10326; (void)*(volatile int *)0x10326; (void)*(volatile int *)0x10326; (void)*(volatile int *)0x103b8; (void)*(volatile int *)0x103b8; (void)*(volatile int *)0x10424; (void)*(volatile int *)0x10424; (void)*(volatile int *)0x10424; (void)*(volatile int *)0x104a1; (void)*(volatile int *)0x104a1; (void)*(volatile int *)0x104a1; (void)*(volatile int *)0x10537; (void)*(volatile int *)0x10537; (void)*(volatile int *)0x105d4; (void)*(volatile int *)0x10631; }
    }
    if (0) /* SHC regalloc barrier */ { (void)*(volatile int *)0x10040; (void)*(volatile int *)0x1009d; (void)*(volatile int *)0x10198; (void)*(volatile int *)0x104a1; (void)*(volatile int *)0x105d4; (void)*(volatile int *)0x105d4; (void)*(volatile int *)0x10631; (void)*(volatile int *)0x10631; (void)*(volatile int *)0x10631; }
    text_set_proportional(0);
}

void select_draw_overlay(void)
{
    switch (g_mode_work.screen_kind) {
    case 0:
        if (g_mode_work.timer_on == 1)
            select_draw_timer();
        if (g_mode_work.panel_mode != 2 && g_mode_work.full_panels != 0)
            select_draw_prompt();
        if (g_mode_work.full_panels != 0)
            select_draw_player_panels();
        else
            select_draw_simple_screen();
        select_draw_stage_screen();
        select_draw_mode_name();
        break;
    case 1:
        select_draw_versus_screen();
        select_draw_stage_screen();
        break;
    case 2:
        select_draw_team_screen();
        select_draw_stage_screen();
        break;
    case 3:
        select_draw_opening_screen();
        scroll_draw();
        break;
    }
}