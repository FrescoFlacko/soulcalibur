/* @unit 8c0e8e80-8c0e9700 @data 8c136580-8c136590 -round=zero -speed */
/* Character select: the grid of portraits. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define PORTRAIT_WIDTH 62.0f
#define PORTRAIT_HEIGHT 88.0f
#define PORTRAIT_SCALE 0.8847f
#define PORTRAIT_GAP 4.0f
#define CHOSEN_SCALE 1.13f
#define SHRINK_SPEED 0.04f
#define PULSE_FRAMES 120
#define LIGHT_DIM 0.3f
#define ROW_STEP 84.0f
#define FIGHTER_COUNT 22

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

/* Draws the portraits of the character select, from the bottom row up. The portrait under a cursor grows and
 * shrinks back when the cursor leaves. If both cursors are on one character, the portraits of both costumes fade
 * into each other; characters that were never used have a NEW mark. */
void select_draw_character_grid(void)
{
    Portrait portrait;
    int unused_120[1];
    float z = 0.5f;
    int chosen[2] = {-1, -1};
    int dimmed[2] = {0, 0};
    PlayerMarker marker;
    float x, y, step_x;
    float w, height;
    int i, j;
    unsigned int side_no;
    for (side_no = 0; side_no < 2; side_no++) {
        text_printf_centered(SC_SCREEN_CENTER_X, SC_SCREEN_CENTER_Y, g_select_debug_pair_fmt,
                             5000.0f, g_mode_work.pick[side_no].cursor_state);
        if (g_mode_work.pick[side_no].cursor_state != 0) {
            chosen[side_no] = g_mode_work.pick[side_no].fighter;
            dimmed[side_no] = g_mode_work.pick[side_no].dimmed;
            if (0) /* SHC regalloc barrier */ {
                g_mode_work.scale[0] = 240.0f;
                g_mode_work.scale[0] = 240.0f;
                g_mode_work.scale[0] = 240.0f;
                g_mode_work.scale[0] = 240.0f;
                g_mode_work.scale[0] = 5000.0f;
                g_mode_work.scale[0] = 5000.0f;
            }
        }
    }
    if (g_mode_work.nrow == 1) {
        step_x = PORTRAIT_WIDTH * PORTRAIT_SCALE + PORTRAIT_GAP;
        w = PORTRAIT_WIDTH;
        height = PORTRAIT_HEIGHT;
        y = 370.0f;
    } else {
        step_x = PORTRAIT_WIDTH * PORTRAIT_SCALE + PORTRAIT_GAP;
        w = PORTRAIT_WIDTH;
        height = PORTRAIT_HEIGHT;
        y = 414.0f;
    }
    portrait.w = w;
    portrait.h = height;
    if (0) /* SHC regalloc barrier */ {
        g_mode_work.scale[0] = height;
    }
    marker.z = 5.01f;

    for (i = 0; i < g_mode_work.nrow; i++) {
        /* Centre each row. */
        x = -((step_x * g_mode_work.ncol[i] + 4.0f) / 2.0f) + step_x / 2.0f + 320.0f;
        for (j = 0; j < g_mode_work.ncol[i]; j++) {
            int id = g_mode_work.grid[i][j];
            int texture = g_mode_work.portraits[id * 2];

            portrait.x = x;
            portrait.y = y;
            portrait.z = z;
            portrait.tex = texture;
            portrait.scale = g_mode_work.scale[id] * PORTRAIT_SCALE;
            marker.x = x;
            marker.y = y;
            marker.unk_10 = 0;
            if (chosen[0] == id || chosen[1] == id) {
                g_mode_work.scale[id] = CHOSEN_SCALE;
                if (chosen[0] == id && chosen[1] == id) {
                    /* Both players are on this character. */
                    portrait.scale = 1.0f;
                    marker.side = 0;
                    select_draw_player_marker(&marker);
                    if (g_system_paused == 0) {
                        g_select_grid_pulse_timer++;
                        g_select_grid_pulse_timer %= PULSE_FRAMES;
                    }
                    if (dimmed[0] != 0)
                        portrait.light = LIGHT_DIM;
                    else
                        portrait.light = 1.0f;
                    portrait.alpha =
                        math_sin_turns(g_select_grid_pulse_timer / (float)PULSE_FRAMES) * 0.5f +
                        0.5f;
                    menu_draw_character_icon(&portrait);
                    if (id == SC_CHAR_MAXI_TWO_NUNCHAKU) {
                        hud_draw_icon(portrait.x - portrait.scale * 12.0f,
                                      portrait.y + portrait.scale * 10.0f, portrait.z + 1.0f, 24.0f,
                                      4);
                        hud_draw_icon(portrait.x - portrait.scale * 0.0f,
                                      portrait.y + portrait.scale * 10.0f, portrait.z + 1.1f, 24.0f,
                                      4);
                    }
                    marker.side = 1;
                    select_draw_player_marker(&marker);
                    if (dimmed[1] != 0)
                        portrait.light = LIGHT_DIM;
                    else
                        portrait.light = 1.0f;
                    portrait.z += 0.01f;
                    portrait.alpha = math_sin_turns((PULSE_FRAMES - g_select_grid_pulse_timer) /
                                                    (float)PULSE_FRAMES) *
                                         0.5f +
                                     0.5f;
                    portrait.tex++;
                    marker.z += 0.01f;
                } else {
                    Pick *pick;
                    int side;
                    float light;

                    side = 0;
                    /* One player is on it: the light pulses until the character is chosen. */
                    pick = &g_mode_work.pick[0];
                    if (chosen[1] == id) {
                        pick = &g_mode_work.pick[1];
                        side = 1;
                    }
                    portrait.tex += pick->costume & 1;
                    portrait.scale = 1.0f;
                    if (pick->cursor_state == 2) {
                        light = 1.0f;
                    } else {
                        light = (math_sin_turns(pick->pulse_frame / 33.0f) * 0.15f + 0.75f) * 0.95f;
                        if (g_system_paused == 0)
                            pick->pulse_frame++;
                        if (dimmed[side] != 0)
                            light = LIGHT_DIM;
                    }
                    if (g_match_rule == SC_RULE_EXHIBITION_THEATER ||
                        g_match_rule == SC_RULE_CHARACTER_PROFILES) {
                        if (pick->pad == &g_fighters[0].pad)
                            side = 0;
                        else
                            side = 1;
                    }
                    if (0) /* SHC regalloc barrier */ {
                        g_select_grid_pulse_timer = 301;
                        g_mode_work.nrow = side;
                        g_mode_work.nrow = side;
                        marker.side = 1;
                    }
                    marker.side = side;
                    marker.z = side + 5.01f;
                    select_draw_player_marker(&marker);
                    portrait.alpha = 1.0f;
                    portrait.light = light;
                    portrait.z = side + 3.0f;
                    z += 0.2f;
                }
            } else {
                float dim_light = 0.5f;
                portrait.alpha = 1.0f;
                portrait.light = dim_light;
            }
            menu_draw_character_icon(&portrait);
            if (id == SC_CHAR_MAXI_TWO_NUNCHAKU) {
                if (0) /* SHC regalloc barrier */ {
                    g_mode_work.scale[0] = 24.0f;
                }
                hud_draw_icon(portrait.x - portrait.scale * 12.0f,
                              portrait.y + portrait.scale * 10.0f, portrait.z + 1.0f, 24.0f, 4);
                hud_draw_icon(portrait.x - portrait.scale * 6.0f,
                              portrait.y + portrait.scale * 10.0f, portrait.z + 1.1f, 24.0f, 4);
            }
            /* Never used: a flickering NEW mark. */
            if (g_mode_work.get_use_count(id) < 0 && id != 0 && g_select_new_mark_enabled != 0) {
                int mark_color = g_system_tick % 7;

                text_set_alpha(SC_BLEND_ALPHA, SC_COLOR_MAX);
                text_printf(g_select_new_mark_style, mark_color, portrait.scale * 0.9f,
                            portrait.scale * 1.2f, 255);
                text_printf_centered(portrait.x, portrait.y + -30.0f, g_select_new_mark_fmt,
                                     portrait.z + 1.0f);
                text_printf(g_select_text_scale_xy_fmt, 1.0f, 1.0f);
            }
            x += step_x;
        }
        if (0) /* SHC regalloc barrier */
            g_mode_work.scale[0] = x;
        if (0) {
            g_select_new_mark_enabled = 322;
        } /* SHC regalloc barrier */
        y -= ROW_STEP;
    }
    if (0) /* SHC regalloc barrier */
        g_system_tick = 323;
    for (side_no = 0; side_no < FIGHTER_COUNT; side_no++) {
        /* Let all portraits shrink back to their size. */
        g_mode_work.scale[side_no] -= SHRINK_SPEED;
        if (g_mode_work.scale[side_no] < 1.0f)
            g_mode_work.scale[side_no] = 1.0f;
    }
}
