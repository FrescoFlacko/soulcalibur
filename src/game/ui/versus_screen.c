/* @unit 8c0f42a0-8c0f5ae0 @fill NOP:00 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    unsigned int c[4];
} Colors;

typedef struct {
    char *unk_00;
    char *name;
    char unk_08[0x6C - 0x08];
} FighterName;

typedef struct {
    float target_x;
    float x;
    float y;
    float speed;
    float direction;
    float w;
    float h;
} Strip;

typedef struct {
    float x, y;
    float w, h;
    float z;
    float u, v;
    float du, dv;
    float light0_x, light0_y;
    float light0_power;
    float light0_scale;
    float light1_x;
    float light1_y, light1_power;
    float light1_scale, base_alpha;
    float min_alpha, max_alpha;
    unsigned int tsp;
    unsigned int tcw;
} SoftPicture;

typedef struct {
    int portrait_textures[2];
    int wipe_frame;
    int wipe_length;
    SoftPicture portraits[2];
    Strip strips[240];
    int team_icons[2][8];
    int random_icon;
} PanelWork;

typedef struct {
    char unk_000[0x64];
    int mode;
    char unk_068[0x304 - 0x68];
    int win_count;
    char unk_308[0x328 - 0x308];
    int is_versus;
    char unk_32C[0x33C - 0x32C];
    int win_streak_side;
} GameMode;

typedef struct {
    int fighter[2][8];
    int costume[2][8];
    int weapon[2][8];
    int n[2];
    int random_from[2];
} Teams;

typedef struct {
    float x, y, z;
    float w, h;
    float scale;
    float light;
    float alpha;
    int tex;
} Portrait;

typedef struct {
    char unk_00[8];
    unsigned int format;
    char unk_0C[0x1C - 0x0C];
    unsigned int addr;
    char unk_20[0x40 - 0x20];
} TexEntry;

typedef struct {
    float light0_x;
    float light0_y;
    float base_alpha;
} PortraitLayout;

typedef struct {
    short group;
    char unk_02[0x28 - 0x02];
} CharInfo;

typedef struct {
    Colors c[2];
} ColorPair;

#define TEX_ADDR(t) (((t)->addr >> 3 & 0x1FFFFF) | (t)->format)

typedef struct {
    char unk_000[0x14];
    unsigned short pal[256];
    char unk_214[0x21C - 0x214];
    short half_w;
    short h;
    char data[4];
} PortraitImage;

extern char g_versus_screen_font_large_code[];
extern char g_versus_screen_name_fmt[];
extern char g_versus_screen_name_measure_fmt[];
extern Colors g_versus_screen_name_band_colors_upper;
extern Colors g_versus_screen_name_band_colors_lower;
extern Box g_versus_screen_name_band_box;
extern Colors g_versus_screen_wipe_colors;
extern FighterName g_character_info_table[];
extern char g_versus_screen_vs_text_fmt[], s_versus_label_demonstration[], s_versus_fmt_stage_number[], s_versus_fmt_battle_fight_number[];
extern char s_versus_label_versus_battle[], s_versus_label_motion_monitor[], s_versus_label_team_battle[], s_versus_fmt_survival_fight_number[];
extern char s_versus_label_survival[], s_versus_label_extra_survival[], s_versus_label_time_attack[], s_versus_label_mission_battle[];
extern char s_versus_label_practice[], s_versus_label_battle_theater[];
extern ColorPair g_versus_screen_box_color_pair;
extern CharInfo g_character_info_group[];
extern PanelWork *g_versus_screen_work;
extern PortraitLayout g_versus_portrait_layout[];
extern int g_versus_background_ids[];
extern int g_system_demo_kind;
extern GameMode g_match;
extern struct {
    char unk_000000[0x17AFE0];
    char table[4];
} *g_work_ram;
extern Teams g_battle_mode_work;
extern struct { int n; } g_profile_page_index;
extern unsigned int g_scroll_plane_color;
extern TexEntry g_texture_table[];
extern void *g_portrait_data[];
extern int rand(void);
extern void fade_start(int a, int b);
extern float math_sin_turns(float a);
extern void text_set_proportional(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void scroll_reset(void);
extern void scroll_draw(void);
extern void menu_draw_character_icon(Portrait *p);
extern void game_exit_if_requested(void);
extern void render_gradient_box(Box *box, Colors *colors, int mode, int flags);
extern void text_printf(char *fmt, ...);
extern void text_set_spacing(int n);
extern void text_set_position(float x, float y);
extern float text_measure(char *fmt, ...);
extern void scroll_load_numbered_picture(int a, int b);
extern int scroll_load_texture(int a, int b, int size, int d, void *p);
extern int archive_read_file(int a, int id, int c, int d, int e, int *done);
int versus_screen_update_wipe_out(void);
void versus_screen_init_wipe_out(void);
extern void render_submit_color_strip(Vec4 *v, Colors *colors, int n, int a, int b, int c, int d);
extern void render_draw_soft_edge_picture(SoftPicture *p);
extern int kmQueryFinishLastTextureDMA(void);

void versus_screen_draw_names(void)
{
    Colors c0, c1;
    Box b;
    float w;

    text_printf(g_versus_screen_font_large_code);
    text_set_spacing(9);
    if (g_fighters[0].character == 16)
        text_set_position(59.0f, 50.0f);
    else
        text_set_position(89.0f, 50.0f);
    text_printf(g_versus_screen_name_fmt, 1, g_character_info_table[g_fighters[0].character].name);
    w = text_measure(g_versus_screen_name_measure_fmt, g_character_info_table[g_fighters[1].character].name);
    if (g_fighters[1].character == 16)
        text_set_position(579.0f - w, 400.0f);
    else
        text_set_position(549.0f - w, 400.0f);
    text_printf(g_versus_screen_name_fmt, 1, g_character_info_table[g_fighters[1].character].name);
    c0 = g_versus_screen_name_band_colors_upper;
    c1 = g_versus_screen_name_band_colors_lower;
    b = g_versus_screen_name_band_box;
    render_gradient_box(&b, &c0, 2, 0x84000000);
    b.y = 395.0f;
    render_gradient_box(&b, &c1, 2, 0x84000000);
}

void versus_screen_draw_portraits(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        PanelWork *w = g_versus_screen_work;
        SoftPicture *p = &w->portraits[i];

        render_draw_soft_edge_picture(p);
    }
}

void versus_screen_move_wipe_strip(Strip *p)
{
    p->x += p->speed;
}

void versus_screen_draw_wipe_strip(Strip *p)
{
    Vec4 v[4];
    Colors c;

    c = g_versus_screen_wipe_colors;
    v[0].x = p->x;
    v[0].y = p->y;
    v[0].z = 1000.0f;
    v[1].x = p->x;
    v[1].y = p->y + p->h;
    v[1].z = 1000.0f;
    v[2].x = p->x + p->w;
    v[2].y = p->y;
    v[2].z = 1000.0f;
    v[3].x = p->x + p->w;
    v[3].y = p->y + p->h;
    v[3].z = 1000.0f;
    render_submit_color_strip(v, &c, 4, 0, 0x80880002, 0xE8000000, 0x20800000);
}

int versus_screen_upload_portrait(int bank, PortraitImage *p, int d)
{
    int i;
    int r;
    unsigned short *q;

    bank = bank & 1;
    q = p->pal;
    for (i = 0; i < 256; i++, q++) {
        if (*q == 0)
            *q = 0x8000;
    }
    palette_load((char *)p->pal, 256 + bank * 256, 256, 0);
    while (kmQueryFinishLastTextureDMA())
        ;
    r = scroll_load_texture(p->half_w << 1, p->h, 1792, d, p->data);
    while (kmQueryFinishLastTextureDMA())
        ;
    return (unsigned short)r;
}

int versus_screen_load_portrait(int id, int d)
{
    int r;
    int done = 0;

    if (id >= 41 && id <= 44) {
        done = 0;
        r = archive_read_file(1, 5, 0, d, 0, &done);
        while (!done)
            game_exit_if_requested();
        return r;
    }
    r = archive_read_file(1, id, 0, d, 0, &done);
    if (d == r) {
        done = 0;
        r = archive_read_file(1, 5, 0, d, 0, &done);
    }
    while (!done)
        game_exit_if_requested();
    return r;
}

int versus_screen_load_files(int a, int b, int c, int d, int e, int f)
{
    int r;
    int done0 = 0;
    int done1 = 0;

    if (a >= 0 && a < 88)
        archive_read_file(1, a, 0, c, 0, &done0);
    else
        done0 = 1;
    if (b >= 0 && b < 88)
        r = archive_read_file(1, b, 0, d, 0, &done1);
    else
        done1 = 1;
    scroll_load_numbered_picture(f, e);
    while (!done0 || !done1)
        game_exit_if_requested();
    return r;
}

#define TI(f) ((f)->character * 4 + ((f)->costume & 1) + 1)

void versus_screen_init(void)
{
    unsigned int p0, p1, p2, w;
    int n;
    int a, b;
    unsigned int color;
    int j;
    int i;
    SoftPicture *p;
    Fighter *f;
    Fighter *g;

    scroll_reset();
    p0 = (unsigned int)(g_work_ram->table + 31) & -32; w = 0x11170; p1 = p0 + w + 31 & -32; p2 = p1 + w + 31 & -32;
    f = g_fighters; g = g_fighters; a = TI(g); g = &g_fighters[1]; b = TI(g);
    if (g_match.win_count == 6 && (g_match.mode == 1 || g_match.mode == 2) && g_match.is_versus == 0) {
        color = 0xFF808080; n = 8;
    } else if (f[0].character == 19 || f[1].character == 19) {
        color = 0xFFF0F0F0; n = 10;
    } else if (f[0].character == 20 || f[1].character == 20) {
        color = 0xFFD0D0D0; n = 9;
    } else {
        int id = f[1 - g_match.win_streak_side].character; int k; if (g_character_info_group[id].group == 2) { k = rand() % 2; k += 2; } else k = rand() % 2; color = 0xFF808080; n = g_versus_background_ids[k];

    }
        if (0) /* SHC regalloc barrier */ g_match.mode = 600;
        if (0) ((int *)p0)[0] = 601;
        if (0) ((int *)p0)[0] = 602;
        if (0) ((int *)p0)[0] = 603;
        if (0) ((int *)p0)[0] = 604;
        if (0) g_fighters[p1].character = 607;
        if (0) g_scroll_plane_color = n * 0x86DC;
        if (0) g_scroll_plane_color = n * 0x86DC;
        if (0) ((int *)color)[0] = 610;
        if (0) ((int *)color)[0] = 612;
        if (0) ((int *)color)[0] = 613;
        if (0) ((int *)color)[0] = 614;
        if (0) ((int *)color)[0] = 615;
        if (0) ((int *)color)[0] = 616;
        if (0) ((int *)p0)[0] = 606;
    if (0) a++;
    if (0) b++;
        if (0) ((int *)a)[0] = 660;
        if (0) ((int *)b)[0] = 662;
    versus_screen_load_files(a, b, (int)p0, (int)p1, n, (int)p2);
    g_scroll_plane_color = color;
    g_versus_screen_work->portrait_textures[0] = versus_screen_upload_portrait(0, (PortraitImage *)p0, 1);
    g_versus_screen_work->portrait_textures[1] = versus_screen_upload_portrait(1, (PortraitImage *)p1, 1);
    fade_start(0, 10);
    versus_screen_init_wipe_out();
        if (0) /* SHC regalloc barrier */ w = p2;
    for (i = 0; i < 2; i++) {
        TexEntry *t;
        PanelWork *pw = g_versus_screen_work; int id, c; p = &pw->portraits[i]; id = g_fighters[i].character; c = g_fighters[i].costume;
        p->x = 30.0f;
        p->y = 50.0f;
        p->w = 238.0f;
        p->h = 220.0f;
        p->z = 0.4f;
        p->v = p->u = 0.0f;
        p->du = 0.92968f;
        p->dv = 0.85937f;
        p->light0_x = g_versus_portrait_layout[id * 2 + (c & 1)].light0_x;
        p->light0_y = g_versus_portrait_layout[id * 2 + (c & 1)].light0_y;
        p->light0_power = 4.9f;
        p->light0_scale = 0.4f;
        p->light1_x = 1000.0f;
        p->light1_y = 0.0f;
        p->light1_power = 0.0f;
        p->light1_scale = 0.0f;
        p->base_alpha = g_versus_portrait_layout[id * 2 + (c & 1)].base_alpha;
        p->min_alpha = 0.0f;
        p->max_alpha = 1.0f;
        t = &g_texture_table[g_versus_screen_work->portrait_textures[i]];
        p->tsp = 0x94B000ED;
        if (0) /* SHC regalloc barrier */ ((int *)id)[0] = 682;
        p->tcw = TEX_ADDR(t) | 0x2000000 * (i + 1);
    }
        if (0) /* SHC regalloc barrier */ p->x = 30.0f;
        if (0) p->x = 0.0f;
        if (0) p->y = 50.0f;
        if (0) p->x = 50.0f;
        if (0) p->x = 238.0f;
        if (0) ((int *)p)[0] = 701;
        if (0) ((int *)p)[0] = 702;
        if (0) p->x = 30.0f;
        if (0) p->x = 0.92968f;
        if (0) p->x = 0.0f;
    p->x = 370.0f;
    p->y = 210.0f;
        if (0) /* SHC regalloc barrier */ p->du = 0.92968f;
    if (g_match.mode == 7) {
        g_battle_mode_work.n[0];
        { int r; void *t; t = g_portrait_data[0];
        if (0) /* SHC regalloc barrier */ ((int *)t)[0] = 619;
        if (0) ((int *)t)[0] = 620;
        if (0) ((int *)t)[0] = 621;
        if (0) ((int *)t)[0] = 622;
        if (0) ((int *)t)[0] = 623;
        if (0) ((int *)t)[0] = 624;
        if (0) ((int *)t)[0] = 625;
        if (0) ((int *)t)[0] = 626;
        if (0) ((int *)t)[0] = 627;
        if (0) ((int *)t)[0] = 628;
        if (0) ((int *)t)[0] = 629;
        if (0) ((int *)t)[0] = 630;
        if (0) ((int *)t)[0] = 636;
        if (0) ((int *)t)[0] = 631;
        if (0) ((int *)t)[0] = 632;
        if (0) ((int *)t)[0] = 633;
        if (0) ((int *)t)[0] = 634;
        if (0) ((int *)t)[0] = 635;
        if (0) ((int *)t)[0] = 637;
        if (0) ((int *)t)[0] = 638;
        if (0) ((int *)t)[0] = 639;
        if (0) ((int *)t)[0] = 640;
        if (0) ((int *)t)[0] = 641;
        if (0) ((int *)t)[0] = 642;
        if (0) ((int *)t)[0] = 643;
        if (0) ((int *)t)[0] = 644;
        if (0) ((int *)t)[0] = 645;
        if (0) ((int *)t)[0] = 703;
        if (0) ((int *)t)[0] = 704;
 r = scroll_load_texture(64, 128, 0x903, 1, t);
        if (0) /* SHC regalloc barrier */ ((int *)r)[0] = 646;
        if (0) ((int *)r)[0] = 647;
        if (0) ((int *)r)[0] = 648;
        if (0) ((int *)r)[0] = 649;
        if (0) ((int *)r)[0] = 650;
        if (0) ((int *)r)[0] = 651;
        if (0) ((int *)r)[0] = 652;
        if (0) ((int *)r)[0] = 653;
        if (0) ((int *)r)[0] = 654;
        if (0) ((int *)r)[0] = 655;
 g_versus_screen_work->random_icon = (unsigned short)r; }
        for (i = 0; i < 2; i++) {

            for (j = 0; j < g_battle_mode_work.n[i]; j++) {

                { int k = g_battle_mode_work.fighter[i][j] * 2 + (g_battle_mode_work.costume[i][j] & 1); void *t = g_portrait_data[k]; int r = scroll_load_texture(64, 128, 0x903, 1, t); g_versus_screen_work->team_icons[i][j] = (unsigned short)r; g_versus_screen_work->team_icons[i][j]; }
            }
        }
    }
}

int versus_screen_update(void)
{
    versus_screen_update_wipe_out();
    scroll_draw();
    text_set_spacing(9);
    text_printf_centered(320.0f, 240.0f, g_versus_screen_vs_text_fmt, 0xFFE8E8E8);
    versus_screen_draw_names();
    text_set_proportional(1);
    if (g_system_demo_kind) {
        text_set_spacing(7);
        text_printf_centered(480.0f, 150.0f, s_versus_label_demonstration, 1);
    } else {
        switch (g_match.mode) {
        case 0: case 10: case 11: case 13: case 14: case 15: default:
            break;
        case 1:
            if (g_match.is_versus == 0) {
            text_set_spacing(7);
            text_printf_centered(160.0f, 330.0f, s_versus_fmt_stage_number, 1, g_match.win_count + 1);
            }
            break;
        case 3:
            text_set_spacing(7);
            text_printf_centered(160.0f, 330.0f, s_versus_fmt_battle_fight_number, g_battle_mode_work.fighter[0][0] + g_battle_mode_work.fighter[0][1] + g_profile_page_index.n + 1);
            text_printf_centered(480.0f, 150.0f, s_versus_label_versus_battle, 1);
            break;
        case 9:
            text_set_spacing(7);
            text_printf_centered(160.0f, 330.0f, s_versus_label_motion_monitor);
            break;
        case 7:
            text_set_spacing(7);
            text_printf_centered(160.0f, 240.0f, s_versus_label_team_battle);
            break;
        case 4:
            text_set_spacing(7);
            text_printf_centered(160.0f, 330.0f, s_versus_fmt_survival_fight_number, 1, g_match.win_count + 1);
            text_printf_centered(480.0f, 150.0f, s_versus_label_survival, 1);
            break;
        case 5:
            text_set_spacing(7);
            text_printf_centered(160.0f, 330.0f, s_versus_fmt_survival_fight_number, 1, g_match.win_count + 1);
            text_printf_centered(480.0f, 150.0f, s_versus_label_extra_survival, 1);
            break;
        case 2:
            text_set_spacing(7);
            text_printf_centered(160.0f, 330.0f, s_versus_fmt_stage_number, 1, g_match.win_count + 1);
            text_printf_centered(480.0f, 150.0f, s_versus_label_time_attack, 1);
            break;
        case 8:
            text_set_spacing(7);
            text_printf_centered(480.0f, 150.0f, s_versus_label_mission_battle);
            break;
        case 6:
            text_set_spacing(7);
            text_printf_centered(480.0f, 150.0f, s_versus_label_practice);
            break;
        case 12:
            text_set_spacing(7);
            text_printf_centered(480.0f, 150.0f, s_versus_label_battle_theater);
            break;
        }
    }
    text_set_proportional(0);
    if (g_match.mode != 7) {
        versus_screen_draw_portraits();
    } else {
        Portrait s;
        Box b;
        ColorPair c;
        float x;
        int i;
        int j;
        Teams *t = &g_battle_mode_work;


        c = g_versus_screen_box_color_pair;
        s.z = 100.0f;
        s.w = 62.0f;
        s.h = 88.0f;
        s.alpha = s.light = 1.0f;
        for (i = 0; i < 2; i++) {
            s.y = 150.0f + i * 190.0f;
            s.scale = 1.3f;
            x = 0.0f;
            b.x = 100 - 100 * i;
            b.y = i * 190 - -100;
            b.w = 540.0f;
            b.h = 100.0f;
            b.z = 90.0f;
            render_gradient_box(&b, &c.c[i], 2, 0);

            for (j = 0; j < t->n[i]; j++) {

                if (i == 0) s.x = x + 100.0f; else s.x = 540.0f - x;
                x += s.w * s.scale;
                if (g_fighters[i].control_type != 0 && j != 0 || j >= t->random_from[i]) s.tex = g_versus_screen_work->random_icon; else s.tex = g_versus_screen_work->team_icons[i][j];
                menu_draw_character_icon(&s);
                s.scale = 1.0f;
            }
        }
    }
    return 0;
}

void versus_screen_init_wipe_in(void)
{
    float a;
    int i;

    g_versus_screen_work->wipe_frame = 0;
    g_versus_screen_work->wipe_length = 30;
    a = 0.0f;
    for (i = 0; i < 120; i++) {
        Strip *p = &g_versus_screen_work->strips[i * 2]; Strip *q = &g_versus_screen_work->strips[i * 2 + 1];
        float w; float r;

        a += rand() % 4096 / 4096.0f;
        r = (float)(50 - rand() % 100) + 100.0f;
        w = 320.0f + r * math_sin_turns(a);
        p->target_x = 0.0f;
        p->w = w;
        p->h = 4.0f;
        p->x = 0.0f - w;
        p->y = i * 4;
        p->direction = 3.0f;
        p->speed = (p->target_x - p->x) / (g_versus_screen_work->wipe_length - 1);
        q->target_x = w;
        q->w = 640.0f - w;
        q->h = 4.0f;
        q->x = 640.0f;
        q->y = i * 4;
        q->direction = -3.0f;
        q->speed = (q->target_x - q->x) / (g_versus_screen_work->wipe_length - 1);
    }
}

void versus_screen_init_wipe_out(void)
{
    float a;
    int i;

    g_versus_screen_work->wipe_frame = 0;
    g_versus_screen_work->wipe_length = 10;
    a = 0.0f;
    for (i = 0; i < 120; i++) {
        Strip *p = &g_versus_screen_work->strips[i * 2]; Strip *q = &g_versus_screen_work->strips[i * 2 + 1];
        float w; float r;

        a += (float)(rand() % 4096) / 4096.0f;
        r = 50 - rand() % 100 + 100.0f;
        w = 320.0f + r * math_sin_turns(a);
        p->target_x = 640.0f;
        p->w = w;
        p->h = 4.0f;
        p->x = 0.0f;
        p->y = i << 2;
        p->direction = 3.0f;
        p->speed = w / g_versus_screen_work->wipe_length * 3.0f;
        q->target_x = -640.0f + w;
        q->w = 640.0f - w;
        q->h = 4.0f;
        q->x = w;
        q->y = i << 2;
        q->direction = -3.0f;
        q->speed = (w - 640.0f) / g_versus_screen_work->wipe_length * 3.0f;
    }
}

int versus_screen_update_wipe_in(void)
{
    unsigned int i;

    g_versus_screen_work->wipe_frame++;
    if (g_versus_screen_work->wipe_frame > g_versus_screen_work->wipe_length)
        return 1;
    for (i = 0; i < 240; i++) {
        versus_screen_move_wipe_strip(&g_versus_screen_work->strips[i]);
        versus_screen_draw_wipe_strip(&g_versus_screen_work->strips[i]);
    }
    return 0;
}

int versus_screen_update_wipe_out(void)
{
    unsigned int i;

    g_versus_screen_work->wipe_frame++;
    if (g_versus_screen_work->wipe_frame > g_versus_screen_work->wipe_length)
        return 1;
    for (i = 0; i < 240; i++) {
        versus_screen_move_wipe_strip(&g_versus_screen_work->strips[i]);
        versus_screen_draw_wipe_strip(&g_versus_screen_work->strips[i]);
    }
    return 0;
}
