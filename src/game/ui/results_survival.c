/* @unit 8c0f8a00-8c0f99e0 -round=zero -speed */
#include "game/opening_setup.h"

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
extern struct { Pad pad[8]; } g_system;
extern int g_system_tick;
extern int g_work_ram;
extern unsigned int g_scroll_plane_color;
extern void *g_portrait_data[];
extern char *g_ranking_ordinals[];
extern char *g_character_profile_table[][27];
extern Colors g_results_total_bar_colors;
extern char s_results_fmt_title_style[], s_results_fmt_scale[], s_results_fmt_depth[], s_results_fmt_name_style[], s_results_fmt_name[], s_results_fmt_name_highlight[];
extern char s_results_title_survival[], s_results_title_extra_survival[], s_results_fmt_portrait_style[], s_results_fmt_defeated_mark[], s_results_fmt_portrait_count[], s_results_fmt_rank_blink_style[];
extern char s_results_fmt_scale_xy, s_results_fmt_top_rank[], s_results_fmt_top_rank_shadow[], s_results_fmt_you_ranked[], s_results_fmt_you_ranked_shadow[], s_results_fmt_need_practice[];
extern char s_results_fmt_alpha[], s_results_fmt_total_wins_measure[], s_results_fmt_total_win_single[], s_results_fmt_total_wins[], s_results_fmt_total_wins_100[];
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
    for (i = 0; i < 22; i++) {
        if (g_battle_mode_work.wins[i] > 0)
            g_results_work->total += g_battle_mode_work.wins[i];
    }
    for (i = 0; i < 22; i++)
        g_results_work->order[i] = i;
    for (i = 22; i != 0; i--) {
        for (j = 0; j < 21; j++) {
            int a = g_results_work->order[j];
            int b = g_results_work->order[j + 1];

            if (g_battle_mode_work.wins[a] < g_battle_mode_work.wins[b]) {
                g_results_work->order[j] = b;
                g_results_work->order[j + 1] = a;
            }
        }
    }
}

int results_update_survival(void)
{
    SurvivalWork *t = &g_battle_mode_work;
    int i;
    float x, y;

    text_set_proportional(1);
    {
        Box b;

        b.x = 70.0f;
        b.y = 27.0f;
        b.w = 500.0f;
        b.h = 40.0f;
        b.z = 100.0f;
        menu_draw_rounded_outline(&b, 15.0f, 0xFF000000);
        b.x--; b.y--;
        b.z += 1.0f;
        menu_draw_rounded_box(&b, 15.0f, 0xB0000080);
    }
    text_printf(s_results_fmt_title_style, 255, 11, 0.6f);
    if (g_match_rule == 4)
        text_printf_centered(320.0f, 38.0f, s_results_title_survival, 150.0f);
    else
        text_printf_centered(320.0f, 38.0f, s_results_title_extra_survival, 150.0f);
    text_printf(s_results_fmt_scale, 1.0f);
    text_printf(s_results_fmt_portrait_style, 255, 150.0f);
    {
        Portrait p;

        p.w = 62.0f;
        p.h = 88.0f;
        p.scale = 0.8f;
        p.light = 1.0f;
        p.alpha = 1.0f;
        p.z = 100.0f;
        for (i = 0; i < g_results_work->count; i++) {
            float x = i % 7 * 80 + 80;
            float y = i / 7 * 100 + 120;
            int k = g_results_work->order[i];

            if (t->wins[k] <= 0) {
                g_results_work->finished = 1;
                break;
            }
            p.x = x;
        if (0) /* SHC regalloc barrier */ y = 0.0f;
            p.y = y;
            p.tex = g_results_work->tex[k * 2];
            menu_draw_character_icon(&p);
            text_printf(s_results_fmt_scale, 1.5f);
            text_printf_centered(x - 20.0f, y - 20.0f, s_results_fmt_defeated_mark, 2);
            text_printf(s_results_fmt_scale, 1.0f);
            text_printf_centered(x, y + 40.0f, s_results_fmt_portrait_count, 7, t->wins[k]);
        }
    }
    {
        Portrait p;
        int id = *(int *)t; int c = t->own_pick[1];
        char *name;
        float w;

        p.x = 550.0f;
        p.y = 350.0f;
        p.z = 100.0f;
        p.w = 62.0f;
        p.h = 88.0f;
        p.scale = 1.3f;
        p.light = 1.0f;
        p.alpha = 1.0f;
        p.tex = g_results_work->tex[id * 2 + (c & 1)];
        menu_draw_character_icon(&p);
        name = g_character_profile_table[id][0];
        text_printf(s_results_fmt_name_style, 7, 16, 100.0f);
        text_set_alpha(0x94000000, 255);
        w = text_measure(s_results_fmt_name, name);
        if (w > 140.0f) {
            text_set_position(620.0f - w, 420.0f);
            text_printf(s_results_fmt_name, name);
            text_set_position(618.0f - w, 418.0f);
            text_printf(s_results_fmt_name_highlight, 255, name);
        } else {
            text_printf_centered(550.0f, 420.0f, s_results_fmt_name, name);
            text_printf_centered(548.0f, 418.0f, s_results_fmt_name_highlight, 255, name);
        }
    }
    if (g_results_work->message_time < 240) {
        text_printf(s_results_fmt_depth, 1000.0f);
        if (g_results_work->rank >= 0) {
            int c = g_system_tick % 10 > 5 ? 4 : 6;
            float d, x1, x0;
        if (0) /* SHC regalloc barrier */ g_results_work->ratio = 30.0f;
            d = g_results_work->slide_frame * 900.0f; x1 = -d / 30.0f + 1000.0f; x0 = d / 30.0f - 500.0f;

            if (g_results_work->rank >= 0 && g_results_work->rank <= 2) {
                text_printf(s_results_fmt_rank_blink_style, 255, c);
                if (g_results_work->rank == 2)
                    text_printf(&s_results_fmt_scale_xy, 0.7f, 1.0f);
                else
                    text_printf((char *)&s_results_fmt_scale_xy, 0.8f, 1.0f);
                text_printf_centered(x0, 230.0f, g_survival_praise_texts[g_results_work->rank].a);
                text_printf_centered(x0, 260.0f, g_survival_praise_texts[g_results_work->rank].b);
                text_printf((char *)&s_results_fmt_scale_xy, 1.0f, 1.0f);
                text_printf_centered(x1, 240.0f, s_results_fmt_top_rank, g_results_work->rank + 9, g_ranking_ordinals[g_results_work->rank]);
                text_printf_centered(x1 + 4.0f, 244.0f, s_results_fmt_top_rank_shadow, 999.0f, 32, 1, g_ranking_ordinals[g_results_work->rank]);
            } else {
                text_printf_centered(320.0f, 240.0f, s_results_fmt_you_ranked, 255, 7, 6, g_ranking_ordinals[g_results_work->rank]);
                text_printf_centered(322.0f, 242.0f, s_results_fmt_you_ranked_shadow, 999.0f, 255, 1, 1, g_ranking_ordinals[g_results_work->rank]);
            }
        } else
            text_printf_centered(320.0f, 240.0f, s_results_fmt_need_practice, 255, 7);
    }
    if (g_results_work->finished) {
        Colors c;
        Box b;
        int m;
        char pad[100];
        if (0) /* SHC regalloc barrier */ x += 1.0f;

        c = g_results_total_bar_colors;
        b.h = 15.0f;
        b.z = 90.0f;
        m = -1;
        if (g_results_work->total <= 99)
            m = 2;
        if (g_results_work->total < 50)
            m = 6;
        if (g_results_work->total < 30)
            m = 4;
        if (g_results_work->total < 10)
            m = 5;
        if (g_results_work->total < 5)
            m = 1;
        text_printf(s_results_fmt_alpha, 255);
        if (m != -1) {
            float w = text_measure(s_results_fmt_total_wins_measure, g_results_work->total);

            b.x = 262.0f - w / 2.0f;
            b.y = 400.0f;
            b.w = w;
            menu_draw_slanted_bar(&b, 8.0f, &c);
            if (g_results_work->total == 1)
                text_printf_centered(270.0f, 390.0f, s_results_fmt_total_win_single, 7, m, g_results_work->total, 7);
            else
                text_printf_centered(270.0f, 390.0f, s_results_fmt_total_wins, 7, m, g_results_work->total, 7);
        } else
            text_printf_centered(270.0f, 390.0f, s_results_fmt_total_wins_100, 0.8f, 10, 9, g_results_work->total, 10);
        text_printf(s_results_fmt_scale, 1.0f);
    }
    if (g_results_work->finished == 0)
        g_results_work->wait++;
    else if (g_results_work->slide_frame < 30)
        g_results_work->slide_frame++;
    else {
        if (g_results_work->pad->trigger & 0x240) {
            if (g_results_work->message_time >= 240)
                g_results_work->message_time = 0;
            else
                g_results_work->message_time = 240;
        }
        g_results_work->message_time++;
    }
        if (0) /* SHC regalloc barrier */ text_printf_centered(y, x, s_results_fmt_portrait_count, 7);
    if (g_results_work->wait > 10) {
        fighter_play_sound(g_fighters, 163);
        g_results_work->count++;
        g_results_work->wait = 0;
    }
    if (g_results_work->slide_frame >= 29)
        return 1;
    return 0;
}

void results_init(void)
{
    int i, n;
    int id, score, kind;
    SurvivalWork *team;
    int mode;

    memset(g_results_work, 0, sizeof(ResultsWork));
    g_results_work->mode = g_match_rule;
    g_results_work->wait = 0;
    g_results_work->slide_frame = 0;
    g_results_work->message_time = 0;
    g_results_work->count = 0;
    g_results_work->finished = 0;
    g_results_work->voice_pending = 1;
    n = 0;
    for (i = 0; i < 2; i++) {
        if (g_fighters[i].control_type == 0) {
            g_results_work->pad = &g_system.pad[i];
            n++;
        }
    }
    if (n == 2)
        g_results_work->pad = &g_system.pad[4];
    switch (g_results_work->mode) {
    case 7:
        results_build_team_bouts();
        break;
    case 4:
    case 5:
        results_sort_survival_wins();
        break;
    }
    scroll_reset();
    texture_free_all_pages();
    scroll_load_numbered_picture(g_work_ram, 13);
    g_scroll_plane_color = 0xFF606060;
    for (i = 0; i < 44; i++) {
        void *t = g_portrait_data[i];
        int r = scroll_load_texture(64, 128, 0x903, 1, t);

        g_results_work->tex[i] = (unsigned short)r;
    }
    if (0) /* SHC regalloc barrier */ id = 0x903;
    if (0)
        *(int *)g_results_work = (int)scroll_load_texture;
    team = &g_battle_mode_work;
    switch (mode = g_match_rule) {
    case 2:
        kind = 2;
        score = g_game_time;
        id = team->own_pick[0];
        break;
    case 4:
    case 5:
        g_battle_mode_work.wins[0];
        score = 0;
        for (i = 0; i < 22; i++) {
            if (g_battle_mode_work.wins[i] > 0)
                score += g_battle_mode_work.wins[i];
        }
        if (0) /* SHC regalloc barrier */ g_portrait_data[0] = 0;
        if (mode == 4)
            kind = 3;
        else
            kind = 4;
        id = team->own_pick[0];
        break;
    }
    if (mode == 2 || mode == 4 || mode == 5) {
        if (0) /* SHC regalloc barrier */
            kind = kind + kind + kind + kind + kind + kind + kind + kind + kind
                + kind + kind + kind + kind + kind + kind + kind + kind + kind
                + kind + kind + kind + kind + kind + kind + kind + kind + kind + kind;
        g_results_work->score = score;
        g_results_work->rank = ranking_find_rank(id, score, kind);
    } else {
        g_results_work->score = 0;
        g_results_work->rank = 0;
    }
}

int results_update(void)
{
    int r = 0;

    switch (g_results_work->mode) {
    case 7:
        r = results_update_team_battle();
        break;
    case 2:
        r = results_update_time_attack();
        break;
    case 4:
    case 5:
        r = results_update_survival();
        break;
    }
    scroll_draw();
    if (r) {
        replay_draw_exit_prompt(g_match_rule);
        if (g_results_work->pad->trigger & 0x8000)
            return 1;
    }
    return 0;
}
