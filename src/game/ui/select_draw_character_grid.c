/* @unit 8c0e8e80-8c0e9700 @data 8c136580-8c136590 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    float x, y, z;
    float w, h;
    float scale;
    float light;
    float alpha;
    int tex;
} Portrait;

typedef struct {
    float x, y, z;
    int side;
    int unk_10;
} PlayerMarker;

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
    char unk_1E[0x34 - 0x1E];
    int dimmed;
    float unk_38;
    unsigned int pulse_frame;
    char unk_40[0x8C - 0x40];
    int cursor_state;
    int unk_90;
    int unk_94;
    int unk_98;
} Pick;

typedef struct {
    char unk_000[0x64];
    Pick pick[2];
    char unk_19C[0x1C0 - 0x19C];
    int ncol[2];
    int nrow;
    int grid[2][11];
    char unk_224[0x4EC - 0x224];
    int portraits[44];
    char unk_59C[0x86C - 0x59C];
    float scale[22];
    char unk_8C4[0x9E4 - 0x8C4];
    int (*get_use_count)(int);
} SelectScene;

typedef struct {
    char unk_0000[0x7878];
    int pad;
    char unk_787C[0x86DC - 0x787C];
} Player;

extern SelectScene g_mode_work;
extern Player g_fighters[];
extern int g_system_paused;
extern int g_system_tick;
extern int g_match_rule;
extern int g_select_new_mark_enabled;
extern int g_select_grid_pulse_timer;

extern char g_select_debug_pair_fmt[];
extern char g_select_new_mark_style[];
extern char g_select_new_mark_fmt[];
extern char g_select_text_scale_xy_fmt[];

extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_set_alpha(unsigned int a, int b);
extern void select_draw_player_marker(PlayerMarker *p);
extern void menu_draw_character_icon(Portrait *p);
extern void hud_draw_icon(float x, float y, float z, float size, int number);
extern float math_sin_turns(float a);

void select_draw_character_grid(void)
{
    Portrait s;
    int unused_120[1];
    float z = 0.5f;
    int sel[2] = { -1, -1 };
    int dim[2] = { 0, 0 };
    PlayerMarker fp;
    float x, y, dx;
    float w, h;
    int i, j;
    unsigned int k;
    for (k = 0; k < 2; k++) {
        text_printf_centered(320.0f, 240.0f, g_select_debug_pair_fmt, 5000.0f, g_mode_work.pick[k].cursor_state);
        if (g_mode_work.pick[k].cursor_state != 0) {
            sel[k] = g_mode_work.pick[k].fighter;
            dim[k] = g_mode_work.pick[k].dimmed;
            if (0) /* SHC regalloc barrier */ { g_mode_work.scale[0] = 240.0f; g_mode_work.scale[0] = 240.0f; g_mode_work.scale[0] = 240.0f; g_mode_work.scale[0] = 240.0f; g_mode_work.scale[0] = 5000.0f; g_mode_work.scale[0] = 5000.0f; }
        }
    }
    if (g_mode_work.nrow == 1) {
        dx = 62.0f * 0.8847f + 4.0f;
        w = 62.0f;
        h = 88.0f;
        y = 370.0f;
    } else {
        dx = 62.0f * 0.8847f + 4.0f;
        w = 62.0f;
        h = 88.0f;
        y = 414.0f;
    }
    s.w = w;
    s.h = h;
    if (0) /* SHC regalloc barrier */ { g_mode_work.scale[0] = h; }
    fp.z = 5.01f;

    for (i = 0; i < g_mode_work.nrow; i++) {
        x = -((dx * g_mode_work.ncol[i] + 4.0f) / 2.0f) + dx / 2.0f + 320.0f;
        for (j = 0; j < g_mode_work.ncol[i]; j++) {
            int id = g_mode_work.grid[i][j];
            int tex = g_mode_work.portraits[id * 2];

            s.x = x;
            s.y = y;
            s.z = z;
            s.tex = tex;
            s.scale = g_mode_work.scale[id] * 0.8847f;
            fp.x = x;
            fp.y = y;
            fp.unk_10 = 0;
            if (sel[0] == id || sel[1] == id) {
                g_mode_work.scale[id] = 1.13f;
                if (sel[0] == id && sel[1] == id) {
                    s.scale = 1.0f;
                    fp.side = 0;
                    select_draw_player_marker(&fp);
                    if (g_system_paused == 0) {
                        g_select_grid_pulse_timer++;
                        g_select_grid_pulse_timer %= 120;
                    }
                    if (dim[0] != 0)
                        s.light = 0.3f;
                    else
                        s.light = 1.0f;
                    s.alpha = math_sin_turns(g_select_grid_pulse_timer / 120.0f) * 0.5f + 0.5f;
                    menu_draw_character_icon(&s);
                    if (id == 21) {
                        hud_draw_icon(s.x - s.scale * 12.0f, s.y + s.scale * 10.0f, s.z + 1.0f, 24.0f, 4);
                        hud_draw_icon(s.x - s.scale * 0.0f, s.y + s.scale * 10.0f, s.z + 1.1f, 24.0f, 4);
                    }
                    fp.side = 1;
                    select_draw_player_marker(&fp);
                    if (dim[1] != 0)
                        s.light = 0.3f;
                    else
                        s.light = 1.0f;
                    s.z += 0.01f;
                    s.alpha = math_sin_turns((120 - g_select_grid_pulse_timer) / 120.0f) * 0.5f + 0.5f;
                    s.tex++;
                    fp.z += 0.01f;
                } else {
                    Pick *p;
                    int side;
                    float light;

                    side = 0;
                    p = &g_mode_work.pick[0];
                    if (sel[1] == id) {
                        p = &g_mode_work.pick[1];
                        side = 1;
                    }
                    s.tex += p->costume & 1;
                    s.scale = 1.0f;
                    if (p->cursor_state == 2) {
                        light = 1.0f;
                    } else {
                        light = (math_sin_turns(p->pulse_frame / 33.0f) * 0.15f + 0.75f) * 0.95f;
                        if (g_system_paused == 0)
                            p->pulse_frame++;
                        if (dim[side] != 0)
                            light = 0.3f;
                    }
                    if (g_match_rule == 11 || g_match_rule == 13) {
                        if (p->pad == &g_fighters[0].pad)
                            side = 0;
                        else
                            side = 1;
                    }
                    if (0) /* SHC regalloc barrier */ { g_select_grid_pulse_timer = 301; g_mode_work.nrow = side; g_mode_work.nrow = side; fp.side = 1; }
                    fp.side = side;
                    fp.z = side + 5.01f;
                    select_draw_player_marker(&fp);
                    s.alpha = 1.0f;
                    s.light = light;
                    s.z = side + 3.0f;
                    z += 0.2f;
                }
            } else {
                float l = 0.5f;
                s.alpha = 1.0f;
                s.light = l;
            }
            menu_draw_character_icon(&s);
            if (id == 21) {
                if (0) /* SHC regalloc barrier */ { g_mode_work.scale[0] = 24.0f; }
                hud_draw_icon(s.x - s.scale * 12.0f, s.y + s.scale * 10.0f, s.z + 1.0f, 24.0f, 4);
                hud_draw_icon(s.x - s.scale * 6.0f, s.y + s.scale * 10.0f, s.z + 1.1f, 24.0f, 4);
            }
            if (g_mode_work.get_use_count(id) < 0 && id != 0 && g_select_new_mark_enabled != 0) {
                int c = g_system_tick % 7;

                text_set_alpha(0x94000000, 255);
                text_printf(g_select_new_mark_style, c, s.scale * 0.9f, s.scale * 1.2f, 255);
                text_printf_centered(s.x, s.y + -30.0f, g_select_new_mark_fmt, s.z + 1.0f);
                text_printf(g_select_text_scale_xy_fmt, 1.0f, 1.0f);
            }
            x += dx;
        }
        if (0) /* SHC regalloc barrier */ g_mode_work.scale[0] = x;
            if (0) { g_select_new_mark_enabled = 322; }
        y -= 84.0f;
    }
        if (0) /* SHC regalloc barrier */ g_system_tick = 323;
    for (k = 0; k < 22; k++) {
        g_mode_work.scale[k] -= 0.04f;
        if (g_mode_work.scale[k] < 1.0f)
            g_mode_work.scale[k] = 1.0f;
    }
}
