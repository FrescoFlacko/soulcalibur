/* @unit 8c0f7060-8c0f8120 @data 8c137700-8c137890 -round=zero -speed */
/* Results: the team battle. */
#include "game/sc_ui_defs.h"

/* The rows of the two teams. */
#define CELL_WIDTH 60 /* one fighter */
#define ROW_STEP 150 /* from the first team to the second */
#define PORTRAIT_X 107
#define PORTRAIT_Y 124
#define PORTRAIT_SCALE 0.8847f
#define RESULT_TEXT_Y 180.0f
#define BAR_SLANT 8.0f
#define DAMAGE_BAR_X 80.0f
#define DAMAGE_BAR_Y 360.0f
#define DAMAGE_BAR_LENGTH 480.0f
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
    float x, y, z, w;
} Vec4;

typedef struct {
    char unk_00[2];
    unsigned short trigger;
} Pad;

typedef struct {
    char unk_00[0x5C24];
    int saved_control_type;
    char unk_5C28[0x86DC - 0x5C28];
} Player;

typedef struct {
    int mode;
    int games;
    int count;
    int picks[16][2];
    int winner[16];
    int result;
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
    int fighter[2][8];
    int costume[2][8];
    char unk_80[0xC0 - 0x80];
    int count[2];
    char unk_C8[0x158 - 0xC8];
    int ring_outs[2];
} TeamWork;

extern ResultsWork *g_results_work;
extern TeamWork g_battle_mode_work;
extern Player g_fighters[];
extern void render_gradient_box(Box *box, unsigned int *colors, int mode, int flags);
extern void render_line(Vec4 *a, Vec4 *b, unsigned int color, int flags);
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_set_position(float x, float y);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void sound_play_announcer(int song);
extern void fighter_play_sound(Player *p, int n);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_slanted_bar(Box *p, float slant, unsigned int *color);
extern void menu_draw_character_icon(Portrait *p);
extern void results_announce_character(int chara);

void results_draw_team_unused_members(void)
{
    TeamWork *team_work = &g_battle_mode_work;
    int i;

    for (i = 0; i < 2; i++) {
        int first = g_results_work->picks[g_results_work->games - 1][i] + 1;
        int count = team_work->count[i];
        int j;

        for (j = first; j < count; j++) {
            int character = team_work->fighter[i][j];
            int k = team_work->costume[i][j];
            Portrait portrait;

            portrait.x = (float)(j * CELL_WIDTH + PORTRAIT_X);
            portrait.y = (float)(i * ROW_STEP + PORTRAIT_Y);
            portrait.z = 100.0f;
            portrait.w = PORTRAIT_WIDTH;
            portrait.h = PORTRAIT_HEIGHT;
            portrait.scale = PORTRAIT_SCALE;
            portrait.light = 1.0f;
            portrait.alpha = 1.0f;
            portrait.tex = g_results_work->tex[character * 2 + (k & 1)];
            menu_draw_character_icon(&portrait);
        }
    }
}

void results_draw_team_rows(void)
{
    Box box;
    unsigned int top[2][4] = {
        {0xFF101010, 0xFF101010, 0xFFA0A060, 0xFFA0A060},
        {0xFF101010, 0xFF101010, 0xFF60A060, 0xFF60A060},
    };
    unsigned int bottom[2][4] = {
        {0xFFA0A060, 0xFFA0A060, 0xFF101010, 0xFF101010},
        {0xFF60A060, 0xFF60A060, 0xFF101010, 0xFF101010},
    };
    int i, j;

    for (i = 0; i < 2; i++) {
        float y;

        box.w = 55.0f;
        box.h = 40.0f;
        box.z = 80.0f;
        y = (float)(i * ROW_STEP + 83);
        box.y = y;
        for (j = 80; j < 560; j += CELL_WIDTH) {
            box.y = y;
            box.x = (float)j;
            render_gradient_box(&box, top[i], SC_LIST_OPAQUE, 0);
            box.y += box.h;
            render_gradient_box(&box, bottom[i], SC_LIST_OPAQUE, 0);
        }
    }
}

/* Draws bout n of a team battle: the portraits of both fighters, dark for the loser, and between them a line in
 * the colour of the winning side with the marks for win, lose and draw. */
void results_draw_team_bout(int bout, float z)
{
    TeamWork *work = &g_battle_mode_work;
    int member[2];
    float center_x[2];
    float center_y[2];
    char mark[3] = {0x77, 0x3D, 0x2F};
    int mark_colors[3] = {5, 6, 2};
    int i;

    /* outcome is 0 for a win, 1 for a draw and 2 for a loss. */
    member[0] = g_results_work->picks[bout][0];
    member[1] = g_results_work->picks[bout][1];
    for (i = 0; i < 2; i++) {
        Box box;
        Portrait portrait;
        int character = work->fighter[i][member[i]];
        int costume_no = work->costume[i][member[i]];
        int outcome = member[i];

        box.x = member[i] * CELL_WIDTH + 80;
        box.y = i * ROW_STEP + 80;
        box.w = 56.0f;
        box.h = PORTRAIT_HEIGHT;
        box.z = z + 1.0f;
        center_x[i] = box.x + box.w / 2.0f;
        center_y[i] = box.y + (float)(i == 0) * box.h;
        portrait.x = member[i] * CELL_WIDTH + PORTRAIT_X;
        portrait.y = i * ROW_STEP + PORTRAIT_Y;
        portrait.z = z;
        portrait.w = PORTRAIT_WIDTH;
        portrait.h = PORTRAIT_HEIGHT;
        portrait.scale = PORTRAIT_SCALE;
        portrait.light = 1.0f;
        portrait.alpha = 1.0f;
        portrait.tex = g_results_work->tex[character * 2 + (costume_no & 1)];
        if (g_results_work->winner[bout] == -1) {
            portrait.light = 0.8f;
            outcome = 1;
        } else if (g_results_work->winner[bout] == i) {
            portrait.light = 1.0f;
            outcome = 0;
        } else {
            portrait.light = 0.6f;
            outcome = 2;
        }
        menu_draw_character_icon(&portrait);
        text_set_proportional(0);
        text_printf_centered(portrait.x, portrait.y - 25.0f * 1.3f, "$k$t2#S#Z#B#c%c$t4", 1.3f,
                             portrait.z + 1.0f, 255, mark_colors[outcome], mark[outcome]);
        text_set_proportional(1);
    }
    {
        Vec4 start, box;

        /* The line, with a mark near each end. */
        start.z = box.z = z;
        start.x = center_x[0];
        start.y = center_y[0];
        box.x = center_x[1];
        box.y = center_y[1];
        text_printf("$m#Z#c#B", z += 10.0f, 0, 255);
        if (g_results_work->winner[bout] == -1) {
            render_line(&start, &box, SC_COLOR_GREY, 0);
            text_set_position(0.5f * (center_x[1] - center_x[0]) + center_x[0] - 10.0f,
                              0.5f * (center_y[1] - center_y[0]) + center_y[0] - 12.0f);
            text_printf("=");
        } else {
            int mark_no[2];

            if (g_results_work->winner[bout] == 0) {
                mark_no[0] = 0;
                mark_no[1] = 2;
                render_line(&start, &box, 0xFFE0E000, 0);
            } else {
                mark_no[0] = 2;
                mark_no[1] = 0;
                render_line(&start, &box, 0xFF00E000, 0);
            }
            text_set_position(0.3f * (center_x[1] - center_x[0]) + center_x[0] - 10.0f,
                              0.3f * (center_y[1] - center_y[0]) + center_y[0] - 12.0f);
            text_printf("%c", mark[mark_no[0]]);
            text_set_position(0.7f * (center_x[1] - center_x[0]) + center_x[0] - 10.0f,
                              0.7f * (center_y[1] - center_y[0]) + center_y[0] - 12.0f);
            text_printf("%c", mark[mark_no[1]]);
        }
    }
}

#pragma inline(pick)
static void pick(int chara)
{
    results_announce_character(chara);
}

/* Runs and draws the results of a team battle; returns 1 when all bouts have been shown. The bouts appear one
 * every 21 frames, each with the winner's voice. After that the shoulder buttons step back and forth through them. */
int results_update_team_battle(void)
{
    TeamWork *work = &g_battle_mode_work;
    Pad *pad = g_results_work->pad;
    int i, shown_bouts;
    Box box;

    if (g_results_work->finished >= 1) {
        g_results_work->count +=
            ((pad->trigger & SC_PAD_PAGE_RIGHT) != 0) - ((pad->trigger & SC_PAD_PAGE_LEFT) != 0);
        if (g_results_work->count < 0)
            g_results_work->count = 0;
        if (g_results_work->count > g_results_work->games + 1)
            g_results_work->count = g_results_work->games + 1;
        if (pad->trigger & (SC_PAD_PAGE_RIGHT | SC_PAD_PAGE_LEFT))
            g_results_work->finished = 2;
    }
    text_set_proportional(1);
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
    text_printf("$l#B#c#S", 255, 11, 0.6f);
    text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, "#ZTEAM BATTLE RESULTS",
                         TITLE_TEXT_DEPTH);
    text_printf("#S", 1.0f);
    {
        unsigned int title_colors[2][4] = {
            {0x40303030, 0xFFE0E0A0, 0x40303030, 0xFFE0E0A0},
            {0x40303030, 0xFFA0E0A0, 0x40303030, 0xFFA0E0A0},
        };

        /* The name of each side. */
        text_printf("$l#S#c#Z", 0.5f, 10, 50.0f);
        for (i = 0; i < 2; i++) {
            float x, y;

            box.x = i * 540 + 20.0f;
            box.y = i * 190 + 90.0f;
            box.z = 40.0f;
            box.w = 40.0f;
            box.h = 20.0f;
            menu_draw_slanted_bar(&box, BAR_SLANT, title_colors[i]);
            y = box.y + -10.0f;
            x = box.x + box.w / 2.0f + 8.0f;
            if (g_fighters[i].saved_control_type == SC_CONTROL_HUMAN)
                text_printf_centered(x, y, "%dP", i + 1);
            else
                text_printf_centered(x, y, "CPU");
        }
    }
    /* The teams and the bouts so far. */
    results_draw_team_rows();
    shown_bouts = g_results_work->count;
    if (shown_bouts > g_results_work->games)
        shown_bouts = g_results_work->games;
    for (i = 0; i < shown_bouts; i++)
        results_draw_team_bout(i, i * 10.0f + 100.0f);
    if (shown_bouts == g_results_work->games)
        results_draw_team_unused_members();
    if (g_results_work->count == g_results_work->games + 1) {
        /* The result of the battle, with the announcer's voice once. */
        text_printf("#Z", 1000.0f);
        if (g_fighters[0].saved_control_type == SC_CONTROL_HUMAN &&
            g_fighters[1].saved_control_type == SC_CONTROL_HUMAN) {
            if (g_results_work->result == -1) {
                text_printf_centered(SC_SCREEN_CENTER_X, RESULT_TEXT_Y, "$l#cDRAW", 11);
                if (g_results_work->voice_pending)
                    sound_play_announcer(SC_ANNOUNCE_DRAW);
            } else
                text_printf_centered(SC_SCREEN_CENTER_X, RESULT_TEXT_Y, "$l#c%dP WINS!", 11,
                                     g_results_work->result + 1);
            g_results_work->voice_pending = 0;
        } else {
            if (g_results_work->result == -1) {
                text_printf_centered(SC_SCREEN_CENTER_X, RESULT_TEXT_Y, "$l#cDRAW", 11,
                                     g_results_work->result);
                if (g_results_work->voice_pending)
                    sound_play_announcer(SC_ANNOUNCE_DRAW);
            } else if ((g_fighters[0].saved_control_type == SC_CONTROL_HUMAN &&
                        g_results_work->result == 0) ||
                       (g_fighters[1].saved_control_type == SC_CONTROL_HUMAN &&
                        g_results_work->result == 1)) {
                text_printf_centered(SC_SCREEN_CENTER_X, RESULT_TEXT_Y, "$l#cYOU WIN!", 11);
                if (g_results_work->voice_pending)
                    sound_play_announcer(SC_ANNOUNCE_YOU_WIN);
            } else {
                text_printf_centered(SC_SCREEN_CENTER_X, RESULT_TEXT_Y, "$l#cYOU LOSE", 11);
                if (g_results_work->voice_pending)
                    sound_play_announcer(SC_ANNOUNCE_YOU_LOSE);
            }
            g_results_work->voice_pending = 0;
        }
    }
    {
        unsigned int title_colors[4] = {0x40303030, 0xFFE02020, 0x40303030, 0xFFE02020};
        unsigned int bar_colors[2][4] = {
            {0x40303030, 0xFFE0E020, 0x40303030, 0xFFE0E020},
            {0x40303030, 0xFF20E020, 0x40303030, 0xFF20E020},
        };

        /* The share of the damage as one bar in two colours, and the ring outs. */
        if (g_results_work->ratio >= 0.0f) {
            box.x = 200.0f;
            box.y = 340.0f;
            box.w = 230.0f;
            box.h = 10.0f;
            box.z = 90.0f;
            text_printf("$s#c#Z", 0, 100.0f);
            text_printf_centered(SC_SCREEN_CENTER_X, 335.0f, "TOTAL DAMAGE");
            menu_draw_slanted_bar(&box, BAR_SLANT, title_colors);
            box.x = DAMAGE_BAR_X;
            box.y = DAMAGE_BAR_Y;
            box.w = g_results_work->ratio * DAMAGE_BAR_LENGTH;
            box.h = 10.0f;
            box.z = 100.0f;
            text_printf_centered(box.x + 40.0f, box.y + -10.0f, "%3f%%",
                                 g_results_work->ratio * 100.0f);
            menu_draw_slanted_bar(&box, BAR_SLANT, bar_colors[0]);
            box.y += box.h;
            box.x += box.w;
            box.y = DAMAGE_BAR_Y;
            box.w = DAMAGE_BAR_LENGTH - box.w;
            text_printf_centered(520.0f, box.y + -10.0f, "%3d%%",
                                 100 - (int)(g_results_work->ratio * 100.0f));
            menu_draw_slanted_bar(&box, BAR_SLANT, bar_colors[1]);
            box.y += box.h;
        }
        box.x = 260.0f;
        box.y = 395.0f;
        box.w = 110.0f;
        box.h = 10.0f;
        box.z = 90.0f;
        text_printf("$s#c#Z", 0, 100.0f);
        text_printf_centered(SC_SCREEN_CENTER_X, 390.0f, "RING OUT");
        menu_draw_slanted_bar(&box, BAR_SLANT, title_colors);
        for (i = 0; i < 2; i++) {
            if (g_fighters[i].saved_control_type == SC_CONTROL_HUMAN)
                text_printf_centered(i * 320.0f + 160.0f, 400.0f, "%dP = %d", i + 1,
                                     work->ring_outs[i]);
            else
                text_printf_centered(i * 320.0f + 160.0f, 400.0f, "CPU = %d", work->ring_outs[i]);
        }
    }
    /* The next bout. */
    pad = g_results_work->pad;
    if (g_results_work->count < g_results_work->games + 1 && g_results_work->finished == 0)
        g_results_work->wait++;
    if (g_results_work->wait > EXIT_FRAMES) {
        g_results_work->wait = 0;
        if (g_results_work->count != g_results_work->games) {
            int w = g_results_work->winner[g_results_work->count];

            if (w != -1) {
                int k = g_results_work->picks[g_results_work->count][w];

                pick(work->fighter[w][k]);
            } else
                fighter_play_sound(g_fighters, 163);
        }
        g_results_work->count++;
        if (g_results_work->count == g_results_work->games + 1)
            g_results_work->finished = 1;
    }
    if (g_results_work->count < 0)
        g_results_work->count = 0;
    if (g_results_work->count > g_results_work->games + 1)
        g_results_work->count = g_results_work->games + 1;
    if (g_results_work->finished)
        return 1;
    return 0;
}
