/* @unit 8c0f8120-8c0f8a00 @data 8c137890-8c137960 -round=zero -speed */
/* Results: the time attack. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define STAGE_COUNT 8
#define ROWS_PER_COLUMN 4 /* stages in each of the two columns */
#define COLUMN_STEP 235.0f
#define ROW_STEP 75.0f
#define SECOND_COLUMN_DROP 15.0f /* the right column stands a little lower */
#define MAX_WINS_SHOWN 99
#define ROW_CORNER 6.0f
#define ROW_SCALE 0.6887f
#define LINE_COLOR 0xE0002080
#define NAME_WIDTH_MAX 140.0f /* a longer name is aligned to the right edge */
#define BAR_SLANT 8.0f
#define EXIT_FRAMES 20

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
    short unk_00;
    short unk_02;
    short min;
    short sec;
    short centis;
    short unk_0A;
} ClockEntry;

typedef struct {
    float x, y, z;
    int fighter;
    int costume;
    int stage;
    ClockEntry *clock;
    int wins;
    int losses;
} StageResult;

typedef struct {
    float x, y, z;
    int unk_0C;
} Vertex;

typedef struct {
    int own_pick[2];
    int fighter[8];
    int costume[8];
    int unk_48;
    int wins[8];
    int losses[8];
    ClockEntry clocks[8];
    ClockEntry total_clock;
} TimeWork;

typedef struct {
    int mode;
    int stages;
    int count;
    char unk_00C[0xD0 - 0x0C];
    int tex[44];
    int wait;
} ResultsWork;

extern ResultsWork *g_results_work;
extern TimeWork g_battle_mode_work;
extern char *g_character_profile_table[][27];
extern char s_results_fmt_title_style[], s_results_fmt_scale[];
extern void render_fill_box(Box *b, unsigned int color, int mode);
extern void render_fill_polygon(int h, Vertex *v, unsigned int *c, int n, int mode);
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_set_position(float x, float y);
extern void text_set_alpha(unsigned int color, int a);
extern float text_measure(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void fighter_play_sound(Fighter *f, int n);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_slanted_bar(Box *p, float slant, unsigned int *color);
extern void menu_draw_character_icon(Portrait *p);

void results_draw_time_attack_row(StageResult *stage_result)
{
    ClockEntry *clock_entry;

    text_set_proportional(1);
    {
        unsigned int color = 0xFFA0A008;
        Box box;

        box.x = stage_result->x + -100.0f;
        box.y = stage_result->y + -30.0f;
        box.w = 228.0f;
        box.h = 50.0f;
        box.z = stage_result->z;
        menu_draw_rounded_box(&box, ROW_CORNER, color);
        box.y -= 15.0f;
        box.w = 150.0f;
        box.h = 30.0f;
        box.z += 1.0f;
        menu_draw_rounded_box(&box, ROW_CORNER, color);
    }
    {
        Portrait portrait;

        portrait.x = stage_result->x + -73.0f;
        portrait.y = stage_result->y + -13.0f;
        portrait.z = stage_result->z + 2.0f;
        portrait.w = PORTRAIT_WIDTH;
        portrait.h = PORTRAIT_HEIGHT;
        portrait.scale = ROW_SCALE;
        portrait.light = 1.0f;
        portrait.alpha = 1.0f;
        portrait.tex = g_results_work->tex[stage_result->fighter * 2 + (stage_result->costume & 1)];
        menu_draw_character_icon(&portrait);
    }
    clock_entry = stage_result->clock;
    text_printf("$s#c#B#Z", 7, 255, stage_result->z + 3.0f);
    text_set_alpha(0x0C000000, SC_COLOR_MAX);
    if (stage_result->wins > MAX_WINS_SHOWN)
        stage_result->wins = MAX_WINS_SHOWN;
    if (stage_result->losses > MAX_WINS_SHOWN)
        stage_result->losses = MAX_WINS_SHOWN;
    text_printf_centered(stage_result->x, stage_result->y + -40.0f, "STAGE %1d",
                         stage_result->stage);
    text_printf_centered(stage_result->x + 30.0f, stage_result->y + -20.0f, "TIME  %02d'%02d''%02d",
                         clock_entry->min, clock_entry->sec, clock_entry->centis);
    text_printf_centered(stage_result->x + 40.0f, stage_result->y, "WIN/LOSE %02d/%02d",
                         stage_result->wins, stage_result->losses);
}

/* Runs and draws the results of the time attack; returns 1 when all eight stages have been shown. The stages
 * appear one every 21 frames in two columns, then the total time and the wins and losses. */
int results_update_time_attack(void)
{
    TimeWork *work = &g_battle_mode_work;
    int wins = 0, loses = 0;
    int i;

    g_results_work->stages = STAGE_COUNT;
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
    text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, "#ZTIME ATTACK RESULTS",
                         TITLE_TEXT_DEPTH);
    text_printf(s_results_fmt_scale, 1.0f);
    {
        Box box;
        Vertex v[4];
        unsigned int costume_no[4] = {LINE_COLOR, LINE_COLOR, LINE_COLOR, LINE_COLOR};

        /* The path that joins the stages. */
        v[0].z = v[1].z = v[2].z = v[3].z = 70.0f;
        box.x = 120.0f;
        box.y = 80.0f;
        box.w = 20.0f;
        box.h = 300.0f;
        box.z = 80.0f;
        render_fill_box(&box, LINE_COLOR, SC_LIST_TRANSLUCENT);
        v[0].x = box.x;
        v[1].x = box.x + box.w;
        v[0].y = v[1].y = box.y + box.h;
        box.x += COLUMN_STEP;
        box.h += SECOND_COLUMN_DROP;
        if (g_results_work->count >= ROWS_PER_COLUMN) {
            render_fill_box(&box, LINE_COLOR, SC_LIST_TRANSLUCENT);
            v[2].x = box.x;
            v[3].x = box.x + box.w;
            v[2].y = v[3].y = box.y;
            render_fill_polygon(4, v, costume_no, SC_LIST_TRANSLUCENT, 0);
        }
    }
    for (i = 0; i < g_results_work->count; i++) {
        StageResult row;

        /* The stages so far. */
        row.x = (i >= ROWS_PER_COLUMN) * COLUMN_STEP + 130.0f;
        row.y =
            i % ROWS_PER_COLUMN * ROW_STEP + (i >= ROWS_PER_COLUMN) * SECOND_COLUMN_DROP + 120.0f;
        row.z = 100.0f;
        row.stage = i + 1;
        row.fighter = work->fighter[i];
        row.costume = work->costume[i];
        row.clock = &work->clocks[i];
        row.wins = work->wins[i];
        row.losses = work->losses[i];
        results_draw_time_attack_row(&row);
        wins += row.wins;
        loses += row.losses;
    }
    {
        Portrait row;
        float centre_x = 252.5f;
        int id = *(int *)work;
        int costume_no = work->own_pick[1];
        int shown_wins = wins, shown_losses = loses;
        ClockEntry *total = &work->total_clock;
        char *name;
        float w;

        /* The player's character and the totals. */
        if (shown_wins > MAX_WINS_SHOWN)
            shown_wins = MAX_WINS_SHOWN;
        if (shown_losses > MAX_WINS_SHOWN)
            shown_losses = MAX_WINS_SHOWN;
        row.x = 550.0f;
        row.y = 350.0f;
        row.z = 100.0f;
        row.w = PORTRAIT_WIDTH;
        row.h = PORTRAIT_HEIGHT;
        row.scale = 1.3f;
        row.light = 1.0f;
        row.alpha = 1.0f;
        row.tex = g_results_work->tex[id * 2 + (costume_no & 1)];
        menu_draw_character_icon(&row);
        name = g_character_profile_table[id][0];
        text_printf("$m#c#B#Z", 7, 16, 100.0f);
        text_set_alpha(SC_BLEND_ALPHA, SC_COLOR_MAX);
        w = text_measure("%s", name);
        if (w > NAME_WIDTH_MAX) {
            text_set_position(620.0f - w, 420.0f);
            text_printf("%s", name);
            text_set_position(618.0f - w, 418.0f);
            text_printf("#B%s", 255, name);
        } else {
            text_printf_centered(550.0f, 420.0f, "%s", name);
            text_printf_centered(548.0f, 418.0f, "#B%s", 255, name);
        }
        if (g_results_work->count == g_results_work->stages) {
            unsigned int costume_no[4] = {0x40303030, 0xFFE02020, 0x40303030, 0xFFE02020};
            Box box;

            box.w = 305.0f;
            box.x = centre_x - box.w / 2.0f;
            box.y = 400.0f;
            box.h = 15.0f;
            box.z = 90.0f;
            menu_draw_slanted_bar(&box, BAR_SLANT, costume_no);
            box.w = 240.0f;
            box.x = centre_x - box.w / 2.0f;
            box.y = 440.0f;
            box.h = 10.0f;
            menu_draw_slanted_bar(&box, BAR_SLANT, &costume_no[0]);
            text_printf_centered(centre_x, 395.0f, "$mTOTAL TIME %02d'%02d''%02d", total->min,
                                 total->sec, total->centis);
            text_printf_centered(centre_x, 435.0f, "$sWIN/LOSE TOTAL %02d/%02d", shown_wins,
                                 shown_losses);
        }
    }
    /* The next stage. */
    if (g_results_work->count < g_results_work->stages)
        g_results_work->wait++;
    if (g_results_work->wait > EXIT_FRAMES) {
        fighter_play_sound(g_fighters, 163);
        g_results_work->count++;
        g_results_work->wait = 0;
    }
    if (g_results_work->count < 0)
        g_results_work->count = 0;
    if (g_results_work->count > g_results_work->stages)
        g_results_work->count = g_results_work->stages;
    return g_results_work->count == g_results_work->stages;
}
