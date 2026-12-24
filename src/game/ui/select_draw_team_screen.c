/* @unit 8c0eac40-8c0eb340 -round=zero -speed */
/* Character select: the screen of a team battle. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define MEMBERS_PER_ROW 4
#define MEMBER_STEP_X 54.0f
#define MEMBER_STEP_Y 75.0f
#define MEMBER_SCALE 0.8387f
#define TEAM_SIZE_MAX 8
#define ARROW_COLOR 0xFFF0F0F0
#define BLINK_FRAMES 60.0f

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

extern char g_select_title_style[], g_select_scale_fmt[], g_select_third_costume_shadow_fmt[],
    g_select_third_costume_fmt[];
extern char g_select_weapon_name_style[], g_select_weapon_name_fmt[],
    g_select_prompt_shadow_style[], g_select_prompt_scale_style[];
extern char g_select_font_medium_code[], g_select_team_title[], g_select_team_versus_mark_fmt[];
extern char g_select_team_size_style[], g_select_team_size_fmt[], g_select_team_single_text[],
    g_select_team_suffix_text[];

extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_set_proportional(int n);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_character_icon(Portrait *p);
extern void select_draw_arrow(Vec4 *p, unsigned int color, int right, float w, float h);
extern float math_sin_turns(float a);

/* Draws the team battle select: for each player a box with the size of the team while that is being chosen, the
 * weapon, and up to eight portraits in two rows. Members that are left to chance have the question mark portrait,
 * and the place to fill next flickers. */
void select_draw_team_screen(void)
{
    Portrait portrait;
    Box box;
    Vec4 position;
    Color tint;
    int i, j;

    /* The title. */
    box.x = TITLE_X;
    box.y = TITLE_Y;
    box.w = TITLE_WIDTH;
    box.h = TITLE_HEIGHT;
    box.z = 100.0f;
    menu_draw_rounded_outline(&box, TITLE_CORNER, SC_COLOR_BLACK);
    --box.x;
    --box.y;
    box.z = box.z + 1.0f;
    menu_draw_rounded_box(&box, TITLE_CORNER, TITLE_COLOR);

    text_printf(g_select_title_style, 255, 11, 0.6f);
    text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, g_select_team_title, TITLE_TEXT_DEPTH);
    text_printf(g_select_scale_fmt, 1.0f);
    text_printf_centered(SC_SCREEN_CENTER_X, 150.0f, g_select_team_versus_mark_fmt, 11, 170.0f);

    g_select_team_flicker++;
    g_select_team_flicker &= 1;

    for (i = 0; i < 2; i++) {
        Pick *pick = &g_mode_work.pick[i];

        text_printf(g_select_font_medium_code);
        text_printf(g_select_prompt_shadow_style, 6, 255, 4);
        text_printf(g_select_prompt_scale_style, 1.0f, 0, 100.0f);
        text_set_proportional(1);

        box.x = i * PLAYER_STEP + 46.0f;
        box.y = 93.0f;
        box.w = 231.0f;
        box.h = 171.0f;
        box.z = 100.0f;
        menu_draw_rounded_box(&box, TITLE_CORNER, PANEL_COLOR);

        if (pick->panel_state != 0) {
            /* Choosing the size, with an arrow for each way it can change. */
            if ((pick->flags & 4) && pick->size_state == 1) {
                int text_color;
                int alpha;

                if (g_system_paused != 0)
                    text_color = 5;
                else
                    text_color = g_system_tick % 10;
                if (text_color > 5)
                    text_color = 4;
                else
                    text_color = 6;
                text_printf(g_select_team_size_style, text_color, 250.0f);
                if (pick->size > 1)
                    text_printf_centered(i * 320 + 160, 140.0f, g_select_team_size_fmt, pick->size);
                else
                    text_printf_centered(i * 320 + 160, 140.0f, g_select_team_single_text);
                text_printf_centered(i * 320 + 160, 194.0f, g_select_team_suffix_text);

                position.y = box.y + box.h / 2.0f;
                position.z = 250.0f;
                tint.w = ARROW_COLOR;
                alpha = math_sin_turns(pick->pulse_frame / BLINK_FRAMES) * SC_COLOR_MAX_F;
                if (alpha < 0)
                    alpha = -alpha;
                tint.b[3] = alpha;
                if (g_system_paused == 0)
                    pick->pulse_frame++;
                if (pick->size > 1) {
                    position.x = i * 320 + 75.0f;
                    select_draw_arrow(&position, tint.w, 0, 16.0f, 32.0f);
                }
                if (pick->size < TEAM_SIZE_MAX) {
                    position.x = i * 320 + 245.0f;
                    select_draw_arrow(&position, tint.w, 1, 16.0f, 32.0f);
                }
            }

            if (pick->weapon != -1) {
                text_printf(g_select_weapon_name_style, 6, 255);
                text_printf_centered(i * PLAYER_STEP + 160.0f, 268.0f, g_select_weapon_name_fmt,
                                     300.0f, 16, g_select_weapon_labels[pick->weapon]);
                text_printf_centered(i * PLAYER_STEP + 158.0f, 266.0f, g_select_weapon_name_fmt,
                                     302.0f, 255, g_select_weapon_labels[pick->weapon]);
            }

            for (j = 0; j < pick->size; j++) {
                /* The members. */
                portrait.x = i * PLAYER_STEP -
                             (j / MEMBERS_PER_ROW) * (MEMBERS_PER_ROW * MEMBER_STEP_X) +
                             j * MEMBER_STEP_X + 80.0f;
                portrait.y = (j / MEMBERS_PER_ROW) * MEMBER_STEP_Y + 140.0f;
                portrait.z = 200.0f;
                portrait.scale = MEMBER_SCALE;
                portrait.light = 0.9f;
                portrait.alpha = 1.0f;
                if (!(pick->flags & 4) || (j >= pick->random_from && pick->random_from >= 0)) {
                    portrait.tex = g_mode_work.portraits[0];
                } else if (pick->fighters[j] >= 0) {
                    portrait.tex =
                        g_mode_work.portraits[pick->fighters[j] * 2 + (pick->costumes[j] & 1)];
                } else {
                    portrait.tex = -1;
                    if (j == pick->count && pick->panel_state == 2)
                        portrait.tex -= g_select_team_flicker + 1;
                }
                portrait.w = PORTRAIT_WIDTH;
                portrait.h = PORTRAIT_HEIGHT;
                menu_draw_character_icon(&portrait);
                if (pick->costumes[j] == SC_COSTUME_EXTRA && pick->fighters[j] != 0) {
                    text_printf_centered(portrait.x + 2.0f, portrait.y + 22.0f,
                                         g_select_third_costume_shadow_fmt, 6, 32, 210.0f);
                    text_printf_centered(portrait.x, portrait.y + 20.0f, g_select_third_costume_fmt,
                                         255, 215.0f);
                }
            }
        }
    }
    text_set_proportional(0);
}
