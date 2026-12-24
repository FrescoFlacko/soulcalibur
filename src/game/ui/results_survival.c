/* @unit 8c0f8a00-8c0f99e0 -round=zero -speed */
/* Results: the survival mode, and the start and end of all results screens. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

/* The grid of beaten opponents. */
#define OPPONENTS_PER_ROW 7
#define OPPONENT_STEP_X 80
#define OPPONENT_STEP_Y 100
#define OPPONENT_SCALE 0.8f
#define FIGHTER_COUNT 22
#define NAME_WIDTH_MAX 140.0f /* a longer name is aligned to the right edge */
#define MESSAGE_FRAMES 240
#define SLIDE_FRAMES 30
#define EXIT_FRAMES 10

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

typedef struct {
    int own_pick[2];
    int wins[22];
} SurvivalWork;

typedef struct {
    char unk_00[2];
    unsigned short trigger;
    char unk_04[16 - 4];
} Pad;

typedef struct {
    int mode;
    int unk_04;
    int count;
    char unk_00C[0xD0 - 0x0C];
    int tex[44];
    int wait;
    int slide_frame;
    int message_time;
    int voice_pending;
    float ratio;
    int finished;
    int order[22];
    int total;
    int rank;
    int score;
    Pad *pad;
} ResultsWork;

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

typedef struct {
    unsigned int c[4];
} Colors;

typedef struct {
    char *unk_00;
    char *unk_04;
    char unk_08[0x6C - 0x08];
} FighterName;

typedef struct {
    char *a, *b;
} Praise;

extern ResultsWork *g_results_work;
extern Praise g_survival_praise_texts[];
extern SurvivalWork g_battle_mode_work;
extern int g_match_rule;
extern int g_game_time;
extern struct {
    Pad pad[8];
} g_system;
extern int g_system_tick;
extern int g_work_ram;
extern unsigned int g_scroll_plane_color;
extern void *g_portrait_data[];
extern char *g_ranking_ordinals[];
extern char *g_character_profile_table[][27];
extern Colors g_results_total_bar_colors;
extern char s_results_fmt_title_style[], s_results_fmt_scale[], s_results_fmt_depth[],
    s_results_fmt_name_style[], s_results_fmt_name[], s_results_fmt_name_highlight[];
extern char s_results_title_survival[], s_results_title_extra_survival[],
    s_results_fmt_portrait_style[], s_results_fmt_defeated_mark[], s_results_fmt_portrait_count[],
    s_results_fmt_rank_blink_style[];
extern char s_results_fmt_scale_xy, s_results_fmt_top_rank[], s_results_fmt_top_rank_shadow[],
    s_results_fmt_you_ranked[], s_results_fmt_you_ranked_shadow[], s_results_fmt_need_practice[];
extern char s_results_fmt_alpha[], s_results_fmt_total_wins_measure[],
    s_results_fmt_total_win_single[], s_results_fmt_total_wins[], s_results_fmt_total_wins_100[];
extern void *memset(void *p, int c, unsigned int n);
extern void replay_draw_exit_prompt(int mode);
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_set_position(float x, float y);
extern void text_set_alpha(int a, int b);
extern float text_measure(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void texture_free_all_pages(void);
extern void scroll_reset(void);
extern int scroll_load_texture(int a, int b, int size, int d, void *p);
extern void scroll_draw(void);
extern void scroll_load_numbered_picture(int a, int b);
extern void fighter_play_sound(Fighter *f, int n);
extern int ranking_find_rank(int id, int score, int kind);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_slanted_bar(Box *p, float slant, Colors *color);
extern void menu_draw_character_icon(Portrait *p);
extern void results_build_team_bouts(void);
extern int results_update_team_battle(void);
extern int results_update_time_attack(void);

void results_sort_survival_wins(void)
{
    int i, j;
    int *score = g_battle_mode_work.wins;

    g_results_work->total = 0;
    for (i = 0; i < FIGHTER_COUNT; i++) {
        if (g_battle_mode_work.wins[i] > 0)
            g_results_work->total += g_battle_mode_work.wins[i];
    }
    for (i = 0; i < FIGHTER_COUNT; i++)
        g_results_work->order[i] = i;
    for (i = FIGHTER_COUNT; i != 0; i--) {
        for (j = 0; j < FIGHTER_COUNT - 1; j++) {
            int first = g_results_work->order[j];
            int second = g_results_work->order[j + 1];

            if (g_battle_mode_work.wins[first] < g_battle_mode_work.wins[second]) {
                g_results_work->order[j] = second;
                g_results_work->order[j + 1] = first;
            }
        }
    }
}

/* Runs and draws the results of survival and extra survival; returns 1 when they have been shown in full. The
 * opponents appear one every 11 frames, with the number of wins over each. Then the total and the message about
 * the rank slide in; A or X shows and hides the message. */
int results_update_survival(void)
{
    SurvivalWork *work = &g_battle_mode_work;
    int i;
    float x, y;

    text_set_proportional(1);
    {
        Box box;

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
    }
    text_printf(s_results_fmt_title_style, 255, 11, 0.6f);
    if (g_match_rule == SC_RULE_SURVIVAL)
        text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, s_results_title_survival,
                             TITLE_TEXT_DEPTH);
    else
        text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, s_results_title_extra_survival,
                             TITLE_TEXT_DEPTH);
    text_printf(s_results_fmt_scale, 1.0f);
    text_printf(s_results_fmt_portrait_style, 255, TITLE_TEXT_DEPTH);
    {
        Portrait portrait;

        /* The defeated opponents, seven to a row. */
        portrait.w = PORTRAIT_WIDTH;
        portrait.h = PORTRAIT_HEIGHT;
        portrait.scale = OPPONENT_SCALE;
        portrait.light = 1.0f;
        portrait.alpha = 1.0f;
        portrait.z = 100.0f;
        for (i = 0; i < g_results_work->count; i++) {
            float x = i % OPPONENTS_PER_ROW * OPPONENT_STEP_X + 80;
            float y = i / OPPONENTS_PER_ROW * OPPONENT_STEP_Y + 120;
            int opponent = g_results_work->order[i];

            if (work->wins[opponent] <= 0) {
                g_results_work->finished = 1;
                break;
            }
            portrait.x = x;
            if (0) /* SHC regalloc barrier */
                y = 0.0f;
            portrait.y = y;
            portrait.tex = g_results_work->tex[opponent * 2];
            menu_draw_character_icon(&portrait);
            text_printf(s_results_fmt_scale, 1.5f);
            text_printf_centered(x - 20.0f, y - 20.0f, s_results_fmt_defeated_mark, 2);
            text_printf(s_results_fmt_scale, 1.0f);
            text_printf_centered(x, y + 40.0f, s_results_fmt_portrait_count, 7,
                                 work->wins[opponent]);
        }
    }
    {
        Portrait portrait;
        /* The player's character. */
        int id = *(int *)work;
        int color = work->own_pick[1];
        char *name;
        float w;

        portrait.x = 550.0f;
        portrait.y = 350.0f;
        portrait.z = 100.0f;
        portrait.w = PORTRAIT_WIDTH;
        portrait.h = PORTRAIT_HEIGHT;
        portrait.scale = 1.3f;
        portrait.light = 1.0f;
        portrait.alpha = 1.0f;
        portrait.tex = g_results_work->tex[id * 2 + (color & 1)];
        menu_draw_character_icon(&portrait);
        name = g_character_profile_table[id][0];
        text_printf(s_results_fmt_name_style, 7, 16, 100.0f);
        text_set_alpha(SC_BLEND_ALPHA, SC_COLOR_MAX);
        w = text_measure(s_results_fmt_name, name);
        if (w > NAME_WIDTH_MAX) {
            text_set_position(620.0f - w, 420.0f);
            text_printf(s_results_fmt_name, name);
            text_set_position(618.0f - w, 418.0f);
            text_printf(s_results_fmt_name_highlight, 255, name);
        } else {
            text_printf_centered(550.0f, 420.0f, s_results_fmt_name, name);
            text_printf_centered(548.0f, 418.0f, s_results_fmt_name_highlight, 255, name);
        }
    }
    if (g_results_work->message_time < MESSAGE_FRAMES) {
        text_printf(s_results_fmt_depth, 1000.0f);
        if (g_results_work->rank >= 0) {
            /* The message: blinking praise for the first three places, the rank below them, or advice to practise. */
            int color = g_system_tick % 10 > 5 ? 4 : 6;
            float distance, right_text_x, left_text_x;
            if (0) /* SHC regalloc barrier */
                g_results_work->ratio = 30.0f;
            distance = g_results_work->slide_frame * 900.0f;
            right_text_x = -distance / (float)SLIDE_FRAMES + 1000.0f;
            left_text_x = distance / (float)SLIDE_FRAMES - 500.0f;

            if (g_results_work->rank >= 0 && g_results_work->rank <= 2) {
                text_printf(s_results_fmt_rank_blink_style, 255, color);
                if (g_results_work->rank == 2)
                    text_printf(&s_results_fmt_scale_xy, 0.7f, 1.0f);
                else
                    text_printf((char *)&s_results_fmt_scale_xy, 0.8f, 1.0f);
                text_printf_centered(left_text_x, 230.0f,
                                     g_survival_praise_texts[g_results_work->rank].a);
                text_printf_centered(left_text_x, 260.0f,
                                     g_survival_praise_texts[g_results_work->rank].b);
                text_printf((char *)&s_results_fmt_scale_xy, 1.0f, 1.0f);
                text_printf_centered(right_text_x, SC_SCREEN_CENTER_Y, s_results_fmt_top_rank,
                                     g_results_work->rank + 9,
                                     g_ranking_ordinals[g_results_work->rank]);
                text_printf_centered(right_text_x + 4.0f, 244.0f, s_results_fmt_top_rank_shadow,
                                     999.0f, 32, 1, g_ranking_ordinals[g_results_work->rank]);
            } else {
                text_printf_centered(SC_SCREEN_CENTER_X, SC_SCREEN_CENTER_Y,
                                     s_results_fmt_you_ranked, 255, 7, 6,
                                     g_ranking_ordinals[g_results_work->rank]);
                text_printf_centered(322.0f, 242.0f, s_results_fmt_you_ranked_shadow, 999.0f, 255,
                                     1, 1, g_ranking_ordinals[g_results_work->rank]);
            }
        } else
            text_printf_centered(SC_SCREEN_CENTER_X, SC_SCREEN_CENTER_Y,
                                 s_results_fmt_need_practice, 255, 7);
    }
    if (g_results_work->finished) {
        Colors color;
        Box box;
        int size_color;
        char pad[100];
        if (0) /* SHC regalloc barrier */
            x += 1.0f;

        /* The total, in a colour for its size. */
        color = g_results_total_bar_colors;
        box.h = 15.0f;
        box.z = 90.0f;
        size_color = -1;
        if (g_results_work->total <= 99)
            size_color = 2;
        if (g_results_work->total < 50)
            size_color = 6;
        if (g_results_work->total < 30)
            size_color = 4;
        if (g_results_work->total < 10)
            size_color = 5;
        if (g_results_work->total < 5)
            size_color = 1;
        text_printf(s_results_fmt_alpha, 255);
        if (size_color != -1) {
            float w = text_measure(s_results_fmt_total_wins_measure, g_results_work->total);

            box.x = 262.0f - w / 2.0f;
            box.y = 400.0f;
            box.w = w;
            menu_draw_slanted_bar(&box, 8.0f, &color);
            if (g_results_work->total == 1)
                text_printf_centered(270.0f, 390.0f, s_results_fmt_total_win_single, 7, size_color,
                                     g_results_work->total, 7);
            else
                text_printf_centered(270.0f, 390.0f, s_results_fmt_total_wins, 7, size_color,
                                     g_results_work->total, 7);
        } else
            text_printf_centered(270.0f, 390.0f, s_results_fmt_total_wins_100, 0.8f, 10, 9,
                                 g_results_work->total, 10);
        text_printf(s_results_fmt_scale, 1.0f);
    }
    /* Time the appearance of the rows and the message. */
    if (g_results_work->finished == 0)
        g_results_work->wait++;
    else if (g_results_work->slide_frame < SLIDE_FRAMES)
        g_results_work->slide_frame++;
    else {
        if (g_results_work->pad->trigger & SC_PAD_DECIDE) {
            if (g_results_work->message_time >= MESSAGE_FRAMES)
                g_results_work->message_time = 0;
            else
                g_results_work->message_time = MESSAGE_FRAMES;
        }
        g_results_work->message_time++;
    }
    if (0) /* SHC regalloc barrier */
        text_printf_centered(y, x, s_results_fmt_portrait_count, 7);
    if (g_results_work->wait > EXIT_FRAMES) {
        fighter_play_sound(g_fighters, 163);
        g_results_work->count++;
        g_results_work->wait = 0;
    }
    if (g_results_work->slide_frame >= 29)
        return 1;
    return 0;
}

/* Sets up the results screen of the mode just played: whose pad controls it, the bouts or wins to show, the
 * background and the portraits, and the rank of the score. */
void results_init(void)
{
    int i, human_count;
    int id, score, kind;
    SurvivalWork *work;
    int mode;

    memset(g_results_work, 0, sizeof(ResultsWork));
    g_results_work->mode = g_match_rule;
    g_results_work->wait = 0;
    g_results_work->slide_frame = 0;
    g_results_work->message_time = 0;
    g_results_work->count = 0;
    g_results_work->finished = 0;
    g_results_work->voice_pending = 1;
    human_count = 0;
    for (i = 0; i < 2; i++) {
        if (g_fighters[i].control_type == SC_CONTROL_HUMAN) {
            g_results_work->pad = &g_system.pad[i];
            human_count++;
        }
    }
    /* With two human players either pad will do. */
    if (human_count == 2)
        g_results_work->pad = &g_system.pad[4];
    switch (g_results_work->mode) {
    case SC_RULE_TEAM_BATTLE:
        results_build_team_bouts();
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        results_sort_survival_wins();
        break;
    }
    scroll_reset();
    texture_free_all_pages();
    scroll_load_numbered_picture(g_work_ram, 13);
    g_scroll_plane_color = 0xFF606060;
    for (i = 0; i < 44; i++) {
        void *pixels = g_portrait_data[i];
        int texture = scroll_load_texture(64, 128, SC_TEXTURE_YUV, 1, pixels);

        g_results_work->tex[i] = (unsigned short)texture;
    }
    if (0) /* SHC regalloc barrier */
        id = 0x903;
    if (0) /* SHC regalloc barrier */
        *(int *)g_results_work = (int)scroll_load_texture;
    work = &g_battle_mode_work;
    switch (mode = g_match_rule) {
    case SC_RULE_TIME_ATTACK:
        /* The score to rank: the time, or the number of wins. */
        kind = SC_RANKING_TIME_ATTACK;
        score = g_game_time;
        id = work->own_pick[0];
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        g_battle_mode_work.wins[0];
        score = 0;
        for (i = 0; i < FIGHTER_COUNT; i++) {
            if (g_battle_mode_work.wins[i] > 0)
                score += g_battle_mode_work.wins[i];
        }
        if (0) /* SHC regalloc barrier */
            g_portrait_data[0] = 0;
        if (mode == SC_RULE_SURVIVAL)
            kind = SC_RANKING_SURVIVAL;
        else
            kind = SC_RANKING_EXTRA_SURVIVAL;
        id = work->own_pick[0];
        break;
    }
    if (mode == SC_RULE_TIME_ATTACK || mode == SC_RULE_SURVIVAL || mode == SC_RULE_EXTRA_SURVIVAL) {
        if (0) /* SHC regalloc barrier */
            kind = kind + kind + kind + kind + kind + kind + kind + kind + kind + kind + kind +
                   kind + kind + kind + kind + kind + kind + kind + kind + kind + kind + kind +
                   kind + kind + kind + kind + kind + kind;
        g_results_work->score = score;
        g_results_work->rank = ranking_find_rank(id, score, kind);
    } else {
        g_results_work->score = 0;
        g_results_work->rank = 0;
    }
}

int results_update(void)
{
    int result = 0;

    switch (g_results_work->mode) {
    case SC_RULE_TEAM_BATTLE:
        result = results_update_team_battle();
        break;
    case SC_RULE_TIME_ATTACK:
        result = results_update_time_attack();
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        result = results_update_survival();
        break;
    }
    scroll_draw();
    if (result) {
        replay_draw_exit_prompt(g_match_rule);
        if (g_results_work->pad->trigger & SC_PAD_START)
            return 1;
    }
    return 0;
}
