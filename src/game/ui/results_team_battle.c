/* @unit 8c0f7060-8c0f8120 @data 8c137700-8c137890 -round=zero -speed */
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
    int cpu;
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
    TeamWork *t = &g_battle_mode_work;
    int i;

    for (i = 0; i < 2; i++) {
        int m = g_results_work->picks[g_results_work->games - 1][i] + 1;
        int n = t->count[i];
        int j;

        for (j = m; j < n; j++) {
            int c = t->fighter[i][j];
            int k = t->costume[i][j];
            Portrait p;

            p.x = (float)(j * 60 + 107);
            p.y = (float)(i * 150 + 124);
            p.z = 100.0f;
            p.w = 62.0f;
            p.h = 88.0f;
            p.scale = 0.8847f;
            p.light = 1.0f;
            p.alpha = 1.0f;
            p.tex = g_results_work->tex[c * 2 + (k & 1)];
            menu_draw_character_icon(&p);
        }
    }
}

void results_draw_team_rows(void)
{
    Box b;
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

        b.w = 55.0f;
        b.h = 40.0f;
        b.z = 80.0f;
        y = (float)(i * 150 + 83);
        b.y = y;
        for (j = 80; j < 560; j += 60) {
            b.y = y;
            b.x = (float)j;
            render_gradient_box(&b, top[i], 0, 0);
            b.y += b.h;
            render_gradient_box(&b, bottom[i], 0, 0);
        }
    }
}

void results_draw_team_bout(int n, float z)
{
    TeamWork *t = &g_battle_mode_work;
    int num[2];
    float cx[2];
    float cy[2];
    char mark[3] = {0x77, 0x3D, 0x2F};
    int col[3] = {5, 6, 2};
    int i;

    num[0] = g_results_work->picks[n][0];
    num[1] = g_results_work->picks[n][1];
    for (i = 0; i < 2; i++) {
        Box b;
        Portrait p;
        int c = t->fighter[i][num[i]];
        int k = t->costume[i][num[i]];
        int s = num[i];

        b.x = num[i] * 60 + 80;
        b.y = i * 150 + 80;
        b.w = 56.0f;
        b.h = 88.0f;
        b.z = z + 1.0f;
        cx[i] = b.x + b.w / 2.0f;
        cy[i] = b.y + (float)(i == 0) * b.h;
        p.x = num[i] * 60 + 107;
        p.y = i * 150 + 124;
        p.z = z;
        p.w = 62.0f;
        p.h = 88.0f;
        p.scale = 0.8847f;
        p.light = 1.0f;
        p.alpha = 1.0f;
        p.tex = g_results_work->tex[c * 2 + (k & 1)];
        if (g_results_work->winner[n] == -1) {
            p.light = 0.8f;
            s = 1;
        } else if (g_results_work->winner[n] == i) {
            p.light = 1.0f;
            s = 0;
        } else {
            p.light = 0.6f;
            s = 2;
        }
        menu_draw_character_icon(&p);
        text_set_proportional(0);
        text_printf_centered(p.x, p.y - 25.0f * 1.3f, "$k$t2#S#Z#B#c%c$t4", 1.3f, p.z + 1.0f, 255, col[s], mark[s]);
        text_set_proportional(1);
    }
    {
        Vec4 a, b;

        a.z = b.z = z;
        a.x = cx[0];
        a.y = cy[0];
        b.x = cx[1];
        b.y = cy[1];
        text_printf("$m#Z#c#B", z += 10.0f, 0, 255);
        if (g_results_work->winner[n] == -1) {
            render_line(&a, &b, 0xFFD0D0D0, 0);
            text_set_position(0.5f * (cx[1] - cx[0]) + cx[0] - 10.0f, 0.5f * (cy[1] - cy[0]) + cy[0] - 12.0f);
            text_printf("=");
        } else {
            int w[2];

            if (g_results_work->winner[n] == 0) {
                w[0] = 0;
                w[1] = 2;
                render_line(&a, &b, 0xFFE0E000, 0);
            } else {
                w[0] = 2;
                w[1] = 0;
                render_line(&a, &b, 0xFF00E000, 0);
            }
            text_set_position(0.3f * (cx[1] - cx[0]) + cx[0] - 10.0f, 0.3f * (cy[1] - cy[0]) + cy[0] - 12.0f);
            text_printf("%c", mark[w[0]]);
            text_set_position(0.7f * (cx[1] - cx[0]) + cx[0] - 10.0f, 0.7f * (cy[1] - cy[0]) + cy[0] - 12.0f);
            text_printf("%c", mark[w[1]]);
        }
    }
}

#pragma inline(pick)
static void pick(int chara)
{
    results_announce_character(chara);
}

int results_update_team_battle(void)
{
    TeamWork *t = &g_battle_mode_work;
    Pad *pad = g_results_work->pad;
    int i, n;
    Box b;

    if (g_results_work->finished >= 1) {
        g_results_work->count += ((pad->trigger & 136) != 0) - ((pad->trigger & 20) != 0);
        if (g_results_work->count < 0)
            g_results_work->count = 0;
        if (g_results_work->count > g_results_work->games + 1)
            g_results_work->count = g_results_work->games + 1;
        if (pad->trigger & 156)
            g_results_work->finished = 2;
    }
    text_set_proportional(1);
    b.x = 70.0f;
    b.y = 27.0f;
    b.w = 500.0f;
    b.h = 40.0f;
    b.z = 100.0f;
    menu_draw_rounded_outline(&b, 15.0f, 0xFF000000);
    b.x--;
    b.y--;
    b.z += 1.0f;
    menu_draw_rounded_box(&b, 15.0f, 0xB0000080);
    text_printf("$l#B#c#S", 255, 11, 0.6f);
    text_printf_centered(320.0f, 38.0f, "#ZTEAM BATTLE RESULTS", 150.0f);
    text_printf("#S", 1.0f);
    {
        unsigned int c[2][4] = {
            {0x40303030, 0xFFE0E0A0, 0x40303030, 0xFFE0E0A0},
            {0x40303030, 0xFFA0E0A0, 0x40303030, 0xFFA0E0A0},
        };

        text_printf("$l#S#c#Z", 0.5f, 10, 50.0f);
        for (i = 0; i < 2; i++) {
            float x, y;

            b.x = i * 540 + 20.0f;
            b.y = i * 190 + 90.0f;
            b.z = 40.0f;
            b.w = 40.0f;
            b.h = 20.0f;
            menu_draw_slanted_bar(&b, 8.0f, c[i]);
            y = b.y + -10.0f;
            x = b.x + b.w / 2.0f + 8.0f;
            if (g_fighters[i].cpu == 0)
                text_printf_centered(x, y, "%dP", i + 1);
            else
                text_printf_centered(x, y, "CPU");
        }
    }
    results_draw_team_rows();
    n = g_results_work->count;
    if (n > g_results_work->games)
        n = g_results_work->games;
    for (i = 0; i < n; i++)
        results_draw_team_bout(i, i * 10.0f + 100.0f);
    if (n == g_results_work->games)
        results_draw_team_unused_members();
    if (g_results_work->count == g_results_work->games + 1) {
        text_printf("#Z", 1000.0f);
        if (g_fighters[0].cpu == 0 && g_fighters[1].cpu == 0) {
            if (g_results_work->result == -1) {
                text_printf_centered(320.0f, 180.0f, "$l#cDRAW", 11);
                if (g_results_work->voice_pending)
                    sound_play_announcer(22);
            } else
                text_printf_centered(320.0f, 180.0f, "$l#c%dP WINS!", 11, g_results_work->result + 1);
            g_results_work->voice_pending = 0;
        } else {
            if (g_results_work->result == -1) {
                text_printf_centered(320.0f, 180.0f, "$l#cDRAW", 11, g_results_work->result);
                if (g_results_work->voice_pending)
                    sound_play_announcer(22);
            } else if ((g_fighters[0].cpu == 0 && g_results_work->result == 0) || (g_fighters[1].cpu == 0 && g_results_work->result == 1)) {
                text_printf_centered(320.0f, 180.0f, "$l#cYOU WIN!", 11);
                if (g_results_work->voice_pending)
                    sound_play_announcer(23);
            } else {
                text_printf_centered(320.0f, 180.0f, "$l#cYOU LOSE", 11);
                if (g_results_work->voice_pending)
                    sound_play_announcer(24);
            }
            g_results_work->voice_pending = 0;
        }
    }
    {
        unsigned int c[4] = {0x40303030, 0xFFE02020, 0x40303030, 0xFFE02020};
        unsigned int d[2][4] = {
            {0x40303030, 0xFFE0E020, 0x40303030, 0xFFE0E020},
            {0x40303030, 0xFF20E020, 0x40303030, 0xFF20E020},
        };

        if (g_results_work->ratio >= 0.0f) {
            b.x = 200.0f;
            b.y = 340.0f;
            b.w = 230.0f;
            b.h = 10.0f;
            b.z = 90.0f;
            text_printf("$s#c#Z", 0, 100.0f);
            text_printf_centered(320.0f, 335.0f, "TOTAL DAMAGE");
            menu_draw_slanted_bar(&b, 8.0f, c);
            b.x = 80.0f;
            b.y = 360.0f;
            b.w = g_results_work->ratio * 480.0f;
            b.h = 10.0f;
            b.z = 100.0f;
            text_printf_centered(b.x + 40.0f, b.y + -10.0f, "%3f%%", g_results_work->ratio * 100.0f);
            menu_draw_slanted_bar(&b, 8.0f, d[0]);
            b.y += b.h;
            b.x += b.w;
            b.y = 360.0f;
            b.w = 480.0f - b.w;
            text_printf_centered(520.0f, b.y + -10.0f, "%3d%%", 100 - (int)(g_results_work->ratio * 100.0f));
            menu_draw_slanted_bar(&b, 8.0f, d[1]);
            b.y += b.h;
        }
        b.x = 260.0f;
        b.y = 395.0f;
        b.w = 110.0f;
        b.h = 10.0f;
        b.z = 90.0f;
        text_printf("$s#c#Z", 0, 100.0f);
        text_printf_centered(320.0f, 390.0f, "RING OUT");
        menu_draw_slanted_bar(&b, 8.0f, c);
        for (i = 0; i < 2; i++) {
            if (g_fighters[i].cpu == 0)
                text_printf_centered(i * 320.0f + 160.0f, 400.0f, "%dP = %d", i + 1, t->ring_outs[i]);
            else
                text_printf_centered(i * 320.0f + 160.0f, 400.0f, "CPU = %d", t->ring_outs[i]);
        }
    }
    pad = g_results_work->pad;
    if (g_results_work->count < g_results_work->games + 1 && g_results_work->finished == 0)
        g_results_work->wait++;
    if (g_results_work->wait > 20) {
        g_results_work->wait = 0;
        if (g_results_work->count != g_results_work->games) {
            int w = g_results_work->winner[g_results_work->count];

            if (w != -1) {
                int k = g_results_work->picks[g_results_work->count][w];

                pick(t->fighter[w][k]);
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
