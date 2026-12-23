/* @unit 8c0ec900-8c0ee260 @data 8c136848-8c136850 -round=zero -speed */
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
    struct { unsigned short pal[2][5][16]; } psub;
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
    int mode;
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
        int a = stage_get_variant_id(i, 0);
        int b = stage_get_variant_id(i, 1);

        table[a] = i;
        table[b] = i;
    }
    g_mode_work.nstage = 0;
    for (i = 0; i < 23; i++) {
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
void select_build_character_list(void)
{
    int i, j, k, n;
    Open *p;

    for (i = 0; i < 22; i++) {
        Open *p;

        n = g_mode_work.nfighter;
        k = g_mode_work.nfighter;
        p = (Open *)g_mode_work.open;
        p += i;
        for (j = 0; j < 3; j++)
            p->c[j] = 0;
    }
    switch (g_match.mode) {
    case 0:
    case 9:
        for (i = 0; i < 22; i++) {
            p = (Open *)g_mode_work.open;
            p += i;
            for (j = 0; j < 3; j++)
                *(p->c + j) = 255;
            g_mode_work.nfighter++;
        }
        p = &((Open *)g_mode_work.open)[0];
        p->c[1] = 0;
        p->c[2] = 0;
        p = &((Open *)g_mode_work.open)[10];
        p->c[0] = 0;
        p->c[1] = 0;
        p->c[2] = 0;
        g_mode_work.nfighter--;
        p = &((Open *)g_mode_work.open)[21];
        p->c[0] = 0;
        p->c[1] = 0;
        p->c[2] = 0;
        g_mode_work.nfighter--;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 12:
    case 15:
        for (i = 1; i < 21; i++) {
            int n;

            if (i == 10)
                continue;
            p = &((Open *)g_mode_work.open)[i];
            n = character_is_unlocked(i);
            if (n) {
                p->c[0] = 255;
                p->c[1] = 255;
                g_mode_work.nfighter++;
            }
        }
        if (g_match.mode == 15) {
            Open *p = &((Open *)g_mode_work.open)[19];

            if (p->c[0]) {
                p->c[0] = 0;
                p->c[1] = 0;
                p->c[2] = 0;
                g_mode_work.nfighter--;
            }
        }
        break;
    case 11:
        for (i = 1; i < 22; i++) {
            int n;

            if (i == 10)
                continue;
            p = &((Open *)g_mode_work.open)[i];
            n = theater_is_demo_unlocked(i);
            if (n) {
                p->c[0] = 255;
                p->c[1] = 255;
                g_mode_work.nfighter++;
            }
        }
        break;
    case 13:
    case 14:
        for (i = 1; i < 22; i++) {
            int n;

            p = &((Open *)g_mode_work.open)[i];
            n = save_get_arcade_clear_count(i);

            if (n > 0) {
                p->c[0] = 255;
                p->c[1] = 255;
                g_mode_work.nfighter++;
            }
        }
        break;
    }
    for (i = 1; i < 22; i++) {
        Open *p = (Open *)g_mode_work.open + i;

        if (p->c[0]) {
            if (save_has_extra_costume(i))
                p->c[2] = 255;
        }
    }
    if (g_mode_work.nfighter >= 11 || g_match.mode == 11 || g_match.mode == 7) {
        p = &((Open *)g_mode_work.open)[0];
        p->c[0] = 255;
        p->c[1] = 255;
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
    StageLoad *s = (StageLoad *)&g_mode_work;
    int *buf = s->heap;
    int n = s->preview_stage;
    int i;
    int d;
    Image im;

    switch (s->preview_state) {
    case 0:
        jpeg_open(g_stage_preview_data[n], g_stage_preview_size[n], &im);
        if (im.error != 0) {
            s->preview_state = 4;
            return;
        }
        g_stage_preview_stride = im.width / 2;
        s->preview_macroblock = 0;
        s->preview_state = 1;
        break;
    case 1:
        for (i = 0; i < s->preview_step; i++) {
            int k = s->preview_macroblock;
            int x, y;

            x = k % 16;
            if (0)                      /* dead reference: settles register order */
                i++;
            y = k;
            y /= 16;
            x *= 8;
            jpeg_decode_next_macroblock(buf + (unsigned int)y * g_stage_preview_stride * 16 + x);
            s->preview_macroblock++;
            if (s->preview_macroblock >= 96) {
                s->preview_state = 2;
                return;
            }
        }
        break;
    case 2:
        d = s->preview_step;            /* never read; settles register order */
        kmLoadTexture(&g_scroll_plane.textures[((int (*)[3])s->preview_textures)[n][0]], buf, 0, 0);
        kmLoadTexture(g_scroll_plane.textures + ((int *)s->preview_textures)[s->preview_stage * 3 + 1], buf + g_stage_preview_stride * 4 * (32 / 4), 0, 0);
        kmLoadTexture(g_scroll_plane.textures + ((int *)s->preview_textures)[s->preview_stage * 3 + 2], buf + g_stage_preview_stride * 4 * (64 / 4), 0, 0);
        s->preview_stage++;
        while (!stage_is_unlocked(s->preview_stage) && g_select_preview_stage <= 22)
            s->preview_stage++;
        if (s->preview_stage > 22) {
            s->preview_state = 4;
            return;
        }
        s->preview_state = 0;
        break;
    case 4:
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
#define MOVED ((void (*)(void))&select_apply_costume)
#define USABLE ((int (*)(void))&select_is_pick_usable)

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

void select_init_pick(int side, Pick *p, void (*func)(void))
{
    int i;

    p->flags = 0;
    p->fighter = g_fighters[side].selected_character;
    p->costume = side;
    p->last_fighter = -1;
    p->last_costume = side;
    p->weapon = -1;
    p->metal = 0;
    p->base_costume = side;
    p->col = 0;
    p->row = 0;
    p->group = 0;
    p->unk_30 = 0;
    p->pulse_frame = 0;
    p->handicap = 100.0f;
    p->func = 0;
    p->side = side;
    p->func = func;
    p->state = -1;
    for (i = 0; i < 8; i++) {
        p->fighters[i] = -1;
        p->weapons[i] = -1;
        p->costumes[i] = side;
        p->metals[i] = 0;
    }
    p->count = -1;
    p->size = 3;
    p->dimmed = 0;
    p->random_from = -1;
    p->panel_state = 0;
    p->cursor_state = 0;
    p->stage_state = 0;
    p->option_state = 0;
}

void select_setup_mode(void)
{
    void (*func)(void) = 0;
    Select *s = &g_mode_work;
    int i;
    BattleWork *v;

    s->draw_background = 1;
    s->random_allowed = 1;
    switch (g_match.mode) {
    case 0:
        s->preview_state = 4;
        break;
    case 1:
    case 9:
        s->timer_on = 1;
        s->panel_mode = 1;
        s->screen_kind = 0;
        s->full_panels = 1;
        func = select_single_wait_join;
        s->moved = MOVED;
        s->usable = USABLE;
        s->preview_step = 8;
        break;
    case 3:
        s->timer_on = 0;
        s->panel_mode = 1;
        s->screen_kind = 1;
        s->full_panels = 0;
        s->preview_step = 10;
        func = select_versus_begin;
        s->moved = MOVED;
        s->usable = USABLE;
        break;
    case 7:
        s->timer_on = 0;
        s->panel_mode = 0;
        s->screen_kind = 2;
        s->full_panels = 0;
        s->preview_step = 10;
        opponent_select_next(g_fighters, -99);
        func = select_team_wait_join;
        s->moved = select_apply_team_costume;
        s->usable = select_is_team_pick_usable;
        break;
    case 2:
    case 4:
    case 5:
    case 8:
    case 11:
    case 13:
    case 14:
        s->timer_on = 0;
        s->panel_mode = 1;
        s->screen_kind = 0;
        s->full_panels = 1;
        func = select_solo_wait_join;
        s->moved = MOVED;
        s->usable = USABLE;
        s->preview_state = 4;
        s->preview_step = 10;
        switch (g_match.mode) {
        case 11:
            s->get_use_count = (void (*)(void))save_is_exhibition_seen;
            break;
        case 4:
        case 5:
            for (i = 0; i < 22; i++)
                g_battle_mode_work.survival[i].wins = 0;
            break;
        case 2:
            v = &g_battle_mode_work;
            v->total_clock.time = 0;
            v->total_clock.min = 0;
            v->total_clock.sec = 0;
            v->total_clock.centis = 0;
            v->total_clock.unk_A = 0;
            for (i = 0; i < 8; i++) {
                v->clocks[i].time = 0;
                v->clocks[i].min = 0;
                v->clocks[i].sec = 0;
                v->clocks[i].centis = 0;
                v->clocks[i].unk_A = 0;
            }
            break;
        case 8:
            if (g_system_select_data_ready)
                s->heap += 0x180000;
            break;
        }
        break;
    case 6:
    case 12:
        s->timer_on = 0;
        s->panel_mode = 1;
        s->screen_kind = 0;
        s->full_panels = 1;
        func = select_practice_wait_join;
        s->moved = MOVED;
        s->usable = USABLE;
        break;
    case 15:
        s->timer_on = 0;
        s->panel_mode = 0;
        s->screen_kind = 3;
        s->full_panels = 0;
        func = select_opening_wait_join;
        s->moved = MOVED;
        s->usable = USABLE;
        s->draw_background = 0;
        s->random_allowed = 0;
        s->preview_state = 4;
        s->preview_step = 10;
        s->new_marks_on = 0;
        opening_cast_apply_type();
        scroll_load_numbered_picture(s->heap, 14);
        g_scroll_plane_color = 0xFF606060;
        break;
    }
    select_init_pick(0, &s->pick[0], func);
    select_init_pick(1, &s->pick[1], func);
    if (s->full_panels && g_system_select_data_ready)
        s->full_panels = 0;
}


void select_find_cursor_cell(Pick *p)
{
    int i, j;

    for (i = 0; i < g_mode_work.nrow; i++) {
        for (j = 0; j < g_mode_work.ncol[i]; j++) {
            if (p->fighter == g_mode_work.grid[i][j]) {
                p->col = j;
                p->row = i;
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

void select_shift_palette_hue(int dh, int ds, unsigned short *src, int n, unsigned short *dst)
{
    int c;
    unsigned short c2;
    unsigned short c3;
    int i;

    for (i = 0; i < n; i++) {
        unsigned char r, g, b;

        c = *src;
        if (0) /* SHC regalloc barrier */ src++;
        if (0) src++;
        src++;
        r = (c & 0x7C00) >> 7;
        g = (c & 0x03E0) >> 2;
        b = (c & 0x001F) << 3;

        color_rgb_to_hsv(b, g, r);
        color_hsv_to_rgb(g_scratch_work.h + dh, g_scratch_work.s + ds, g_scratch_work.v);
        if (0) /* SHC regalloc barrier */ n++;
        b = g_scratch_work.r;
        if (0) /* SHC regalloc barrier */ i++;
        if (0) i++;
        g = g_scratch_work.g;
        r = g_scratch_work.b;
        if (0) /* SHC regalloc barrier */ g = g + 1;
        if (0) g = g + 1;
        if (0) b = b + 1;
        if (0) b = b + 1;
        c2 = (r << 7) & 0x7C00;
        c2 |= (g << 2) & 0x03E0;
        c2 |= (b >> 3) & 31;
        c3 = c2 | 0x8000;
        dst[i] = c3;
    }
    if (0) /* SHC regalloc barrier */ g_scratch_work.unk_00 = 0x03E0;
    if (0) g_scratch_work.unk_00 = 0x03E0;
    if (0) g_scratch_work.unk_00 = 0x03E0;
    if (0) g_scratch_work.unk_00 = 0x03E0;
    if (0) g_scratch_work.unk_00 = 0x7C00;
    if (0) g_scratch_work.unk_00 = 0x7C00;
    if (0) g_scratch_work.unk_00 = 0x7C00;
    if (0) g_scratch_work.unk_00 = 31;
    if (0) g_scratch_work.unk_00 = 31;
    if (0) g_scratch_work.unk_00 = 31;
    if (0) g_scratch_work.unk_00 = 31;
    if (0) g_scratch_work.unk_00 = 31;
    if (0) g_scratch_work.unk_00 = 0x8000;
    if (0) g_scratch_work.unk_00 = 0x8000;
}

void select_unpack_portraits(char *src)
{
    int q;
    PackEntry *e;
    char *p;
    int m;
    char *base;
    PackEntry *h;
    int i;
    int size;
    int t;

    e = archive_get_header(archive_add_from_memory(0, 3, g_portrait_archive_files, src));
    q = (e->offset + 2) * 8 + 31 & ~31;
    src += q;
    m = (h = e + 1)->size;
    size = m < 0 ? -m : m;
    mem_copy_aligned(((BigBuf *)g_work_ram)->buf, src, size);
    if (0) /* SHC regalloc barrier */ size = 1;
    e = e + 2;
    base = g_work_ram;
    base += 0x87F800;
    i = 0;
    while (42 > i) {
        p = base + e->offset;
        e++;
        g_portrait_data[i] = &p[32];
        i++;
        if (0) /* SHC regalloc barrier */ i = *p;
        p = base + e->offset;
        e++;
        g_portrait_data[i] = &p[32];
        i++;
        if (0) /* SHC regalloc barrier */ i = *p;
        p = base + e->offset;
        e++;
        g_portrait_data[i] = &p[32];
        i++;
        if (0) /* SHC regalloc barrier */ i = *p;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
        if (0) i++;
    }
        if (0) /* SHC regalloc barrier */ e->size = 42;
    i = 1;
    g_portrait_data[1] = g_portrait_data[0];
    g_portrait_data[42] = g_portrait_data[8];
    g_portrait_data[43] = g_portrait_data[9];
    while (i <= 22) {
        p = base + e->offset;
        g_stage_preview_data[i] = p;
        t = e->size;
        g_stage_preview_size[i] = (t < 0 ? -t : t);
        e++;
        i++;
        p = base + e->offset;
        g_stage_preview_data[i] = p;
        t = e->size;
        g_stage_preview_size[i] = (t < 0 ? -t : t);
        e++;
        i++;
        if (0) /* SHC regalloc barrier */ e->size = 22;
    }
    if (0) /* SHC regalloc barrier */ g_stage_preview_size[0] = 99;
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
    if (0) /* SHC regalloc barrier */ h->size = 5;
    src = base + e->offset;
    g_portrait_data_end = src;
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
void select_init(char *buf)
{
    int i, j, k;
    Tim4 *t1, *t2, *t3;
    Tim4 *base;
    unsigned short *p;
    unsigned short tmp;
    int tex;

    scroll_reset();
    texture_free_all_pages();
    g_system_weapon_select_on = save_is_weapon_select_unlocked();

    g_mode_work.time_left = 2401;
    g_mode_work.nfighter = 0;
    g_mode_work.can_join[0] = 1;
    g_mode_work.can_join[1] = 1;
    g_mode_work.stage_slide_frame = 0;
    g_mode_work.stage_color[0] = 0;
    g_mode_work.stage_color[1] = 0;
    g_mode_work.stage_color[2] = 0xFFE9E6A9;
    g_mode_work.new_marks_on = 1;
    g_mode_work.heap = (char *)(((unsigned int)buf + 31) & ~31);
    g_mode_work.preview_step = 8;
    g_mode_work.preview_stage = 1;
    g_mode_work.preview_macroblock = 0;
    g_mode_work.preview_state = 0;
    g_mode_work.get_use_count = save_get_use_count;

    select_setup_mode();

    g_mode_work.portrait_flip[0] = 0;
    g_mode_work.portrait_flip[1] = 0;
    g_mode_work.exit_timer = 0;
    g_mode_work.stage = -1;
    g_mode_work.variant = 0;
    g_mode_work.unk_1BC = -1;

    for (i = 0; i < 20; i++)
        g_mode_work.stage_rot[i] = (float)(rand() % 6550) / 6550.0f;

    select_build_character_list();
    select_build_stage_list();

    for (i = 0; i < g_mode_work.nstage; i++) {
        if (0) /* SHC regalloc barrier */ i++;
        for (;;) { break; }
        for (j = 0; j < g_mode_work.nstage - 1; j++) {
            {
                int a = g_select_stage_order[g_mode_work.stage_list[j]];
                int b = g_select_stage_order[g_mode_work.stage_list[j + 1]];
                if (a > b) {
                    int tmp = g_mode_work.stage_list[j];
                    g_mode_work.stage_list[j] = g_mode_work.stage_list[j + 1];
                    g_mode_work.stage_list[j + 1] = tmp; if (0) /* SHC regalloc barrier */ { *(int *)0 = (int)(j << 2); }
                }
            }
        }
    }

    {
        int count[2] = { 0, 0 };
        Pick *pk = &g_mode_work.pick[0];
        if (0) /* SHC regalloc barrier */ select_find_cursor_cell(pk);

        g_mode_work.nrow = 1;
        for (i = 0; i < 22; i++) {
            unsigned char *op_s;
            unsigned char *op_r = g_mode_work.open[i];
            if (0) /* SHC regalloc barrier */ (void)&op_s;
            op_s = op_r;
            if ((op_r[0] & 1) || (op_r[1] & 1)) {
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
                if (g_select_grid_positions[g_mode_work.grid[i][k]].col > g_select_grid_positions[g_mode_work.grid[i][k + 1]].col) {
                    int tmp = g_mode_work.grid[i][k];
                    g_mode_work.grid[i][k] = g_mode_work.grid[i][k + 1];
                    g_mode_work.grid[i][k + 1] = tmp;
                }
            }
        }
    }

    select_find_cursor_cell(&g_mode_work.pick[0]);
    select_find_cursor_cell(&g_mode_work.pick[1]);

    t3 = &g_select_background_image;
    t1 = &g_select_cycling_image_1p;
    t2 = &g_select_cycling_image_2p;
    if (0) /* SHC regalloc barrier */ { t1++; t1++; }

    for (i = 0; i < 5; i++) {
        p = t1->pal;
        if (0) /* SHC regalloc barrier */ { *(int *)0 = (int)p; }
        for (j = 0; j < 16; j++, p++)
            g_mode_work.psub.pal[0][i][j] = *p;

        p = t1->pal;
        tmp = p[11];
        p += 11;
        for (j = 11; j < 15; j++, p++)
            *p = p[1];
        if (0) /* SHC regalloc barrier */ { *(int *)0 = j; *(int *)0 = j; *(int *)0 = 15; }
        for (;;) { break; }
        *p = tmp;
    }
    for (i = 0; i < 5; i++) {
        p = t2->pal;
        if (0) /* SHC regalloc barrier */ { *(int *)0 = (int)p; }
        for (j = 0; j < 16; j++, p++)
            g_mode_work.psub.pal[1][i][j] = *p;

        p = t2->pal;
        tmp = p[11];
        p += 11;
        for (j = 11; j < 15; j++, p++)
            *p = p[1];
        if (0) /* SHC regalloc barrier */ { *(int *)0 = j; *(int *)0 = j; }
        *p = tmp;
    }

    base = (Tim4 *)g_mode_work.heap;
    {
        StageColor *sc = &g_select_mode_colors[g_match_rule];
        select_shift_palette_hue(sc->a, sc->b, t3->pal, 16, g_mode_work.background_palette);
        g_mode_work.stage_color[0] = sc->a;
        g_mode_work.stage_color[1] = sc->b;
        g_mode_work.stage_color[2] = sc->c;
        render_set_linear_fog(sc->c, 3.31f);
    }

    switch (g_mode_work.full_panels) {
    case 1:
        {
            ArcEntry *e;
            Tim8 *p2;

            while (g_system_select_load_done == 0)
                game_exit_if_requested();

            e = (ArcEntry *)((char *)g_select_archive + 24);
            for (i = 0; i < g_select_archive->count - 1; i++, e++) {
                if (0) /* SHC regalloc barrier */ { e++; }
                if ((e->size < 0 ? -e->size : e->size) == 0) {
                    g_mode_work.images[i] = 0;
                    continue;
                }
                {
                    unsigned short *q;
                    Tim8 *tmp_img = (Tim8 *)((char *)base + e->offset);
                    g_mode_work.images[i] = (Tim8 *)((char *)base + e->offset);
                    q = tmp_img->pal;
                    for (j = 0; j < 256; j++, q++) {
                        if (*q == 0)
                            *q = 0x8000;
                    }
                }
            }
            g_mode_work.images[1] = g_mode_work.images[0];
            g_mode_work.images[84] = g_mode_work.images[16];
            g_mode_work.images[85] = g_mode_work.images[17];
            e--;
            g_mode_work.heap = (char *)(((unsigned int)((int *)&g_mode_work.heap + e->offset + e->size) + 31) & ~31);

            p2 = g_mode_work.images[4];
            tex = scroll_load_texture(p2->w << 1, p2->h, 0x700, 1, p2->data);
            g_mode_work.portrait_textures[0] = (unsigned short)tex;
            tex = scroll_load_texture(p2->w << 1, p2->h, 0x700, 1, p2->data);
            g_mode_work.portrait_textures[1] = (unsigned short)tex;
            tex = scroll_load_texture(p2->w << 1, p2->h, 0x700, 1, p2->data);
            g_mode_work.portrait_textures[2] = (unsigned short)tex;
            tex = scroll_load_texture(p2->w << 1, p2->h, 0x700, 1, p2->data);
            g_mode_work.portrait_textures[3] = (unsigned short)tex;

            tex = scroll_load_texture(base->w << 2, base->h, 0x500, 1, base->data);
            g_mode_work.frame_texture = (unsigned short)tex;
            palette_load(base->pal, 0x300, 16, 0);
        }
        break;
    case 0:
        file_queue_abort();
        break;
    }

    {
        int sz = select_init_background_mesh(g_mode_work.heap);
        select_init_background_lights();
        g_mode_work.heap += sz;
    }

    tex = scroll_load_texture(t1->w << 2, t1->h, 0x500, 1, t1->data);
    g_mode_work.marker_texture_1p = (unsigned short)tex;
    palette_load(t1->pal, 0x310, 16, 0);
    tex = scroll_load_texture(t2->w << 2, t2->h, 0x500, 1, t2->data);
    g_mode_work.marker_texture_2p = (unsigned short)tex;
    palette_load(t2->pal, 0x320, 16, 0);
    tex = scroll_load_texture(t3->w << 2, t3->h, 0x500, 1, t3->data);
    g_mode_work.background_texture = (unsigned short)tex;
    palette_load(g_mode_work.background_palette, 0x330, 16, 0);

    for (i = 0; i < 44; i++) {
        void *ptr = g_portrait_data[i];
        tex = scroll_load_texture(64, 128, 0x903, 1, ptr);
        g_mode_work.icon_textures[i] = (unsigned short)tex;
    }

    if (g_mode_work.preview_state != 4) {
        void *dummy = g_stage_preview_data[0];
        for (i = 1; i < 26; i++) {
            for (j = 0; j < 3; j++) {
                tex = scroll_load_texture(256, 32, 0x903, 1, dummy);
                g_mode_work.preview_textures[i * 3 + j] = (unsigned short)tex;
            }
        }
        g_mode_work.preview_textures[0] = g_mode_work.preview_textures[3];
        g_mode_work.preview_textures[1] = g_mode_work.preview_textures[4];
        g_mode_work.preview_textures[2] = g_mode_work.preview_textures[5];
        g_mode_work.preview_textures[78] = g_mode_work.preview_textures[54];
        g_mode_work.preview_textures[79] = g_mode_work.preview_textures[55];
        g_mode_work.preview_textures[80] = g_mode_work.preview_textures[56];
    }

    if (g_match_rule == 15) {
        bgm_fade_in(1);
        bgm_play(53);
    } else {
        bgm_play(33);
    }
    fade_start(5, 20);
    sound_play_announcer(55);
    if (0) /* SHC regalloc barrier */ { *(int *)0 = 196668; *(int *)0 = 196668; *(int *)0 = 196735; *(int *)0 = 196735; *(int *)0 = 196738; *(int *)0 = 196738; *(int *)0 = 196805; }
}
