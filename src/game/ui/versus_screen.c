/* @unit 8c0f42a0-8c0f5ae0 @fill NOP:00 -round=zero -speed */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define NAME_SPACING 9
#define LABEL_SPACING 7
#define MODE_LABEL_X 480.0f /* what is played, at the top right */
#define MODE_LABEL_Y 150.0f
#define COUNT_LABEL_X 160.0f /* stage or fight number, at the bottom left */
#define COUNT_LABEL_Y 330.0f
#define PORTRAIT_WIDTH 238.0f
#define PORTRAIT_HEIGHT 220.0f
#define PORTRAIT_COLORS 256
#define TEAM_ICON_WIDTH 62.0f
#define TEAM_ICON_HEIGHT 88.0f
#define TEAM_ROW_STEP 190 /* from the first team's icons to the second's */
#define WIPE_DEPTH 1000.0f
#define WIPE_STRIP_HEIGHT 4.0f
#define WIPE_IN_FRAMES 30
#define WIPE_OUT_FRAMES 10
#define WIPE_EDGE_SWING 100 /* how far the ragged edge moves */
#define WIPE_EDGE_BASE 100.0f
#define WIPE_ISP 0xE8000000 /* always drawn, whatever the depth */
#define WIPE_TSP 0x20800000 /* opaque, no texture */
#define ALIGN_MASK 31 /* buffers start at a multiple of 32 bytes */

/* The "versus" screen before a fight: names, soft-edged portraits (or the team icons), the
   kind of fight, and the wipe of 240 strips that opens and closes it. */

#define PORTRAIT_FILE_SIZE 0x11170
#define PORTRAIT_FILE_DEFAULT 5 /* read in place of a missing portrait */
#define PORTRAIT_FILE_COUNT 88
#define PORTRAIT_FORMAT 0x700
#define ICON_FORMAT 0x903 /* team icons, 64 by 128 */
#define ARCHIVE_PORTRAITS 1
#define WIPE_ROWS 120 /* four lines each */
#define WIPE_STRIPS 240 /* a left and a right strip per row */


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
    Strip strips[WIPE_STRIPS];
    int team_icons[2][8];
    int random_icon;
} PanelWork;

typedef struct {
    char unk_000[0x64];
    int rule;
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
extern char g_versus_screen_vs_text_fmt[], s_versus_label_demonstration[],
    s_versus_fmt_stage_number[], s_versus_fmt_battle_fight_number[];
extern char s_versus_label_versus_battle[], s_versus_label_motion_monitor[],
    s_versus_label_team_battle[], s_versus_fmt_survival_fight_number[];
extern char s_versus_label_survival[], s_versus_label_extra_survival[],
    s_versus_label_time_attack[], s_versus_label_mission_battle[];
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
} * g_work_ram;
extern Teams g_battle_mode_work;
extern struct {
    int n;
} g_profile_page_index;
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

/* Both names, each on a band of colour.  Edge Master starts 30 units further out. */
void versus_screen_draw_names(void)
{
    Colors upper, lower;
    Box band;
    float width;

    text_printf(g_versus_screen_font_large_code);
    text_set_spacing(NAME_SPACING);
    if (g_fighters[0].character == SC_CHAR_EDGE_MASTER)
        text_set_position(59.0f, 50.0f);
    else
        text_set_position(89.0f, 50.0f);
    text_printf(g_versus_screen_name_fmt, 1, g_character_info_table[g_fighters[0].character].name);
    width = text_measure(g_versus_screen_name_measure_fmt,
                         g_character_info_table[g_fighters[1].character].name);
    if (g_fighters[1].character == SC_CHAR_EDGE_MASTER)
        text_set_position(579.0f - width, 400.0f);
    else
        text_set_position(549.0f - width, 400.0f);
    text_printf(g_versus_screen_name_fmt, 1, g_character_info_table[g_fighters[1].character].name);
    upper = g_versus_screen_name_band_colors_upper;
    lower = g_versus_screen_name_band_colors_lower;
    band = g_versus_screen_name_band_box;
    render_gradient_box(&band, &upper, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    band.y = 395.0f;
    render_gradient_box(&band, &lower, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
}

void versus_screen_draw_portraits(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        PanelWork *panel = g_versus_screen_work;
        SoftPicture *portrait = &panel->portraits[i];

        render_draw_soft_edge_picture(portrait);
    }
}

void versus_screen_move_wipe_strip(Strip *strip)
{
    strip->x += strip->speed;
}

void versus_screen_draw_wipe_strip(Strip *strip)
{
    Vec4 v[4];
    Colors colors;

    colors = g_versus_screen_wipe_colors;
    v[0].x = strip->x;
    v[0].y = strip->y;
    v[0].z = WIPE_DEPTH;
    v[1].x = strip->x;
    v[1].y = strip->y + strip->h;
    v[1].z = WIPE_DEPTH;
    v[2].x = strip->x + strip->w;
    v[2].y = strip->y;
    v[2].z = WIPE_DEPTH;
    v[3].x = strip->x + strip->w;
    v[3].y = strip->y + strip->h;
    v[3].z = WIPE_DEPTH;
    render_submit_color_strip(v, &colors, 4, 0, SC_PCW_COLOR_STRIP, WIPE_ISP, WIPE_TSP);
}

/* Colour 0 becomes opaque black before the palette goes to its bank. */
int versus_screen_upload_portrait(int bank, PortraitImage *image, int mode)
{
    int i;
    int texture;
    unsigned short *color;

    bank = bank & 1;
    color = image->pal;
    for (i = 0; i < PORTRAIT_COLORS; i++, color++) {
        if (*color == 0)
            *color = 0x8000;
    }
    palette_load((char *)image->pal, PORTRAIT_COLORS + bank * PORTRAIT_COLORS, PORTRAIT_COLORS, 0);
    while (kmQueryFinishLastTextureDMA())
        ;
    texture = scroll_load_texture(image->half_w << 1, image->h, PORTRAIT_FORMAT, mode, image->data);
    while (kmQueryFinishLastTextureDMA())
        ;
    return (unsigned short)texture;
}

/* Read one portrait; files 41 to 44 and missing ones are replaced by the default. */
int versus_screen_load_portrait(int file, int to)
{
    int end;
    int done = 0;

    if (file >= 41 && file <= 44) {
        done = 0;
        end = archive_read_file(ARCHIVE_PORTRAITS, PORTRAIT_FILE_DEFAULT, 0, to, 0, &done);
        while (!done)
            game_exit_if_requested();
        return end;
    }
    end = archive_read_file(ARCHIVE_PORTRAITS, file, 0, to, 0, &done);
    if (to == end) {
        done = 0;
        end = archive_read_file(ARCHIVE_PORTRAITS, PORTRAIT_FILE_DEFAULT, 0, to, 0, &done);
    }
    while (!done)
        game_exit_if_requested();
    return end;
}

/* Read both portraits and the background at the same time and wait for them. */
int versus_screen_load_files(int portrait_1p, int portrait_2p, int buffer_1p, int buffer_2p,
                             int background_to, int background)
{
    int end;
    int done_1p = 0;
    int done_2p = 0;

    if (portrait_1p >= 0 && portrait_1p < PORTRAIT_FILE_COUNT)
        archive_read_file(ARCHIVE_PORTRAITS, portrait_1p, 0, buffer_1p, 0, &done_1p);
    else
        done_1p = 1;
    if (portrait_2p >= 0 && portrait_2p < PORTRAIT_FILE_COUNT)
        end = archive_read_file(ARCHIVE_PORTRAITS, portrait_2p, 0, buffer_2p, 0, &done_2p);
    else
        done_2p = 1;
    scroll_load_numbered_picture(background, background_to);
    while (!done_1p || !done_2p)
        game_exit_if_requested();
    return end;
}

/* File of a portrait: four per character, the first two costumes at 1 and 2. */
#define PORTRAIT_FILE(f) ((f)->character * 4 + ((f)->costume & 1) + 1)

/* Sets up the screen that shows both fighters before a match: chooses the background, loads it with the two
 * portraits, and in a team battle the icons of all members. Player 1's portrait is on the upper left and player
 * 2's on the lower right. */
void versus_screen_init(void)
{
    unsigned int file_1p, file_2p, background, size;
    int picture;
    int portrait_1p, portrait_2p;
    unsigned int color;
    int j;
    int i;
    SoftPicture *portrait;
    Fighter *fighters;
    Fighter *fighter;

    scroll_reset();
    /* Two portrait files and the background picture, one after the other, 32-byte aligned. */
    file_1p = (unsigned int)(g_work_ram->table + ALIGN_MASK) & ~ALIGN_MASK;
    size = PORTRAIT_FILE_SIZE;
    file_2p = file_1p + size + ALIGN_MASK & ~ALIGN_MASK;
    background = file_2p + size + ALIGN_MASK & ~ALIGN_MASK;
    fighters = g_fighters;
    fighter = g_fighters;
    portrait_1p = PORTRAIT_FILE(fighter);
    fighter = &g_fighters[1];
    portrait_2p = PORTRAIT_FILE(fighter);

    /* Background: one for the seventh fight, one per boss, otherwise a random one of two
       that depend on the group of the character. */
    if (g_match.win_count == 6 &&
        (g_match.rule == SC_RULE_ARCADE || g_match.rule == SC_RULE_TIME_ATTACK) &&
        g_match.is_versus == 0) {
        color = 0xFF808080;
        picture = 8;
    } else if (fighters[0].character == SC_CHAR_INFERNO ||
               fighters[1].character == SC_CHAR_INFERNO) {
        color = 0xFFF0F0F0;
        picture = 10;
    } else if (fighters[0].character == SC_CHAR_CERVANTES ||
               fighters[1].character == SC_CHAR_CERVANTES) {
        color = SC_COLOR_GREY;
        picture = 9;
    } else {
        int character = fighters[1 - g_match.win_streak_side].character;
        int pick;

        if (g_character_info_group[character].group == 2) {
            pick = rand() % 2;
            pick += 2;
        } else
            pick = rand() % 2;
        color = 0xFF808080;
        picture = g_versus_background_ids[pick];
    }
    /* None of the `if (0)` lines below makes code.  They weigh on the register allocator of the
       SHC compiler; the numbers from 600 to 704 only keep the lines apart. */
    if (0) /* SHC regalloc barrier */
        g_match.rule = 600;
    if (0)
        ((int *)file_1p)[0] = 601; /* SHC regalloc barrier */
    if (0)
        ((int *)file_1p)[0] = 602; /* SHC regalloc barrier */
    if (0)
        ((int *)file_1p)[0] = 603; /* SHC regalloc barrier */
    if (0)
        ((int *)file_1p)[0] = 604; /* SHC regalloc barrier */
    if (0)
        g_fighters[file_2p].character = 607; /* SHC regalloc barrier */
    if (0)
        g_scroll_plane_color = picture * 0x86DC; /* SHC regalloc barrier */
    if (0)
        g_scroll_plane_color = picture * 0x86DC; /* SHC regalloc barrier */
    if (0)
        ((int *)color)[0] = 610; /* SHC regalloc barrier */
    if (0)
        ((int *)color)[0] = 612; /* SHC regalloc barrier */
    if (0)
        ((int *)color)[0] = 613; /* SHC regalloc barrier */
    if (0)
        ((int *)color)[0] = 614; /* SHC regalloc barrier */
    if (0)
        ((int *)color)[0] = 615; /* SHC regalloc barrier */
    if (0)
        ((int *)color)[0] = 616; /* SHC regalloc barrier */
    if (0)
        ((int *)file_1p)[0] = 606; /* SHC regalloc barrier */
    if (0)
        portrait_1p++; /* SHC regalloc barrier */
    if (0)
        portrait_2p++; /* SHC regalloc barrier */
    if (0)
        ((int *)portrait_1p)[0] = 660; /* SHC regalloc barrier */
    if (0)
        ((int *)portrait_2p)[0] = 662; /* SHC regalloc barrier */
    versus_screen_load_files(portrait_1p, portrait_2p, (int)file_1p, (int)file_2p, picture,
                             (int)background);
    g_scroll_plane_color = color;
    g_versus_screen_work->portrait_textures[0] =
        versus_screen_upload_portrait(0, (PortraitImage *)file_1p, 1);
    g_versus_screen_work->portrait_textures[1] =
        versus_screen_upload_portrait(1, (PortraitImage *)file_2p, 1);
    fade_start(SC_FADE_NONE, 10);
    versus_screen_init_wipe_out();
    if (0) /* SHC regalloc barrier */
        size = background;
    for (i = 0; i < 2; i++) {
        TexEntry *data;
        PanelWork *panel = g_versus_screen_work;
        int character, costume;

        portrait = &panel->portraits[i];
        character = g_fighters[i].character;
        costume = g_fighters[i].costume;
        portrait->x = 30.0f;
        portrait->y = 50.0f;
        portrait->w = PORTRAIT_WIDTH;
        portrait->h = PORTRAIT_HEIGHT;
        portrait->z = 0.4f;
        portrait->v = portrait->u = 0.0f;
        portrait->du = 0.92968f;
        portrait->dv = 0.85937f;
        portrait->light0_x = g_versus_portrait_layout[character * 2 + (costume & 1)].light0_x;
        portrait->light0_y = g_versus_portrait_layout[character * 2 + (costume & 1)].light0_y;
        portrait->light0_power = 4.9f;
        portrait->light0_scale = 0.4f;
        portrait->light1_x = 1000.0f;
        portrait->light1_y = 0.0f;
        portrait->light1_power = 0.0f;
        portrait->light1_scale = 0.0f;
        portrait->base_alpha = g_versus_portrait_layout[character * 2 + (costume & 1)].base_alpha;
        portrait->min_alpha = 0.0f;
        portrait->max_alpha = 1.0f;
        data = &g_texture_table[g_versus_screen_work->portrait_textures[i]];
        portrait->tsp = 0x94B000ED;
        if (0) /* SHC regalloc barrier */
            ((int *)character)[0] = 682;
        portrait->tcw = TEX_ADDR(data) | 0x2000000 * (i + 1);
    }
    if (0) /* SHC regalloc barrier */
        portrait->x = 30.0f;
    if (0)
        portrait->x = 0.0f; /* SHC regalloc barrier */
    if (0)
        portrait->y = 50.0f; /* SHC regalloc barrier */
    if (0)
        portrait->x = 50.0f; /* SHC regalloc barrier */
    if (0)
        portrait->x = 238.0f; /* SHC regalloc barrier */
    if (0)
        ((int *)portrait)[0] = 701; /* SHC regalloc barrier */
    if (0)
        ((int *)portrait)[0] = 702; /* SHC regalloc barrier */
    if (0)
        portrait->x = 30.0f; /* SHC regalloc barrier */
    if (0)
        portrait->x = 0.92968f; /* SHC regalloc barrier */
    if (0)
        portrait->x = 0.0f; /* SHC regalloc barrier */
    /* The loop set up player 1; only the place differs for player 2. */
    portrait->x = 370.0f;
    portrait->y = 210.0f;
    if (0) /* SHC regalloc barrier */
        portrait->du = 0.92968f;
    if (g_match.rule == SC_RULE_TEAM_BATTLE) {
        /* Entry 0 is the icon of a random pick; the others are two per character. */
        g_battle_mode_work.n[0];
        {
            int icon;
            void *data;

            data = g_portrait_data[0];
            if (0) /* SHC regalloc barrier */
                ((int *)data)[0] = 619;
            if (0)
                ((int *)data)[0] = 620; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 621; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 622; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 623; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 624; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 625; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 626; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 627; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 628; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 629; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 630; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 636; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 631; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 632; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 633; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 634; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 635; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 637; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 638; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 639; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 640; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 641; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 642; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 643; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 644; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 645; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 703; /* SHC regalloc barrier */
            if (0)
                ((int *)data)[0] = 704; /* SHC regalloc barrier */
            icon = scroll_load_texture(64, 128, ICON_FORMAT, 1, data);
            if (0) /* SHC regalloc barrier */
                ((int *)icon)[0] = 646;
            if (0)
                ((int *)icon)[0] = 647; /* SHC regalloc barrier */
            if (0)
                ((int *)icon)[0] = 648; /* SHC regalloc barrier */
            if (0)
                ((int *)icon)[0] = 649; /* SHC regalloc barrier */
            if (0)
                ((int *)icon)[0] = 650; /* SHC regalloc barrier */
            if (0)
                ((int *)icon)[0] = 651; /* SHC regalloc barrier */
            if (0)
                ((int *)icon)[0] = 652; /* SHC regalloc barrier */
            if (0)
                ((int *)icon)[0] = 653; /* SHC regalloc barrier */
            if (0)
                ((int *)icon)[0] = 654; /* SHC regalloc barrier */
            if (0)
                ((int *)icon)[0] = 655; /* SHC regalloc barrier */
            g_versus_screen_work->random_icon = (unsigned short)icon;
        }
        for (i = 0; i < 2; i++) {
            for (j = 0; j < g_battle_mode_work.n[i]; j++) {
                int pick =
                    g_battle_mode_work.fighter[i][j] * 2 + (g_battle_mode_work.costume[i][j] & 1);
                void *data = g_portrait_data[pick];
                int icon = scroll_load_texture(64, 128, ICON_FORMAT, 1, data);

                g_versus_screen_work->team_icons[i][j] = (unsigned short)icon;
                g_versus_screen_work->team_icons[i][j];
            }
        }
    }
}

/* Draw one frame: the kind of fight, then the portraits or the team icons. */
int versus_screen_update(void)
{
    versus_screen_update_wipe_out();
    scroll_draw();
    text_set_spacing(NAME_SPACING);
    text_printf_centered(SC_SCREEN_CENTER_X, SC_SCREEN_CENTER_Y, g_versus_screen_vs_text_fmt,
                         SC_COLOR_WHITE);
    versus_screen_draw_names();
    text_set_proportional(1);
    if (g_system_demo_kind) {
        text_set_spacing(LABEL_SPACING);
        text_printf_centered(MODE_LABEL_X, MODE_LABEL_Y, s_versus_label_demonstration, 1);
    } else {
        switch (g_match.rule) {
        case SC_RULE_NONE:
        case SC_RULE_DEMO_BATTLE:
        case SC_RULE_EXHIBITION_THEATER:
        case SC_RULE_CHARACTER_PROFILES:
        case SC_RULE_ENDING_THEATER:
        case SC_RULE_OPENING_DIRECTION:
        default:
            break;
        case SC_RULE_ARCADE:
            if (g_match.is_versus == 0) {
                text_set_spacing(LABEL_SPACING);
                text_printf_centered(COUNT_LABEL_X, COUNT_LABEL_Y, s_versus_fmt_stage_number, 1,
                                     g_match.win_count + 1);
            }
            break;
        case SC_RULE_VERSUS:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(COUNT_LABEL_X, COUNT_LABEL_Y, s_versus_fmt_battle_fight_number,
                                 g_battle_mode_work.fighter[0][0] +
                                     g_battle_mode_work.fighter[0][1] + g_profile_page_index.n + 1);
            text_printf_centered(MODE_LABEL_X, MODE_LABEL_Y, s_versus_label_versus_battle, 1);
            break;
        case SC_RULE_MOTION_MONITOR:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(COUNT_LABEL_X, COUNT_LABEL_Y, s_versus_label_motion_monitor);
            break;
        case SC_RULE_TEAM_BATTLE:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(COUNT_LABEL_X, SC_SCREEN_CENTER_Y, s_versus_label_team_battle);
            break;
        case SC_RULE_SURVIVAL:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(COUNT_LABEL_X, COUNT_LABEL_Y, s_versus_fmt_survival_fight_number,
                                 1, g_match.win_count + 1);
            text_printf_centered(MODE_LABEL_X, MODE_LABEL_Y, s_versus_label_survival, 1);
            break;
        case SC_RULE_EXTRA_SURVIVAL:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(COUNT_LABEL_X, COUNT_LABEL_Y, s_versus_fmt_survival_fight_number,
                                 1, g_match.win_count + 1);
            text_printf_centered(MODE_LABEL_X, MODE_LABEL_Y, s_versus_label_extra_survival, 1);
            break;
        case SC_RULE_TIME_ATTACK:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(COUNT_LABEL_X, COUNT_LABEL_Y, s_versus_fmt_stage_number, 1,
                                 g_match.win_count + 1);
            text_printf_centered(MODE_LABEL_X, MODE_LABEL_Y, s_versus_label_time_attack, 1);
            break;
        case SC_RULE_MISSION:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(MODE_LABEL_X, MODE_LABEL_Y, s_versus_label_mission_battle);
            break;
        case SC_RULE_PRACTICE:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(MODE_LABEL_X, MODE_LABEL_Y, s_versus_label_practice);
            break;
        case SC_RULE_BATTLE_THEATER:
            text_set_spacing(LABEL_SPACING);
            text_printf_centered(MODE_LABEL_X, MODE_LABEL_Y, s_versus_label_battle_theater);
            break;
        }
    }
    text_set_proportional(0);
    if (g_match.rule != SC_RULE_TEAM_BATTLE) {
        versus_screen_draw_portraits();
    } else {
        Portrait icon;
        Box band;
        ColorPair colors;
        float offset;
        int i;
        int j;
        Teams *teams = &g_battle_mode_work;

        colors = g_versus_screen_box_color_pair;
        icon.z = 100.0f;
        icon.w = TEAM_ICON_WIDTH;
        icon.h = TEAM_ICON_HEIGHT;
        icon.alpha = icon.light = 1.0f;
        for (i = 0; i < 2; i++) {
            icon.y = 150.0f + i * (float)TEAM_ROW_STEP;
            icon.scale = 1.3f;
            offset = 0.0f;
            band.x = 100 - 100 * i;
            band.y = i * TEAM_ROW_STEP - -100;
            band.w = 540.0f;
            band.h = 100.0f;
            band.z = 90.0f;
            render_gradient_box(&band, &colors.c[i], SC_LIST_TRANSLUCENT, 0);
            for (j = 0; j < teams->n[i]; j++) {
                if (i == 0)
                    icon.x = offset + 100.0f;
                else
                    icon.x = 540.0f - offset;
                offset += icon.w * icon.scale;
                if (g_fighters[i].control_type != SC_CONTROL_HUMAN && j != 0 ||
                    j >= teams->random_from[i])
                    icon.tex = g_versus_screen_work->random_icon;
                else
                    icon.tex = g_versus_screen_work->team_icons[i][j];
                menu_draw_character_icon(&icon);
                icon.scale = 1.0f;
            }
        }
    }
    return 0;
}

/* Strips slide in from both edges and meet at a wavy line. */
void versus_screen_init_wipe_in(void)
{
    float angle;
    int i;

    g_versus_screen_work->wipe_frame = 0;
    g_versus_screen_work->wipe_length = WIPE_IN_FRAMES;
    angle = 0.0f;
    for (i = 0; i < WIPE_ROWS; i++) {
        Strip *left = &g_versus_screen_work->strips[i * 2];
        Strip *right = &g_versus_screen_work->strips[i * 2 + 1];
        float split;
        float swing;

        angle += rand() % 4096 / SC_FIXED_ONE;
        swing = (float)(WIPE_EDGE_SWING / 2 - rand() % WIPE_EDGE_SWING) + WIPE_EDGE_BASE;
        split = 320.0f + swing * math_sin_turns(angle);
        left->target_x = 0.0f;
        left->w = split;
        left->h = WIPE_STRIP_HEIGHT;
        left->x = 0.0f - split;
        left->y = i * 4;
        left->direction = 3.0f;
        left->speed = (left->target_x - left->x) / (g_versus_screen_work->wipe_length - 1);
        right->target_x = split;
        right->w = SC_SCREEN_WIDTH_F - split;
        right->h = WIPE_STRIP_HEIGHT;
        right->x = SC_SCREEN_WIDTH_F;
        right->y = i * 4;
        right->direction = -3.0f;
        right->speed = (right->target_x - right->x) / (g_versus_screen_work->wipe_length - 1);
    }
}

/* Strips start closed and slide out over the edges, uncovering the screen. */
void versus_screen_init_wipe_out(void)
{
    float angle;
    int i;

    g_versus_screen_work->wipe_frame = 0;
    g_versus_screen_work->wipe_length = WIPE_OUT_FRAMES;
    angle = 0.0f;
    for (i = 0; i < WIPE_ROWS; i++) {
        Strip *left = &g_versus_screen_work->strips[i * 2];
        Strip *right = &g_versus_screen_work->strips[i * 2 + 1];
        float split;
        float swing;

        angle += (float)(rand() % 4096) / SC_FIXED_ONE;
        swing = WIPE_EDGE_SWING / 2 - rand() % WIPE_EDGE_SWING + WIPE_EDGE_BASE;
        split = 320.0f + swing * math_sin_turns(angle);
        left->target_x = SC_SCREEN_WIDTH_F;
        left->w = split;
        left->h = WIPE_STRIP_HEIGHT;
        left->x = 0.0f;
        left->y = i << 2;
        left->direction = 3.0f;
        left->speed = split / g_versus_screen_work->wipe_length * 3.0f;
        right->target_x = -SC_SCREEN_WIDTH_F + split;
        right->w = SC_SCREEN_WIDTH_F - split;
        right->h = WIPE_STRIP_HEIGHT;
        right->x = split;
        right->y = i << 2;
        right->direction = -3.0f;
        right->speed = (split - SC_SCREEN_WIDTH_F) / g_versus_screen_work->wipe_length * 3.0f;
    }
}

int versus_screen_update_wipe_in(void)
{
    unsigned int i;

    g_versus_screen_work->wipe_frame++;
    if (g_versus_screen_work->wipe_frame > g_versus_screen_work->wipe_length)
        return 1;
    for (i = 0; i < WIPE_STRIPS; i++) {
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
    for (i = 0; i < WIPE_STRIPS; i++) {
        versus_screen_move_wipe_strip(&g_versus_screen_work->strips[i]);
        versus_screen_draw_wipe_strip(&g_versus_screen_work->strips[i]);
    }
    return 0;
}
