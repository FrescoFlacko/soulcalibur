/* @unit 8c0c9740-8c0c9a00 -round=zero -speed */
#include "game/opening_setup.h"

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
    char *q = g_work_ram;
    char *p;

    p = q;
    p += 0x2C8000;
    g_ranking_title_loader.buffer = p;
    g_ranking_title_loader.loaded = 0;
    g_ranking_title_loader.textures_ready = 0;
    archive_read_file(6, 2, 0, p, 0, &g_ranking_title_loader.loaded);
}

void ranking_init(void)
{
    unsigned short id;
    IconSource *src;
    SurvivalRow *a;
    TimeRow *b;
    Icon *icon;
    int n;
    RankingState *m;

    camera_reset();
    fade_start(5, 40);
    ranking_request_title_textures();
    texture_reset_human_page();
    g_scroll_plane = 140;
    icon = g_ranking_face_icons;
    src = g_portrait_data;
    src++;
    for (; src < g_portrait_data + 21; icon++) {
        char *p = (src++)->pixels;
        id = scroll_load_texture(64, 128, 0x903, 0x80000001, p);
        while (kmQueryFinishLastTextureDMA()) ;
        if (0) /* SHC regalloc barrier */
            icon->id = 2;
        icon->id = id;
    }
    fighter_invalidate_body_file(g_fighters);
    if (0) /* SHC regalloc barrier */
        b->active = 128;
    if (0) /* SHC regalloc barrier */
        icon = g_ranking_face_icons;
    text_reset();
    if (0) /* SHC regalloc barrier */
        a->y = 2.0f;
    text_printf(g_ranking_init_fmt, 128, 2.0f, 2.0f);
    if (0) /* SHC regalloc barrier */
        icon->id = 2;
    m = &g_ranking_state;
    m->unk_0C = m->frame = 0;
    for (a = g_ranking_survival_rows; a < &g_ranking_survival_rows[19]; a++) {
        a->active = 0;
        a->state = 0;
        a->x = 640.0f;
        a->y = 178.0f;
        a->ex = -478.0f;
        a->ey = 178.0f;
        a->count = 0;
    }
    if (0) /* SHC regalloc barrier */
        a->ex = 2;
    for (b = g_ranking_time_rows; b < &g_ranking_time_rows[19]; b++) {
        b->active = 0;
        b->state = 0;
        b->x = 640.0f;
        b->y = 178.0f;
        b->ex = -478.0f;
        b->ey = 178.0f;
        b->count = 0;
    }
    for (b = g_ranking_extra_rows; b < &g_ranking_extra_rows[19]; b++) {
        b->active = 0;
        b->state = 0;
        b->x = 640.0f;
        b->y = 178.0f;
        b->ex = -478.0f;
        b->ey = 178.0f;
        b->count = 0;
    }
    n = character_count_unlocked();
    g_ranking_survival_rows[n - 1].active = 1;
    g_ranking_time_rows[n - 1].active = 1;
    m->board = m->next_board;
    m->next_board++;
    switch (m->next_board) {
    case 0:
    case 1:
    case 2:
    case 3:
        break;
    default:
        m->next_board = 0;
        break;
    }
    if (m->next_board == 1 && !save_is_extra_mode_unlocked(5))
        m->next_board = 2;
}

void ranking_set_board(int n)
{
    RankingState *m = &g_ranking_state;

    switch (n) {
    case 2:
    case 0:
    case 1:
    case 3:
        break;
    default:
        n = 0;
        break;
    }
    m->board = n;
    m->next_board = n;
}
