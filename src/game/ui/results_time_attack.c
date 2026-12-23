/* @unit 8c0f8120-8c0f8a00 @data 8c137890-8c137960 -round=zero -speed */
#include "game/opening_setup.h"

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

void results_draw_time_attack_row(StageResult *p)
{
    ClockEntry *e;

    text_set_proportional(1);
    {
        unsigned int color = 0xFFA0A008;
        Box b;

        b.x = p->x + -100.0f;
        b.y = p->y + -30.0f;
        b.w = 228.0f;
        b.h = 50.0f;
        b.z = p->z;
        menu_draw_rounded_box(&b, 6.0f, color);
        b.y -= 15.0f;
        b.w = 150.0f;
        b.h = 30.0f;
        b.z += 1.0f;
        menu_draw_rounded_box(&b, 6.0f, color);
    }
    {
        Portrait s;

        s.x = p->x + -73.0f;
        s.y = p->y + -13.0f;
        s.z = p->z + 2.0f;
        s.w = 62.0f;
        s.h = 88.0f;
        s.scale = 0.6887f;
        s.light = 1.0f;
        s.alpha = 1.0f;
        s.tex = g_results_work->tex[p->fighter * 2 + (p->costume & 1)];
        menu_draw_character_icon(&s);
    }
    e = p->clock;
    text_printf("$s#c#B#Z", 7, 255, p->z + 3.0f);
    text_set_alpha(0x0C000000, 255);
    if (p->wins > 99)
        p->wins = 99;
    if (p->losses > 99)
        p->losses = 99;
    text_printf_centered(p->x, p->y + -40.0f, "STAGE %1d", p->stage);
    text_printf_centered(p->x + 30.0f, p->y + -20.0f, "TIME  %02d'%02d''%02d", e->min, e->sec, e->centis);
    text_printf_centered(p->x + 40.0f, p->y, "WIN/LOSE %02d/%02d", p->wins, p->losses);
}

int results_update_time_attack(void)
{
    TimeWork *t = &g_battle_mode_work;
    int wins = 0, loses = 0;
    int i;

    g_results_work->stages = 8;
    text_set_proportional(1);
    {
        Box b;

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
    }
    text_printf(s_results_fmt_title_style, 255, 11, 0.6f);
    text_printf_centered(320.0f, 38.0f, "#ZTIME ATTACK RESULTS", 150.0f);
    text_printf(s_results_fmt_scale, 1.0f);
    {
        Box b;
        Vertex v[4];
        unsigned int c[4] = {0xE0002080, 0xE0002080, 0xE0002080, 0xE0002080};

        v[0].z = v[1].z = v[2].z = v[3].z = 70.0f;
        b.x = 120.0f;
        b.y = 80.0f;
        b.w = 20.0f;
        b.h = 300.0f;
        b.z = 80.0f;
        render_fill_box(&b, 0xE0002080, 2);
        v[0].x = b.x;
        v[1].x = b.x + b.w;
        v[0].y = v[1].y = b.y + b.h;
        b.x += 235.0f;
        b.h += 15.0f;
        if (g_results_work->count >= 4) {
            render_fill_box(&b, 0xE0002080, 2);
            v[2].x = b.x;
            v[3].x = b.x + b.w;
            v[2].y = v[3].y = b.y;
            render_fill_polygon(4, v, c, 2, 0);
        }
    }
    for (i = 0; i < g_results_work->count; i++) {
        StageResult p;

        p.x = (i >= 4) * 235.0f + 130.0f;
        p.y = i % 4 * 75.0f + (i >= 4) * 15.0f + 120.0f;
        p.z = 100.0f;
        p.stage = i + 1;
        p.fighter = t->fighter[i];
        p.costume = t->costume[i];
        p.clock = &t->clocks[i];
        p.wins = t->wins[i];
        p.losses = t->losses[i];
        results_draw_time_attack_row(&p);
        wins += p.wins;
        loses += p.losses;
    }
    {
        Portrait p;
        float cx = 252.5f;
        int id = *(int *)t;
        int c = t->own_pick[1];
        int nw = wins, nl = loses;
        ClockEntry *e = &t->total_clock;
        char *name;
        float w;

        if (nw > 99)
            nw = 99;
        if (nl > 99)
            nl = 99;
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
        text_printf("$m#c#B#Z", 7, 16, 100.0f);
        text_set_alpha(0x94000000, 255);
        w = text_measure("%s", name);
        if (w > 140.0f) {
            text_set_position(620.0f - w, 420.0f);
            text_printf("%s", name);
            text_set_position(618.0f - w, 418.0f);
            text_printf("#B%s", 255, name);
        } else {
            text_printf_centered(550.0f, 420.0f, "%s", name);
            text_printf_centered(548.0f, 418.0f, "#B%s", 255, name);
        }
        if (g_results_work->count == g_results_work->stages) {
            unsigned int c[4] = {0x40303030, 0xFFE02020, 0x40303030, 0xFFE02020};
            Box b;

            b.w = 305.0f;
            b.x = cx - b.w / 2.0f;
            b.y = 400.0f;
            b.h = 15.0f;
            b.z = 90.0f;
            menu_draw_slanted_bar(&b, 8.0f, c);
            b.w = 240.0f;
            b.x = cx - b.w / 2.0f;
            b.y = 440.0f;
            b.h = 10.0f;
            menu_draw_slanted_bar(&b, 8.0f, &c[0]);
            text_printf_centered(cx, 395.0f, "$mTOTAL TIME %02d'%02d''%02d", e->min, e->sec, e->centis);
            text_printf_centered(cx, 435.0f, "$sWIN/LOSE TOTAL %02d/%02d", nw, nl);
        }
    }
    if (g_results_work->count < g_results_work->stages)
        g_results_work->wait++;
    if (g_results_work->wait > 20) {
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
