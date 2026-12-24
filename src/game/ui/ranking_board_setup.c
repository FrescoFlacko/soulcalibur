/* @unit 8c0c9740-8c0c9a00 -round=zero -speed */
/* Rankings: loads the title pictures and prepares a board. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

typedef struct {
    char *buffer;
    int loaded;
    int unk_08;
    int textures_ready;
    int unk_10[3];
} TitleLoader;

typedef struct {
    unsigned int frame : 32;
    int board;
    int next_board;
    unsigned int unk_0C : 32;
} RankingState;

typedef struct {
    char *pixels;
    int unk_04;
} IconSource;

typedef struct {
    int id;
    char pad_04[40];
} Icon;

typedef struct {
    int state;
    int active;
    float x, y, ex, ey;
    char pad_18[40 - 24];
    int count;
} SurvivalRow;

typedef struct {
    int state;
    int active;
    float x, y, ex, ey;
    char pad_18[48 - 24];
    int count;
} TimeRow;

extern TitleLoader g_ranking_title_loader;
extern char *g_work_ram;
extern short g_scroll_plane;
extern IconSource g_portrait_data[21];
extern Icon g_ranking_face_icons[];
extern char g_ranking_init_fmt[];
extern RankingState g_ranking_state;
extern SurvivalRow g_ranking_survival_rows[19];
extern TimeRow g_ranking_time_rows[19], g_ranking_extra_rows[19];
extern void archive_read_file(int kind, int b, int c, char *d, int e, int *f);
extern void texture_reset_human_page(void);
extern unsigned short scroll_load_texture(int w, int h, int fmt, int n, char *pixels);
extern int kmQueryFinishLastTextureDMA(void);
extern void fighter_invalidate_body_file(Fighter *p);
extern void text_reset(void);
extern void text_printf(char *fmt, ...);
extern int character_count_unlocked(void);
extern int save_is_extra_mode_unlocked(int n);

void ranking_request_title_textures(void)
{
    char *work_ram = g_work_ram;
    char *buffer;

    buffer = work_ram;
    buffer += 0x2C8000;
    g_ranking_title_loader.buffer = buffer;
    g_ranking_title_loader.loaded = 0;
    g_ranking_title_loader.textures_ready = 0;
    archive_read_file(6, 2, 0, buffer, 0, &g_ranking_title_loader.loaded);
}

/* Prepares the next ranking board: loads the faces of the characters, puts all rows off screen and starts the last
 * one, then moves on to the board after this one. Extra survival is left out until it is unlocked. */
void ranking_init(void)
{
    unsigned short id;
    IconSource *source;
    SurvivalRow *row;
    TimeRow *time_row;
    Icon *icon;
    int row_count;
    RankingState *state;

    camera_reset();
    fade_start(SC_FADE_FROM_BLACK, 40);
    ranking_request_title_textures();
    texture_reset_human_page();
    g_scroll_plane = 140;
    icon = g_ranking_face_icons;
    source = g_portrait_data;
    source++;
    for (; source < g_portrait_data + 21; icon++) {
        char *pixels = (source++)->pixels;
        id = scroll_load_texture(64, 128, SC_TEXTURE_YUV, 0x80000001, pixels);
        while (kmQueryFinishLastTextureDMA())
            ;
        if (0) /* SHC regalloc barrier */
            icon->id = 2;
        icon->id = id;
    }
    fighter_invalidate_body_file(g_fighters);
    if (0) /* SHC regalloc barrier */
        time_row->active = 128;
    if (0) /* SHC regalloc barrier */
        icon = g_ranking_face_icons;
    text_reset();
    if (0) /* SHC regalloc barrier */
        row->y = 2.0f;
    text_printf(g_ranking_init_fmt, 128, 2.0f, 2.0f);
    if (0) /* SHC regalloc barrier */
        icon->id = 2;
    state = &g_ranking_state;
    state->unk_0C = state->frame = 0;
    for (row = g_ranking_survival_rows; row < &g_ranking_survival_rows[19]; row++) {
        row->active = 0;
        row->state = SC_RANKING_ROW_SLIDING;
        row->x = SC_SCREEN_WIDTH_F;
        row->y = 178.0f;
        row->ex = -478.0f;
        row->ey = 178.0f;
        row->count = 0;
    }
    if (0) /* SHC regalloc barrier */
        row->ex = 2;
    for (time_row = g_ranking_time_rows; time_row < &g_ranking_time_rows[19]; time_row++) {
        time_row->active = 0;
        time_row->state = SC_RANKING_ROW_SLIDING;
        time_row->x = SC_SCREEN_WIDTH_F;
        time_row->y = 178.0f;
        time_row->ex = -478.0f;
        time_row->ey = 178.0f;
        time_row->count = 0;
    }
    for (time_row = g_ranking_extra_rows; time_row < &g_ranking_extra_rows[19]; time_row++) {
        time_row->active = 0;
        time_row->state = SC_RANKING_ROW_SLIDING;
        time_row->x = SC_SCREEN_WIDTH_F;
        time_row->y = 178.0f;
        time_row->ex = -478.0f;
        time_row->ey = 178.0f;
        time_row->count = 0;
    }
    row_count = character_count_unlocked();
    g_ranking_survival_rows[row_count - 1].active = 1;
    g_ranking_time_rows[row_count - 1].active = 1;
    state->board = state->next_board;
    state->next_board++;
    switch (state->next_board) {
    case SC_BOARD_SURVIVAL:
    case SC_BOARD_EXTRA_SURVIVAL:
    case SC_BOARD_ARCADE:
    case SC_BOARD_TIME_ATTACK:
        break;
    default:
        state->next_board = SC_BOARD_SURVIVAL;
        break;
    }
    if (state->next_board == SC_BOARD_EXTRA_SURVIVAL &&
        !save_is_extra_mode_unlocked(SC_RULE_EXTRA_SURVIVAL))
        state->next_board = SC_BOARD_ARCADE;
}

void ranking_set_board(int board)
{
    RankingState *ranking_state = &g_ranking_state;

    switch (board) {
    case SC_BOARD_ARCADE:
    case SC_BOARD_SURVIVAL:
    case SC_BOARD_EXTRA_SURVIVAL:
    case SC_BOARD_TIME_ATTACK:
        break;
    default:
        board = 0;
        break;
    }
    ranking_state->board = board;
    ranking_state->next_board = board;
}
