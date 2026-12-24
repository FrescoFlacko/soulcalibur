/* @unit 8c0ec900-8c0ee260 @data 8c136848-8c136850 -round=zero -speed */
/* Character select: builds the lists of characters and stages and loads the pictures. */
#include "game/sc_ui_defs.h"

#define FIGHTER_COUNT 22
#define STAGE_COUNT 23
#define COSTUME_COUNT 3
#define NO_COSTUME 255
#define PREVIEW_MACROBLOCKS 96 /* in one stage preview picture */
#define MACROBLOCK_SIZE 16 /* pixels */
#define PICK_TIME 2401 /* frames to choose: 40 seconds */
#define SELECT_VOICE 55
#define FADE_FRAMES 20
#define BACKGROUND_DARK 0xFF606060
#define PORTRAIT_FILES 42
#define ARGB1555_RED 0x7C00
#define ARGB1555_GREEN 0x03E0
#define ARGB1555_BLUE 0x001F
#define ARGB1555_OPAQUE 0x8000
#define FULL_HANDICAP 100.0f

#define PREVIEW_OPEN 0 /* preview_state: the stage pictures are unpacked over many frames */
#define PREVIEW_DECODE 1
#define PREVIEW_UPLOAD 2
#define PREVIEW_NONE 4 /* finished, or not needed */

typedef struct {
    char unk_0000[0x5CCC];
    int selected_character;
    char unk_5CD0[0x86DC - 0x5CD0];
} Fighter;
extern Fighter g_fighters[2];

typedef struct {
    unsigned short held;
    unsigned short trigger;
    unsigned short unk_4;
    unsigned short repeat;
} Pad;

typedef struct {
    Pad *pad;
    int side;
    int flags;
    int state;
    void (*func)(void);
    short fighter;
    short costume;
    short weapon;
    short last_fighter;
    short last_costume;
    short base_costume;
    char metal;
    char unk_21[0x24 - 0x21];
    int col;
    int row;
    int group;
    int unk_30;
    int dimmed;
    float handicap;
    int pulse_frame;
    char unk_40[0x44 - 0x40];
    short fighters[8];
    short costumes[8];
    short weapons[8];
    char metals[8];
    int count;
    int size;
    int random_from;
    int panel_state;
    int cursor_state;
    int option_state;
    int stage_state;
    int unk_98;
} Pick;

typedef struct {
    short col;
    short row;
} GridPos;

typedef struct {
    int a;
    int b;
    int c;
} StageColor;

typedef struct {
    char unk_000[0x14];
    unsigned short pal[16];
    char unk_034[0x3C - 0x34];
    short w;
    short h;
    char data[1];
} Tim4;

typedef struct {
    char unk_000[0x14];
    unsigned short pal[256];
    char unk_214[0x21C - 0x214];
    short w;
    short h;
    char data[1];
} Tim8;

typedef struct {
    int offset;
    int size;
} ArcEntry;

typedef struct {
    int count;
    int pad[3];
    ArcEntry entry[1];
} ArcHeader;

typedef struct {
    unsigned char c[3];
} Open;

typedef struct {
    char *heap;
    int nfighter;
    unsigned char open[22][3];
    char unk_04A[0x4C - 0x4A];
    int time_left;
    int timer_on;
    char unk_054[0x60 - 0x54];
    int exit_timer;
    Pick pick[2];
    Pick *cur;
    Pick *other;
    int can_join[2];
    int unk_1AC;
    int random_allowed;
    int stage;
    int variant;
    int unk_1BC;
    int ncol[2];
    int nrow;
    int grid[2][11];
    int portrait_textures[4];
    Tim8 *images[88];
    int portrait_flip[2];
    int frame_texture;
    int marker_texture_1p;
    int marker_texture_2p;
    struct {
        unsigned short pal[2][5][16];
    } psub;
    int background_texture;
    int icon_textures[44];
    unsigned short background_palette[16];
    int preview_textures[81];
    char unk_700[0x860 - 0x700];
    int stage_color[3];
    char unk_86C[0x91C - 0x86C];
    float stage_rot[20];
    int stage_list[20];
    int nstage;
    int stage_slide_frame;
    int full_panels;
    int screen_kind;
    int panel_mode;
    int draw_background;
    char unk_9D4[0x9D8 - 0x9D4];
    int new_marks_on;
    void (*moved)(void);
    int (*usable)(void);
    void (*get_use_count)(void);
    int preview_state;
    int preview_stage;
    int preview_macroblock;
    int preview_step;
} Select;

typedef struct {
    char unk_000[0x64];
    int rule;
    char unk_068[0x154 - 0x68];
    int unk_154;
    char unk_158[0x33C - 0x158];
    int win_streak_side;
} GameMode;

extern Select g_mode_work;
extern GameMode g_match;
extern int rand(void);
extern int stage_get_variant_id(int stage, int variant);
extern int stage_is_unlocked(int id);


void select_build_stage_list(void)
{
    int table[23];
    int i;

    for (i = 0; i < 18; i++) {
        int variant0 = stage_get_variant_id(i, 0);
        int variant1 = stage_get_variant_id(i, 1);

        table[variant0] = i;
        table[variant1] = i;
    }
    g_mode_work.nstage = 0;
    for (i = 0; i < STAGE_COUNT; i++) {
        if (stage_is_unlocked(i) || i == 0) {
            int id = table[i];
            int found = 0;
            int j;

            for (j = 0; j < g_mode_work.nstage; j++) {
                if (id == g_mode_work.stage_list[j])
                    found = 1;
            }
            if (!found) {
                g_mode_work.stage_list[g_mode_work.nstage] = id;
                g_mode_work.nstage++;
            }
        }
    }
}


extern int character_is_unlocked(int n);
extern int theater_is_demo_unlocked(int n);
extern int save_get_arcade_clear_count(int n);
extern int save_has_extra_costume(int n);

/* Fills g_mode_work.open: which costumes of which characters can be chosen in this mode. Counts the characters in
 * nfighter. The random entry, character 0, is there from eleven characters up, and always in the exhibition and in
 * the team battle. */
void select_build_character_list(void)
{
    int i, j, k, slot;
    Open *entry;

    for (i = 0; i < FIGHTER_COUNT; i++) {
        Open *entry;

        slot = g_mode_work.nfighter;
        k = g_mode_work.nfighter;
        entry = (Open *)g_mode_work.open;
        entry += i;
        for (j = 0; j < COSTUME_COUNT; j++)
            entry->c[j] = 0;
    }
    switch (g_match.rule) {
    case SC_RULE_NONE:
    case SC_RULE_MOTION_MONITOR:
        /* No rule and the motion monitor: everybody. */
        for (i = 0; i < FIGHTER_COUNT; i++) {
            entry = (Open *)g_mode_work.open;
            entry += i;
            for (j = 0; j < COSTUME_COUNT; j++)
                *(entry->c + j) = NO_COSTUME;
            g_mode_work.nfighter++;
        }
        entry = &((Open *)g_mode_work.open)[0];
        entry->c[1] = 0;
        entry->c[2] = 0;
        entry = &((Open *)g_mode_work.open)[SC_CHAR_ARTHUR];
        entry->c[0] = 0;
        entry->c[1] = 0;
        entry->c[2] = 0;
        g_mode_work.nfighter--;
        entry = &((Open *)g_mode_work.open)[SC_CHAR_MAXI_TWO_NUNCHAKU];
        entry->c[0] = 0;
        entry->c[1] = 0;
        entry->c[2] = 0;
        g_mode_work.nfighter--;
        break;
    case SC_RULE_ARCADE:
    case SC_RULE_TIME_ATTACK:
    case SC_RULE_VERSUS:
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
    case SC_RULE_PRACTICE:
    case SC_RULE_TEAM_BATTLE:
    case SC_RULE_MISSION:
    case SC_RULE_BATTLE_THEATER:
    case SC_RULE_OPENING_DIRECTION:
        /* Fights: the unlocked characters, but no Inferno in the opening movie. */
        for (i = 1; i < FIGHTER_COUNT - 1; i++) {
            int unlocked;

            if (i == SC_CHAR_ARTHUR)
                continue;
            entry = &((Open *)g_mode_work.open)[i];
            unlocked = character_is_unlocked(i);
            if (unlocked) {
                entry->c[0] = NO_COSTUME;
                entry->c[1] = NO_COSTUME;
                g_mode_work.nfighter++;
            }
        }
        if (g_match.rule == SC_RULE_OPENING_DIRECTION) {
            Open *entry = &((Open *)g_mode_work.open)[SC_CHAR_INFERNO];

            if (entry->c[0]) {
                entry->c[0] = 0;
                entry->c[1] = 0;
                entry->c[2] = 0;
                g_mode_work.nfighter--;
            }
        }
        break;
    case SC_RULE_EXHIBITION_THEATER:
        for (i = 1; i < FIGHTER_COUNT; i++) {
            int slot;

            if (i == SC_CHAR_ARTHUR)
                continue;
            entry = &((Open *)g_mode_work.open)[i];
            /* The exhibition: whoever has a weapon demonstration. */
            slot = theater_is_demo_unlocked(i);
            if (slot) {
                entry->c[0] = NO_COSTUME;
                entry->c[1] = NO_COSTUME;
                g_mode_work.nfighter++;
            }
        }
        break;
    case SC_RULE_CHARACTER_PROFILES:
    case SC_RULE_ENDING_THEATER:
        for (i = 1; i < FIGHTER_COUNT; i++) {
            int demo_unlocked;

            entry = &((Open *)g_mode_work.open)[i];
            /* Profiles and endings: whoever has cleared the arcade mode. */
            demo_unlocked = save_get_arcade_clear_count(i);

            if (demo_unlocked > 0) {
                entry->c[0] = NO_COSTUME;
                entry->c[1] = NO_COSTUME;
                g_mode_work.nfighter++;
            }
        }
        break;
    }
    for (i = 1; i < FIGHTER_COUNT; i++) {
        Open *entry = (Open *)g_mode_work.open + i;

        if (entry->c[0]) {
            /* The third costume. */
            if (save_has_extra_costume(i))
                entry->c[2] = NO_COSTUME;
        }
    }
    if (g_mode_work.nfighter >= 11 || g_match.rule == SC_RULE_EXHIBITION_THEATER ||
        g_match.rule == SC_RULE_TEAM_BATTLE) {
        entry = &((Open *)g_mode_work.open)[0];
        entry->c[0] = NO_COSTUME;
        entry->c[1] = NO_COSTUME;
        g_mode_work.nfighter++;
    }
}


typedef struct {
    int error;
    int width;
    int unk_08[5];
} Image;

typedef struct {
    char unk_00[0x40];
} Texture;

typedef struct {
    char unk_00[0x30];
    Texture textures[1];
} TextureWork;

typedef struct {
    int a, b, c;
} TexRow;

typedef struct {
    int *heap;
    char unk_004[0x5BC - 0x4];
    TexRow preview_textures[23];
    char unk_6D0[0x9E8 - 0x6D0];
    int preview_state;
    int preview_stage;
    int preview_macroblock;
    int preview_step;
} StageLoad;

extern int g_stage_preview_stride;
extern int g_stage_preview_size[];
extern char *g_stage_preview_data[];
extern int g_select_preview_stage;
extern TextureWork g_scroll_plane;
extern void jpeg_open(char *a, int b, Image *out);
extern void jpeg_decode_next_macroblock(int *p);
extern void kmLoadTexture(Texture *t, int *p, int a, int b);

void select_load_stage_previews_step(void)
{
    StageLoad *loader = (StageLoad *)&g_mode_work;
    int *buffer = loader->heap;
    int stage = loader->preview_stage;
    int i;
    int unused_step;
    Image image;

    switch (loader->preview_state) {
    case PREVIEW_OPEN:
        jpeg_open(g_stage_preview_data[stage], g_stage_preview_size[stage], &image);
        if (image.error != 0) {
            loader->preview_state = PREVIEW_NONE;
            return;
        }
        g_stage_preview_stride = image.width / 2;
        loader->preview_macroblock = 0;
        loader->preview_state = PREVIEW_DECODE;
        break;
    case PREVIEW_DECODE:
        for (i = 0; i < loader->preview_step; i++) {
            int k = loader->preview_macroblock;
            int x, y;

            x = k % MACROBLOCK_SIZE;
            if (0) /* SHC regalloc barrier */
                i++;
            y = k;
            y /= MACROBLOCK_SIZE;
            x *= 8;
            jpeg_decode_next_macroblock(
                buffer + (unsigned int)y * g_stage_preview_stride * MACROBLOCK_SIZE + x);
            loader->preview_macroblock++;
            if (loader->preview_macroblock >= PREVIEW_MACROBLOCKS) {
                loader->preview_state = PREVIEW_UPLOAD;
                return;
            }
        }
        break;
    case PREVIEW_UPLOAD:
        unused_step = loader->preview_step; /* never read; settles register order */
        kmLoadTexture(&g_scroll_plane.textures[((int(*)[3])loader->preview_textures)[stage][0]],
                      buffer, 0, 0);
        kmLoadTexture(g_scroll_plane.textures +
                          ((int *)loader->preview_textures)[loader->preview_stage * 3 + 1],
                      buffer + g_stage_preview_stride * 4 * (32 / 4), 0, 0);
        kmLoadTexture(g_scroll_plane.textures +
                          ((int *)loader->preview_textures)[loader->preview_stage * 3 + 2],
                      buffer + g_stage_preview_stride * 4 * (64 / 4), 0, 0);
        loader->preview_stage++;
        while (!stage_is_unlocked(loader->preview_stage) &&
               g_select_preview_stage <= STAGE_COUNT - 1)
            loader->preview_stage++;
        if (loader->preview_stage > 22) {
            loader->preview_state = PREVIEW_NONE;
            return;
        }
        loader->preview_state = PREVIEW_OPEN;
        break;
    case PREVIEW_NONE:
        break;
    }
}


typedef struct {
    int time;
    short min;
    short sec;
    short centis;
    short unk_A;
} StageClock;

typedef struct {
    int wins;
} TeamSlot;

typedef struct {
    int unk_00[2];
    TeamSlot survival[22];
    char unk_60[0x8C - 0x60];
    StageClock clocks[8];
    StageClock total_clock;
} BattleWork;

extern BattleWork g_battle_mode_work;
extern int g_system_select_data_ready;
extern unsigned int g_scroll_plane_color;

/* Defined earlier in the original file, so their addresses are reloaded for every use.  An address
   of plain data is treated the same way, which an external function's is not. */
extern const char select_is_pick_usable;
extern const char select_apply_costume;
#define MOVED ((void (*)(void)) & select_apply_costume)
#define USABLE ((int (*)(void)) & select_is_pick_usable)

extern void opening_cast_apply_type(void);
extern int save_is_exhibition_seen(int n);
extern int select_is_team_pick_usable(void);
extern void select_apply_team_costume(void);
extern void select_single_wait_join(void);
extern void select_versus_begin(void);
extern void select_team_wait_join(void);
extern void select_solo_wait_join(void);
extern void select_practice_wait_join(void);
extern void select_opening_wait_join(void);
extern void scroll_load_numbered_picture(char *p, int n);
extern void opponent_select_next(Fighter *p, int n);

void select_init_pick(int side, Pick *pick, void (*func)(void))
{
    int i;

    pick->flags = 0;
    pick->fighter = g_fighters[side].selected_character;
    pick->costume = side;
    pick->last_fighter = -1;
    pick->last_costume = side;
    pick->weapon = -1;
    pick->metal = 0;
    pick->base_costume = side;
    pick->col = 0;
    pick->row = 0;
    pick->group = 0;
    pick->unk_30 = 0;
    pick->pulse_frame = 0;
    pick->handicap = FULL_HANDICAP;
    pick->func = 0;
    pick->side = side;
    pick->func = func;
    pick->state = -1;
    for (i = 0; i < 8; i++) {
        pick->fighters[i] = -1;
        pick->weapons[i] = -1;
        pick->costumes[i] = side;
        pick->metals[i] = 0;
    }
    pick->count = -1;
    pick->size = 3;
    pick->dimmed = 0;
    pick->random_from = -1;
    pick->panel_state = 0;
    pick->cursor_state = 0;
    pick->stage_state = 0;
    pick->option_state = 0;
}

/* Sets the character select up for the game mode: which screen it has, whether the time is limited, which step the
 * players start with and which rules a pick has to follow.
 *
 * screen_kind: 0 single, 1 versus, 2 team, 3 opening movie. full_panels: large portraits. preview_state 4: no
 * stage previews. preview_step: JPEG macroblocks to decode per frame. */
void select_setup_mode(void)
{
    void (*first_step)(void) = 0;
    Select *work = &g_mode_work;
    int i;
    BattleWork *battle;

    work->draw_background = 1;
    work->random_allowed = 1;
    switch (g_match.rule) {
    case SC_RULE_NONE:
        work->preview_state = PREVIEW_NONE;
        break;
    case SC_RULE_ARCADE:
    case SC_RULE_MOTION_MONITOR:
        work->timer_on = 1;
        work->panel_mode = 1;
        work->screen_kind = SC_SELECT_SINGLE;
        work->full_panels = 1;
        first_step = select_single_wait_join;
        work->moved = MOVED;
        work->usable = USABLE;
        work->preview_step = 8;
        break;
    case SC_RULE_VERSUS:
        work->timer_on = 0;
        work->panel_mode = 1;
        work->screen_kind = SC_SELECT_VERSUS;
        work->full_panels = 0;
        work->preview_step = 10;
        first_step = select_versus_begin;
        work->moved = MOVED;
        work->usable = USABLE;
        break;
    case SC_RULE_TEAM_BATTLE:
        work->timer_on = 0;
        work->panel_mode = 0;
        work->screen_kind = SC_SELECT_TEAM;
        work->full_panels = 0;
        work->preview_step = 10;
        opponent_select_next(g_fighters, -99);
        first_step = select_team_wait_join;
        work->moved = select_apply_team_costume;
        work->usable = select_is_team_pick_usable;
        break;
    case SC_RULE_TIME_ATTACK:
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
    case SC_RULE_MISSION:
    case SC_RULE_EXHIBITION_THEATER:
    case SC_RULE_CHARACTER_PROFILES:
    case SC_RULE_ENDING_THEATER:
        work->timer_on = 0;
        work->panel_mode = 1;
        work->screen_kind = SC_SELECT_SINGLE;
        work->full_panels = 1;
        first_step = select_solo_wait_join;
        work->moved = MOVED;
        work->usable = USABLE;
        work->preview_state = PREVIEW_NONE;
        work->preview_step = 10;
        /* Clear the records of the mode. */
        switch (g_match.rule) {
        case SC_RULE_EXHIBITION_THEATER:
            work->get_use_count = (void (*)(void))save_is_exhibition_seen;
            break;
        case SC_RULE_SURVIVAL:
        case SC_RULE_EXTRA_SURVIVAL:
            for (i = 0; i < FIGHTER_COUNT; i++)
                g_battle_mode_work.survival[i].wins = 0;
            break;
        case SC_RULE_TIME_ATTACK:
            battle = &g_battle_mode_work;
            battle->total_clock.time = 0;
            battle->total_clock.min = 0;
            battle->total_clock.sec = 0;
            battle->total_clock.centis = 0;
            battle->total_clock.unk_A = 0;
            for (i = 0; i < 8; i++) {
                battle->clocks[i].time = 0;
                battle->clocks[i].min = 0;
                battle->clocks[i].sec = 0;
                battle->clocks[i].centis = 0;
                battle->clocks[i].unk_A = 0;
            }
            break;
        case SC_RULE_MISSION:
            if (g_system_select_data_ready)
                work->heap += 0x180000;
            break;
        }
        break;
    case SC_RULE_PRACTICE:
    case SC_RULE_BATTLE_THEATER:
        work->timer_on = 0;
        work->panel_mode = 1;
        work->screen_kind = SC_SELECT_SINGLE;
        work->full_panels = 1;
        first_step = select_practice_wait_join;
        work->moved = MOVED;
        work->usable = USABLE;
        break;
    case SC_RULE_OPENING_DIRECTION:
        work->timer_on = 0;
        work->panel_mode = 0;
        work->screen_kind = SC_SELECT_OPENING;
        work->full_panels = 0;
        first_step = select_opening_wait_join;
        work->moved = MOVED;
        work->usable = USABLE;
        work->draw_background = 0;
        work->random_allowed = 0;
        work->preview_state = PREVIEW_NONE;
        work->preview_step = 10;
        work->new_marks_on = 0;
        opening_cast_apply_type();
        scroll_load_numbered_picture(work->heap, 14);
        g_scroll_plane_color = BACKGROUND_DARK;
        break;
    }
    select_init_pick(0, &work->pick[0], first_step);
    select_init_pick(1, &work->pick[1], first_step);
    if (work->full_panels && g_system_select_data_ready)
        work->full_panels = 0;
}


void select_find_cursor_cell(Pick *pick)
{
    int i, j;

    for (i = 0; i < g_mode_work.nrow; i++) {
        for (j = 0; j < g_mode_work.ncol[i]; j++) {
            if (pick->fighter == g_mode_work.grid[i][j]) {
                pick->col = j;
                pick->row = i;
            }
        }
    }
}


typedef struct {
    int unk_00;
    int h, s, v;
    int r, g, b;
} ColorWork;

typedef struct {
    int offset;
    int size;
} PackEntry;

typedef struct {
    char *base;
    char *name;
    int unk_8;
} ArchiveFile;

typedef struct {
    char pad[0x87F800];
    char buf[1];
} BigBuf;

extern ColorWork g_scratch_work;
extern char *g_work_ram;
extern ArchiveFile g_portrait_archive_files[];
extern char *g_portrait_data[];


extern char *g_portrait_data_end;
extern void color_rgb_to_hsv(int r, int g, int b);
extern void color_hsv_to_rgb(int h, int s, int v);
extern int archive_add_from_memory(int id, int index, ArchiveFile *files, char *source);
extern PackEntry *archive_get_header(int id);
extern void *mem_copy_aligned(void *, const void *, unsigned int); /* memcpy */

void select_shift_palette_hue(int hue_shift, int sat_shift, unsigned short *source, int count,
                              unsigned short *dest)
{
    int color;
    unsigned short shifted;
    unsigned short opaque;
    int i;

    for (i = 0; i < count; i++) {
        unsigned char red, green, blue;

        color = *source;
        if (0) /* SHC regalloc barrier */
            source++;
        if (0)
            source++; /* SHC regalloc barrier */
        source++;
        red = (color & ARGB1555_RED) >> 7;
        green = (color & ARGB1555_GREEN) >> 2;
        blue = (color & ARGB1555_BLUE) << 3;

        color_rgb_to_hsv(blue, green, red);
        color_hsv_to_rgb(g_scratch_work.h + hue_shift, g_scratch_work.s + sat_shift,
                         g_scratch_work.v);
        if (0) /* SHC regalloc barrier */
            count++;
        blue = g_scratch_work.r;
        if (0) /* SHC regalloc barrier */
            i++;
        if (0)
            i++; /* SHC regalloc barrier */
        green = g_scratch_work.g;
        red = g_scratch_work.b;
        if (0) /* SHC regalloc barrier */
            green = green + 1;
        if (0)
            green = green + 1; /* SHC regalloc barrier */
        if (0)
            blue = blue + 1; /* SHC regalloc barrier */
        if (0)
            blue = blue + 1; /* SHC regalloc barrier */
        shifted = (red << 7) & ARGB1555_RED;
        shifted |= (green << 2) & ARGB1555_GREEN;
        shifted |= (blue >> 3) & ARGB1555_BLUE;
        opaque = shifted | ARGB1555_OPAQUE;
        dest[i] = opaque;
    }
    if (0) /* SHC regalloc barrier */
        g_scratch_work.unk_00 = 0x03E0;
    if (0)
        g_scratch_work.unk_00 = 0x03E0; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 0x03E0; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 0x03E0; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 0x7C00; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 0x7C00; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 0x7C00; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 31; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 31; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 31; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 31; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 31; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 0x8000; /* SHC regalloc barrier */
    if (0)
        g_scratch_work.unk_00 = 0x8000; /* SHC regalloc barrier */
}

/* Unpacks the archive with the character icons and the stage previews, and lists where each one is. Some
 * characters and stages have no picture of their own and use that of another one: Maxi with two nunchaku is Maxi,
 * and the later stage rows repeat stages 10 and 18. */
void select_unpack_portraits(char *source)
{
    int header_size;
    PackEntry *entry;
    char *file;
    int packed_size;
    char *base;
    PackEntry *first;
    int i;
    int size;
    int packed;

    entry = archive_get_header(archive_add_from_memory(0, 3, g_portrait_archive_files, source));
    header_size = (entry->offset + 2) * 8 + SC_ALIGN_32 & ~SC_ALIGN_32;
    source += header_size;
    packed_size = (first = entry + 1)->size;
    size = packed_size < 0 ? -packed_size : packed_size;
    mem_copy_aligned(((BigBuf *)g_work_ram)->buf, source, size);
    if (0) /* SHC regalloc barrier */
        size = 1;
    entry = entry + 2;
    base = g_work_ram;
    base += 0x87F800;
    i = 0;
    /* Two icons for each of 21 characters; the pixels start after a header of 32 bytes. */
    while (PORTRAIT_FILES > i) {
        file = base + entry->offset;
        entry++;
        g_portrait_data[i] = &file[32];
        i++;
        if (0) /* SHC regalloc barrier */
            i = *file;
        file = base + entry->offset;
        entry++;
        g_portrait_data[i] = &file[32];
        i++;
        if (0) /* SHC regalloc barrier */
            i = *file;
        file = base + entry->offset;
        entry++;
        g_portrait_data[i] = &file[32];
        i++;
        if (0) /* SHC regalloc barrier */
            i = *file;
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
    }
    if (0) /* SHC regalloc barrier */
        entry->size = 42;
    i = 1;
    g_portrait_data[1] = g_portrait_data[0];
    g_portrait_data[42] = g_portrait_data[8];
    g_portrait_data[43] = g_portrait_data[9];
    /* The previews of stages 1 to 22. */
    while (i <= 22) {
        file = base + entry->offset;
        g_stage_preview_data[i] = file;
        packed = entry->size;
        g_stage_preview_size[i] = (packed < 0 ? -packed : packed);
        entry++;
        i++;
        file = base + entry->offset;
        g_stage_preview_data[i] = file;
        packed = entry->size;
        g_stage_preview_size[i] = (packed < 0 ? -packed : packed);
        entry++;
        i++;
        if (0) /* SHC regalloc barrier */
            entry->size = 22;
    }
    if (0) /* SHC regalloc barrier */
        g_stage_preview_size[0] = 99;
    g_stage_preview_data[0] = g_stage_preview_data[1];
    g_stage_preview_size[0] = g_stage_preview_size[1];
    g_stage_preview_data[23] = g_stage_preview_data[18];
    g_stage_preview_size[23] = g_stage_preview_size[18];
    g_stage_preview_data[24] = g_stage_preview_data[10];
    g_stage_preview_size[24] = g_stage_preview_size[10];
    g_stage_preview_data[25] = g_stage_preview_data[18];
    g_stage_preview_size[25] = g_stage_preview_size[18];
    g_stage_preview_data[26] = g_stage_preview_data[10];
    g_stage_preview_size[26] = g_stage_preview_size[10];
    if (0) /* SHC regalloc barrier */
        first->size = 5;
    source = base + entry->offset;
    g_portrait_data_end = source;
}


extern int g_system_weapon_select_on;
extern int g_system_select_load_done;
extern int g_match_rule;
extern ArcHeader *g_select_archive;
extern int g_select_stage_order[];
extern GridPos g_select_grid_positions[];
extern StageColor g_select_mode_colors[];
extern Tim4 g_select_background_image;
extern Tim4 g_select_cycling_image_1p;
extern Tim4 g_select_cycling_image_2p;
extern void scroll_reset(void);
extern void texture_free_all_pages(void);
extern int save_is_weapon_select_unlocked(void);
extern void save_get_use_count(void);
extern void render_set_linear_fog(int color, float scale);
extern void game_exit_if_requested(void);
extern int scroll_load_texture(int w, int h, int fmt, int flags, void *data);
extern void palette_load(void *pal, int start, int count, unsigned long flags);
extern void file_queue_abort(void);
extern int select_init_background_mesh(char *p);
extern void select_init_background_lights(void);
extern void bgm_fade_in(int n);
extern void bgm_play(int n);
extern void fade_start(int a, int b);
extern void sound_play_announcer(int n);

/* Sets up the character select: the lists of characters and stages, the grid with the cursors, and all textures,
 * which are loaded into the memory from buffer on. */
void select_init(char *buffer)
{
    int i, j, k;
    Tim4 *marker_1p, *marker_2p, *background;
    Tim4 *base;
    unsigned short *color;
    unsigned short first_color;
    int texture;

    scroll_reset();
    texture_free_all_pages();
    g_system_weapon_select_on = save_is_weapon_select_unlocked();

    g_mode_work.time_left = PICK_TIME;
    g_mode_work.nfighter = 0;
    g_mode_work.can_join[0] = 1;
    g_mode_work.can_join[1] = 1;
    g_mode_work.stage_slide_frame = 0;
    g_mode_work.stage_color[0] = 0;
    g_mode_work.stage_color[1] = 0;
    g_mode_work.stage_color[2] = 0xFFE9E6A9;
    g_mode_work.new_marks_on = 1;
    g_mode_work.heap = (char *)(((unsigned int)buffer + SC_ALIGN_32) & ~SC_ALIGN_32);
    g_mode_work.preview_step = 8;
    g_mode_work.preview_stage = 1;
    g_mode_work.preview_macroblock = 0;
    g_mode_work.preview_state = PREVIEW_OPEN;
    g_mode_work.get_use_count = save_get_use_count;

    /* The mode. */
    select_setup_mode();

    g_mode_work.portrait_flip[0] = 0;
    g_mode_work.portrait_flip[1] = 0;
    g_mode_work.exit_timer = 0;
    g_mode_work.stage = -1;
    g_mode_work.variant = 0;
    g_mode_work.unk_1BC = -1;

    for (i = 0; i < 20; i++)
        g_mode_work.stage_rot[i] = (float)(rand() % 6550) / 6550.0f;

    /* The lists; the stages are sorted into the order of the menu. */
    select_build_character_list();
    select_build_stage_list();

    for (i = 0; i < g_mode_work.nstage; i++) {
        if (0) /* SHC regalloc barrier */
            i++;
        for (;;) {
            break;
        }
        for (j = 0; j < g_mode_work.nstage - 1; j++) {
            {
                int order_a = g_select_stage_order[g_mode_work.stage_list[j]];
                int order_b = g_select_stage_order[g_mode_work.stage_list[j + 1]];
                if (order_a > order_b) {
                    int first_color = g_mode_work.stage_list[j];
                    g_mode_work.stage_list[j] = g_mode_work.stage_list[j + 1];
                    g_mode_work.stage_list[j + 1] = first_color;
                    if (0) /* SHC regalloc barrier */ {
                        *(int *)0 = (int)(j << 2);
                    }
                }
            }
        }
    }

    {
        /* Put the open characters into two rows, sorted by column. */
        int count[2] = {0, 0};
        Pick *pick = &g_mode_work.pick[0];
        if (0) /* SHC regalloc barrier */
            select_find_cursor_cell(pick);

        g_mode_work.nrow = 1;
        for (i = 0; i < FIGHTER_COUNT; i++) {
            unsigned char *open_flags;
            unsigned char *row_flags = g_mode_work.open[i];
            if (0) /* SHC regalloc barrier */
                (void)&open_flags;
            open_flags = row_flags;
            if ((row_flags[0] & 1) || (row_flags[1] & 1)) {
                int row = g_select_grid_positions[i].row;
                if (row == 1)
                    g_mode_work.nrow = 2;
                g_mode_work.grid[row][count[row]] = i;
                count[row]++;
            }
        }
        g_mode_work.ncol[0] = count[0];
        g_mode_work.ncol[1] = count[1];
    }

    for (i = 0; i < g_mode_work.nrow; i++) {
        for (j = 0; j < g_mode_work.ncol[i] - 1; j++) {
            for (k = 0; k < g_mode_work.ncol[i] - 1; k++) {
                if (g_select_grid_positions[g_mode_work.grid[i][k]].col >
                    g_select_grid_positions[g_mode_work.grid[i][k + 1]].col) {
                    int first_color = g_mode_work.grid[i][k];
                    g_mode_work.grid[i][k] = g_mode_work.grid[i][k + 1];
                    g_mode_work.grid[i][k + 1] = first_color;
                }
            }
        }
    }

    select_find_cursor_cell(&g_mode_work.pick[0]);
    select_find_cursor_cell(&g_mode_work.pick[1]);

    /* Five palettes for each player's marker, every one with colours 11 to 15 turned by one place. */
    background = &g_select_background_image;
    marker_1p = &g_select_cycling_image_1p;
    marker_2p = &g_select_cycling_image_2p;
    if (0) /* SHC regalloc barrier */ {
        marker_1p++;
        marker_1p++;
    }

    for (i = 0; i < 5; i++) {
        color = marker_1p->pal;
        if (0) /* SHC regalloc barrier */ {
            *(int *)0 = (int)color;
        }
        for (j = 0; j < 16; j++, color++)
            g_mode_work.psub.pal[0][i][j] = *color;

        color = marker_1p->pal;
        first_color = color[11];
        color += 11;
        for (j = 11; j < 15; j++, color++)
            *color = color[1];
        if (0) /* SHC regalloc barrier */ {
            *(int *)0 = j;
            *(int *)0 = j;
            *(int *)0 = 15;
        }
        for (;;) {
            break;
        }
        *color = first_color;
    }
    for (i = 0; i < 5; i++) {
        color = marker_2p->pal;
        if (0) /* SHC regalloc barrier */ {
            *(int *)0 = (int)color;
        }
        for (j = 0; j < 16; j++, color++)
            g_mode_work.psub.pal[1][i][j] = *color;

        color = marker_2p->pal;
        first_color = color[11];
        color += 11;
        for (j = 11; j < 15; j++, color++)
            *color = color[1];
        if (0) /* SHC regalloc barrier */ {
            *(int *)0 = j;
            *(int *)0 = j;
        }
        *color = first_color;
    }

    /* Tint the background in the colours of the mode. */
    base = (Tim4 *)g_mode_work.heap;
    {
        StageColor *stage_color = &g_select_mode_colors[g_match_rule];
        select_shift_palette_hue(stage_color->a, stage_color->b, background->pal, 16,
                                 g_mode_work.background_palette);
        g_mode_work.stage_color[0] = stage_color->a;
        g_mode_work.stage_color[1] = stage_color->b;
        g_mode_work.stage_color[2] = stage_color->c;
        render_set_linear_fog(stage_color->c, 3.31f);
    }

    switch (g_mode_work.full_panels) {
    case 1: {
        ArcEntry *row_entry;
        Tim8 *next_entry;

        /* Large portraits: find them in the loaded archive, and make black opaque. */
        while (g_system_select_load_done == 0)
            game_exit_if_requested();

        row_entry = (ArcEntry *)((char *)g_select_archive + 24);
        for (i = 0; i < g_select_archive->count - 1; i++, row_entry++) {
            if (0) /* SHC regalloc barrier */ {
                row_entry++;
            }
            if ((row_entry->size < 0 ? -row_entry->size : row_entry->size) == 0) {
                g_mode_work.images[i] = 0;
                continue;
            }
            {
                unsigned short *side;
                Tim8 *tmp_img = (Tim8 *)((char *)base + row_entry->offset);
                g_mode_work.images[i] = (Tim8 *)((char *)base + row_entry->offset);
                side = tmp_img->pal;
                for (j = 0; j < 256; j++, side++) {
                    if (*side == 0)
                        *side = ARGB1555_OPAQUE;
                }
            }
        }
        g_mode_work.images[1] = g_mode_work.images[0];
        g_mode_work.images[84] = g_mode_work.images[16];
        g_mode_work.images[85] = g_mode_work.images[17];
        row_entry--;
        g_mode_work.heap = (char *)(((unsigned int)((int *)&g_mode_work.heap + row_entry->offset +
                                                    row_entry->size) +
                                     SC_ALIGN_32) &
                                    ~SC_ALIGN_32);

        next_entry = g_mode_work.images[4];
        texture = scroll_load_texture(next_entry->w << 1, next_entry->h, SC_TEXTURE_PALETTE_8BIT, 1,
                                      next_entry->data);
        g_mode_work.portrait_textures[0] = (unsigned short)texture;
        texture = scroll_load_texture(next_entry->w << 1, next_entry->h, SC_TEXTURE_PALETTE_8BIT, 1,
                                      next_entry->data);
        g_mode_work.portrait_textures[1] = (unsigned short)texture;
        texture = scroll_load_texture(next_entry->w << 1, next_entry->h, SC_TEXTURE_PALETTE_8BIT, 1,
                                      next_entry->data);
        g_mode_work.portrait_textures[2] = (unsigned short)texture;
        texture = scroll_load_texture(next_entry->w << 1, next_entry->h, SC_TEXTURE_PALETTE_8BIT, 1,
                                      next_entry->data);
        g_mode_work.portrait_textures[3] = (unsigned short)texture;

        texture =
            scroll_load_texture(base->w << 2, base->h, SC_TEXTURE_PALETTE_4BIT, 1, base->data);
        g_mode_work.frame_texture = (unsigned short)texture;
        palette_load(base->pal, 0x300, 16, 0);
    } break;
    case 0:
        file_queue_abort();
        break;
    }

    {
        /* The other textures. */
        int mesh_size = select_init_background_mesh(g_mode_work.heap);
        select_init_background_lights();
        g_mode_work.heap += mesh_size;
    }

    texture = scroll_load_texture(marker_1p->w << 2, marker_1p->h, SC_TEXTURE_PALETTE_4BIT, 1,
                                  marker_1p->data);
    g_mode_work.marker_texture_1p = (unsigned short)texture;
    palette_load(marker_1p->pal, 0x310, 16, 0);
    texture = scroll_load_texture(marker_2p->w << 2, marker_2p->h, SC_TEXTURE_PALETTE_4BIT, 1,
                                  marker_2p->data);
    g_mode_work.marker_texture_2p = (unsigned short)texture;
    palette_load(marker_2p->pal, 0x320, 16, 0);
    texture = scroll_load_texture(background->w << 2, background->h, SC_TEXTURE_PALETTE_4BIT, 1,
                                  background->data);
    g_mode_work.background_texture = (unsigned short)texture;
    palette_load(g_mode_work.background_palette, 0x330, 16, 0);

    for (i = 0; i < 44; i++) {
        void *portrait = g_portrait_data[i];
        texture = scroll_load_texture(64, 128, SC_TEXTURE_YUV, 1, portrait);
        g_mode_work.icon_textures[i] = (unsigned short)texture;
    }

    if (g_mode_work.preview_state != PREVIEW_NONE) {
        void *dummy = g_stage_preview_data[0];
        for (i = 1; i < 26; i++) {
            for (j = 0; j < COSTUME_COUNT; j++) {
                texture = scroll_load_texture(256, 32, SC_TEXTURE_YUV, 1, dummy);
                g_mode_work.preview_textures[i * 3 + j] = (unsigned short)texture;
            }
        }
        g_mode_work.preview_textures[0] = g_mode_work.preview_textures[3];
        g_mode_work.preview_textures[1] = g_mode_work.preview_textures[4];
        g_mode_work.preview_textures[2] = g_mode_work.preview_textures[5];
        g_mode_work.preview_textures[78] = g_mode_work.preview_textures[54];
        g_mode_work.preview_textures[79] = g_mode_work.preview_textures[55];
        g_mode_work.preview_textures[80] = g_mode_work.preview_textures[56];
    }

    if (g_match_rule == SC_RULE_OPENING_DIRECTION) {
        bgm_fade_in(1);
        bgm_play(SC_BGM_OPENING_CAST);
    } else {
        bgm_play(SC_BGM_SELECT);
    }
    fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
    sound_play_announcer(SELECT_VOICE);
    if (0) /* SHC regalloc barrier */ {
        *(int *)0 = 196668;
        *(int *)0 = 196668;
        *(int *)0 = 196735;
        *(int *)0 = 196735;
        *(int *)0 = 196738;
        *(int *)0 = 196738;
        *(int *)0 = 196805;
    }
}
