/* @unit 8c051e40-8c053480 @fill NOP -round=zero -speed */
typedef struct {
    char magic[4];
    int unk_04;
    short owned;
    short page, x, y;
    short stage_rewards, theater_rewards, reward_flags, extra_rewards;
    unsigned int chars[1];
    unsigned int items[15];
    char unk_58[0x20];
    unsigned short plays[200];
    unsigned short clears[200];
} Save;
typedef struct { short id[4]; } Item;
typedef struct {
    short count;
    char locked, hidden;
    char unk_04[4];
    char names[4][64];
    Item *items[1];
} Set;
typedef struct { int count; int unk_04, unk_08; Set *sets[1]; } SetList;
typedef struct {
    char unk_000000[0x2c8000];
    char sub[0x33a100];
    int shown[67];
    int spawn_arrows;
    char unk_602210[4136];
    char lines[1][128];
} Work;
typedef struct {
    int mode, time;
    char tag[8];
    int unk_10, count, tick, unk_1C;
    int buf, album;
    char unk_28[4];
    int from_mission, card_total;
    struct Task_ *task;
    int want, pixels, picture, loaded, size, hurry;
    char unk_50[16];
    int row_count;
    char unk_64[160];
    short picture_tile, unk_106;
    int width, height, cols, rows, done, total;
    char unk_120[16];
} State;
typedef struct { int error, w, h; char unk_0C[8]; int cols, rows; } Image;
typedef struct { char unk_00[16]; short count; short unk_12; } Group;
typedef struct { char unk_00000[0xd8210]; int held, pressed, repeat, unk_D821C, unk_D8220, kind, no; } Sub;
typedef struct { short unk_00, flags; } Reward;
typedef struct { unsigned short held, pressed; } Pad;
typedef struct { int time, level; } Dim;
typedef struct Task_ { char unk_00[56]; int time; int unk_3C; Dim dim; char unk_48[60]; int card, stage, mission; } Task;
typedef struct {
    char unk_00[12];
    struct Pd { unsigned short held, pressed, c, d; } *pad;
} Pads;

#define prefetch(p) _builtin_prefetch(p)
#define QACR0 (*(unsigned *)0xff000038)
#define QACR1 (*(unsigned *)0xff00003c)

typedef struct {
    unsigned pcw, isp, tsp, tcw;
    unsigned color, offset;
    unsigned pad[2];
} Header;
typedef struct {
    unsigned pcw;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    int unk_30;
    int uv0, uv1, uv2;
} Sprite;
typedef struct { char pad_00[8]; unsigned format; char pad_0C[16]; unsigned addr; char pad_20[32]; } Tex;
typedef struct { float x, y, w, h, z; } Box;
typedef struct { int c[4]; } Quad;
typedef struct { int tex[64]; } IconTable;
typedef union { unsigned l; unsigned char b[4]; } Color;

extern Work *g_work_ram;
extern State g_mode_work;
extern int g_system_language;
extern char k_fmt_card_thumbnail_unknown[], k_fmt_category_with_count[], k_fmt_category_two_lines_with_count[], k_fmt_category[], k_fmt_category_two_lines[];
extern unsigned *g_vertex_buffer_desc;
extern Tex g_texture_table[];
extern IconTable g_gallery_card_texture_ids;
extern Quad k_bevel_box_round_corners;
extern int render_pack_uv16(float u, float v);
extern int archive_read_file(int, int, int, int, int, int *);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void render_fill_box(Box *, unsigned, int);
extern int sprintf(char *buf, char *fmt, ...);
extern char *strchr(const char *, int);
extern void menu_draw_gradient_box(Box *, float, unsigned *, Quad *);
extern Save g_mission_save;
extern char k_str_mission_save_magic[];
extern unsigned char k_save_initial_gallery_categories[];
extern unsigned short k_save_initial_art_cards[];
extern unsigned char k_save_initial_mission_places[], k_save_initial_missions[];
extern short k_save_initial_mission_position[];
extern int strncmp(const char *, const char *, int);
extern void memory_clear_words(void *, int);
extern void mission_set_place_flag(Save *, int, int);
extern void mission_set_unlock_flag(Save *, int, int);
extern char k_str_gallery_from_mission_tag[], k_str_gallery_exit_tag[];
extern short g_menu_help_hidden;
extern Pads g_match;
extern void (*g_gallery_state_table[])(void);
extern char g_fighters[], g_fighter_2p[];
extern Group g_mission_place_table[];
extern char *strncpy(char *, const char *, int);
extern void mode_change(int);
extern void fighter_invalidate_loaded_files(char *);
extern void jpeg_open(int, int, Image *);
extern void jpeg_decode_next_macroblock(int);
extern void task_run_all(void);
extern int mission_is_unlocked(Save *s, int n);
void mission_save_init(Save *);
int gallery_is_category_open(Save *, int);
int gallery_request_picture_load(int, int, int *);
void gallery_set_card_owned(Save *, int, int);
void gallery_set_category_open(Save *, int, int);
extern unsigned char g_mission_reward_theater_ids[15];

/* Clears the state, keeping one value when it was set up before. */
void gallery_mode_init(void)
{
    int again, keep;
    State *g = &g_mode_work;

    if (strncmp(g->tag, k_str_gallery_from_mission_tag, 8) == 0) {
        again = 1;
        keep = g->unk_10;
    } else {
        again = 0;
        keep = 0;
    }
    memory_clear_words(g, 304);
    strncpy(g->tag, k_str_gallery_exit_tag, 8);
    mission_save_init(&g_mission_save);
    if (0) again = keep; /* SHC regalloc barrier */
    g->mode = 0;
    g->time = 0;
    g->count = 0;
    g->album = ((int)g_work_ram + 31) & -32;
    g->unk_10 = keep;
    g->from_mission = again;
    g->picture = -1;
    g_menu_help_hidden = 1;
    g_work_ram->spawn_arrows = 1;
    mode_change(61);
    fighter_invalidate_loaded_files(g_fighters);
    fighter_invalidate_loaded_files(g_fighter_2p);
}

/* Runs one frame of the current mode, then goes on unpacking the wanted picture. */
void gallery_mode_update(void)
{
  State *g; int buf; int mode; int want; int zero; Pads *src; Work *w; int ofs;
  w = g_work_ram; ofs = 0x262000; src = &g_match; zero = 0;
  ((Sub *)(ofs + (int)w->sub))->held = src->pad->held;
  ((Sub *)(ofs + (int)g_work_ram->sub))->pressed = src->pad->pressed; ((Sub *)(ofs + (int)g_work_ram->sub))->repeat = src->pad->d;
  g = &g_mode_work; mode = g->mode;
  while (0) *(int *)g = (int)src; /* SHC regalloc barrier */
  (*g_gallery_state_table[mode])();
  if (mode != g->mode)
  {
    g->time = zero;
    g->count = zero;
    g->tick = zero;
  }
  else
    g->time++;
  buf = g->buf;
  want = g->want;
  if (want > 0)
  {
    if (g->loaded != want)
    {
      int s = gallery_request_picture_load(want, buf, &g->size);
      g->pixels = ((s + 31) & (-32)) + g->buf;
      g->loaded = want;
      g->want = -1;
    }
    else
      g->want = zero;
    g->picture = want;
  }
  else
    if ((want < 0) && (g->size != 0))
  {
    switch (want)
    {
      case -1:
      {
        Image im;
        jpeg_open(buf, g->pixels - buf, &im);
        if (im.error == 0)
        {
          g->width = im.w;
          g->height = im.h;
          g->cols = im.cols;
          g->rows = im.rows;
          g->done = zero;
          g->total = g->cols * g->rows;
          g->want = -2;
        }
        else
        {
          unsigned short *p = (unsigned short *) g->buf;
          g->width = p[6];
          g->height = p[7];
          g->pixels = (int) (p + 8);
          while (0) g = (State *)p; /* SHC regalloc barrier */
          g->want = zero;
        }
        g->hurry = zero;
        break;
      }

      case -2:
      {
        int step;
        int end;
        int y;
        int x;
        int i;
        i = g->done;
        end = i + 26;
        if ((g->hurry != 0) || (end > g->total))
          end = g->total;
        y = i / g->cols;
        x = i - (y * g->cols);
        step = g->width / 2;
        y *= step;
        for (; i < end; i++)
        {
          int ix = g->pixels;
          ix += ((x * 8) + (y * 16)) * 4;
          jpeg_decode_next_macroblock(ix);
          if ((++x) >= g->cols)
          {
            y += step;
            x = zero;
          }
        }

        g->done = i;
        if (i >= g->total)
        {
          g->want = zero;
          g->hurry = zero;
        }
        break;
      }

    }

  }
  if (g->task)
    task_run_all();
}

int gallery_is_set_15_open(void)
{
    return gallery_is_category_open(&g_mission_save, 15) != 0;
}

int mission_count_final_clears(void)
{
    int i, total, n;

    n = 0;
    total = 0;
    i = 0;
    while (1) {
        if (g_mission_place_table[i].count < 0)
            break;
        total += g_mission_place_table[i].count;
        i++;
    }
    n = 0;
    if (g_mission_save.clears[total - 2] > 0)
        n++;
    if (g_mission_save.clears[total - 1] > 0)
        n++;
    return n;
}

int mission_any_cleared(void)
{
    int i, total, ok, n;

    total = 0;
    i = 0;
    while (1) {
        if (g_mission_place_table[i].count < 0)
            break;
        total += g_mission_place_table[i].count;
        i++;
    }
    ok = 0;
    for (i = 0; i < total; i++) {
        if (g_mission_save.clears[n = i] > 0) {
            ok = 1;
            break;
        }
    }
    return ok;
}

int mission_all_cleared(void)
{
    int i, total, bad, n;

    total = 0;
    i = 0;
    while (1) {
        if (g_mission_place_table[i].count < 0)
            break;
        total += g_mission_place_table[i].count;
        i++;
    }
    bad = 0;
    for (i = 0; i < total; i++) {
        if (g_mission_save.clears[n = i] == 0) {
            bad = 1;
            break;
        }
    }
    return bad == 0;
}

int mission_all_unlocked(void)
{
    int i, total, bad;
    total = 0;

    i = 0;
    while (1) {
        if (g_mission_place_table[i].count < 0)
            break;
        total += g_mission_place_table[i].count;
        i++;
    }
    bad = 0;
    for (i = 0; i < total; i++) {
        if (mission_is_unlocked((Save *)&g_mission_save, i) == 0) {
            bad = 1;
            break;
        }
    }
    return bad == 0;
}

int gallery_all_cards_owned(void)
{
    return g_mission_save.owned >= 0x152;
}

int gallery_check_always_true(void)
{
    return 1;
}

int gallery_get_reward_flag(int n)
{
    return g_mission_save.reward_flags & (1 << n);
}

int theater_is_demo_unlocked(int id)
{
    int i;

    switch (id) {
    case 1:
    case 4:
    case 11:
    case 12:
    case 13:
        return 1;
    }
    for (i = 1; i < sizeof(g_mission_reward_theater_ids); i++) {
        if (g_mission_reward_theater_ids[i] == id)
            break;
    }
    if (i < sizeof(g_mission_reward_theater_ids) && i < g_mission_save.theater_rewards)
        return 1;
    return 0;
}

/* Resets the save block unless it already carries the magic. */
void mission_save_init(Save *s)
{
    int i;
    int j;
    unsigned char *first;
    unsigned short *p;
    if (strncmp(s->magic, k_str_mission_save_magic, 4) == 0) return;
    memory_clear_words(s, 936);
    s->magic[0] = 'C';
    s->magic[1] = 'G';
    s->magic[2] = 'M';
    s->magic[3] = 'S';
    for (first = k_save_initial_gallery_categories, i = 0; i < 1; i++) gallery_set_category_open(s, *first++, 1);
    for (p = k_save_initial_art_cards, i = 0; (unsigned)i < 57; i += 3) {
        gallery_set_card_owned(s, *p++, 1);
        gallery_set_card_owned(s, *p++, 1);
        gallery_set_card_owned(s, *p++, 1);
    }
    for (i = 0; ; i++) {
        if (k_save_initial_mission_places[i] == 255) break;
        mission_set_place_flag(s, k_save_initial_mission_places[i], 1);
    }
    for (i = 0; ; i++) {
        if (k_save_initial_missions[i] == 255) break;
        mission_set_unlock_flag(s, k_save_initial_missions[i], 1);
    }
    for (i = 0; i < 200; i++) {
        g_mission_save.plays[i] = 0;
        g_mission_save.clears[i] = 0;
    }
    s->page = k_save_initial_mission_position[0];
    s->x = k_save_initial_mission_position[1];
    s->y = k_save_initial_mission_position[2];
}

/* Adds or removes an item, keeping the number owned up to date. */
void gallery_set_card_owned(Save *s, int n, int on)
{
    int k, had;

    n--;
    if (n >= 0 && n < 465) {
        k = n >> 5;
        n = 1 << (n & 31);
        had = s->items[k] & n;
        if (on) {
            s->items[k] |= n;
            if (!had) s->owned++;
        } else {
            s->items[k] &= ~n;
            if (had) s->owned--;
        }
    }
}

int gallery_is_card_owned(Save *s, int n)
{
    int k;

    n--;
    if (n >= 0 && n < 465) {
        k = n >> 5;
        n = 1 << (n & 31);
        k = s->items[k] & n;
    } else
        k = 0;
    return k != 0;
}

void gallery_set_category_open(Save *s, int n, int on)
{
    int k;

    if (n >= 0 && n < 17) {
        k = n >> 5;
        n = 1 << (n & 31);
        if (on)
            s->chars[k] |= n;
        else
            s->chars[k] &= ~n;
    }
}

int gallery_is_category_open(Save *s, int n)
{
    int k;

    if (n >= 0 && n < 17) {
        k = n >> 5;
        n = 1 << (n & 31);
        k = s->chars[k] & n;
    } else
        k = 0;
    return k != 0;
}

/* Counts the items of a set that are owned. */
int gallery_count_owned_in_set(Set *set)
{
    int n, total = 0;
    Item **p = set->items;
    for (n = set->count; n > 0; n--) {
        Item *it = *p++;
        if (gallery_is_card_owned(&g_mission_save, it->id[0])) total++;
    }
    return total;
}

int gallery_request_picture_load(int a, int b, int *done)
{
    int r;
    *done = 0;
    r = archive_read_file(8, a, 0, b, 0, done);
    return r - b;
}

/* Draws an icon, scaled about its centre, or a placeholder when no < 0. */
/* Draws an icon with the texture strip, or a placeholder box and text when there is none. */
void gallery_draw_card_thumbnail(int x, int y, int no, unsigned level, float z, float scale)
{
    unsigned color = level << 16 | level << 8 | level | 0xff000000;

    if (no < 0) {
        Box b;
        text_printf_centered((float)(x + 32), (float)(y + 7), k_fmt_card_thumbnail_unknown, color, z + 0.0001f);
        b.x = (float)x;
        b.y = (float)y;
        b.w = 64.0f;
        b.h = 48.0f;
        b.z = z;
        render_fill_box(&b, 0xff000000, 0);
    } else {
        unsigned *sq = g_vertex_buffer_desc;
        Header *h;
        Sprite *p;
        float w, ht;
        int left, top;
        Sprite *next;
        register unsigned end;

        QACR0 = QACR1 = *sq >> 24;
        h = (Header *)((*sq & 0x3ffffff) | 0xe0000000);
        h->pcw = 0xa0840009;
        h->isp = 0x82400000;
        if (scale == 1.0f) h->tsp = 0x949180db;
        else h->tsp = 0x9491a0db;
        h->tcw = (g_texture_table[g_gallery_card_texture_ids.tex[no]].addr >> 3 & 0x1fffff) | g_texture_table[g_gallery_card_texture_ids.tex[no]].format;
        h->color = color;
        h->offset = 0;
        prefetch(h);
        p = (Sprite *)(h + 1);
        left = (int)((float)(x + 32) - scale * 32.0f);
        {
            int cy = y + 24;
            top = (int)((float)cy - scale * 24.0f);
        }
        w = scale * 64.0f;
        ht = scale * 48.0f;
        p->pcw = 0xf0000000;
        p->z0 = p->z1 = p->z2 = z;
        p->x0 = (float)left;
        p->y0 = (float)top;
        p->x1 = (float)left + w;
        p->y1 = (float)top;
        p->x2 = (float)left + w;
        p->y2 = (float)top + ht;
        p->x3 = (float)left;
        p->y3 = (float)top + ht;
        p->uv0 = 0;
        p->uv1 = 0x3f800000;
        p->uv2 = render_pack_uv16(1.0f, 0.75f);
        prefetch(p);
        prefetch((char *)p + 32);
        next = p + 1;
        end = 0xfc000000;
        end &= *sq;
        end |= (unsigned)next & 0x3ffffff;
        *sq = end;
    }
}

/* Formats up to five lines of the set list, starting at line first. */
int gallery_format_category_list(SetList *list, int first, int line)
{
    char buf[128];
    int row = line;
    int total = 0;
    int n;
    int i;
    char *name;
    Set **p = list->sets;
    int skip = -first;
    char *dash;
    g_work_ram->shown[0] = -1;
    n = 0;
    for (i = 0; i < list->count; i++, p++) {
        if (gallery_is_category_open(&g_mission_save, i)) {
            total += (*p)->count;
            n++;
            if (skip < 0 || skip >= 5) {
                skip++;
                continue;
            }
            g_work_ram->shown[skip] = i;
            g_work_ram->shown[skip + 1] = -1;
            if ((*p)->locked == 0 && (*p)->hidden == 0) {
                dash = strchr(name = (*p)->names[g_system_language - 1], '-');
                if (dash == 0) {
                    sprintf(buf, k_fmt_category_with_count, (*p)->names[g_system_language - 1], gallery_count_owned_in_set(*p), (*p)->count);
                } else {
                    *dash = 0;
                    sprintf(buf, k_fmt_category_two_lines_with_count, name, dash + 2, gallery_count_owned_in_set(*p), (*p)->count);
                    *dash = '-';
                }
            } else {
                dash = strchr(name = (*p)->names[g_system_language - 1], '-');
                if (dash == 0) {
                    sprintf(buf, k_fmt_category, (*p)->names[g_system_language - 1]);
                } else {
                    *dash = 0;
                    sprintf(buf, k_fmt_category_two_lines, name, dash + 2);
                    *dash = '-';
                }
            }
            _builtin_strcpy(g_work_ram->lines[row], buf);
            row++;
            skip++;
        }
    }
    g_mode_work.row_count = n;
    g_mode_work.card_total = total;
    return row - line;
}

/* Draws a bevelled box whose face is a quarter as bright as the outline. */
void menu_draw_bevel_box(float x, float y, float w, float h, float z, unsigned color)
{
    unsigned c[9];
    Quad q;
    Color dark;
    Box b;
    q = k_bevel_box_round_corners;
    dark.l = color;
    c[8] = color;
    dark.b[2] >>= 2;
    dark.b[1] >>= 2;
    dark.b[0] >>= 2;
    c[4] = c[5] = c[6] = c[7] = dark.l;
    c[1] = 0xffe0e0e0;
    c[3] = 0xffd0d0d0;
    c[0] = c[2] = 0xff808080;
    b.x = x;
    b.y = y;
    b.w = w;
    b.h = h;
    b.z = z;
    menu_draw_gradient_box(&b, 8.0f, c, &q);
}

extern int g_gallery_points;
extern char k_fmt_gallery_points[], k_fmt_card_count_template[];
extern short g_scroll_plane;
extern int text_printf(char *fmt, ...);
extern void texture_set_page(int n);
extern void scroll_load_texture(int a, int b, int c, int d, int e);

void gallery_draw_points(void)
{
    int n = g_gallery_points;

    if (n > 999999)
        n = 999999;
    text_printf(k_fmt_gallery_points, 0xffe8e8e8, 600.0, n);
}

void gallery_draw_card_count(int a, int b, int c)
{
    char buf[256];

    sprintf(buf, k_fmt_card_count_template, c, c);
    text_printf(buf, 0xffe8e8e8, 600.0, a, b);
}

void gallery_upload_current_picture(void)
{
    texture_set_page(0);
    g_scroll_plane = g_mode_work.picture_tile;
    scroll_load_texture(g_mode_work.width, g_mode_work.height, 0x903, 0, g_mode_work.pixels);
}

extern SetList *g_mission_reward_sets;
extern unsigned char g_mission_reward_stage_ids[];
extern Task *g_task_current;
extern Pad *g_match_pads[];
extern float g_menu_window_depth;
extern char k_task_name_gallery_unlock_notice[];
extern int mission_is_place_open(Save *, int);
extern int save_is_stage_unlocked(int), save_is_extra_mode_unlocked(int), save_has_extra_costume(int), save_is_weapon_select_unlocked(void), save_is_metal_mode_unlocked(void);
extern void save_unlock_stage(int), save_unlock_extra_mode(int), save_unlock_extra_costume(int), save_unlock_weapon_select(void), save_unlock_metal_mode(void);
extern Task *task_create(int, int, void (*)(void), char *);
extern void task_destroy(Task *, int);
extern void gallery_unlock_notice_task(void);

#define SUB ((Sub *)(g_work_ram->sub + 0x262000))

/* Hands out what a cleared mission unlocks; returns 1 when a picture was added. */
int mission_grant_rewards(Reward *m)
{
    int i, n, k;
    int sel = -1, set = -1, item = -1;
    SetList *list = g_mission_reward_sets;
    int added = 0;

    if (m->flags & 0x8000) {
        sel = -1;
        for (i = 0; i < list->count; i++) {
            if (gallery_is_category_open(&g_mission_save, i) == 0) {
                sel = i;
                break;
            }
        }
        if (sel >= 0)
            gallery_set_category_open(&g_mission_save, sel, 1);
    }
    if (m->flags & 63) {
        n = (m->flags & 63) - 1;
        if (mission_is_place_open(&g_mission_save, n) == 0) {
            set = n;
            mission_set_place_flag(&g_mission_save, n, 1);
        }
        k = 0;
        for (i = 0; i < n; i++)
            k += g_mission_place_table[i].count;
        for (i = 0; i < g_mission_place_table[n].count; i++, k++) {
            if (mission_is_unlocked(&g_mission_save, k) == 0) {
                mission_set_unlock_flag(&g_mission_save, k, 1);
                item = n;
                break;
            }
        }
    }
    if (m->flags & 0x4000) {
        n = g_mission_save.stage_rewards++;
        if ((unsigned)n < 9 && save_is_stage_unlocked(g_mission_reward_stage_ids[n]) == 0) {
            SUB->kind = 1;
            SUB->no = g_mission_reward_stage_ids[n];
            save_unlock_stage(g_mission_reward_stage_ids[n]);
            added = 1;
        }
    }
    if (m->flags & 0x2000) {
        n = g_mission_save.theater_rewards++;
        if (n == 0) {
            if (save_is_extra_mode_unlocked(11) == 0) {
                SUB->kind = 5;
                SUB->no = 0;
                save_unlock_extra_mode(11);
                added = 1;
            }
        } else if ((unsigned)n < 15) {
            SUB->kind = 4, SUB->no = g_mission_reward_theater_ids[n];
            added = 1;
        }
    }
    if (m->flags & 0x800) {
        n = g_mission_save.extra_rewards++;
        switch (n) {
        case 0:
            if (save_is_extra_mode_unlocked(13) == 0) {
                SUB->kind = 5; SUB->no = 2; save_unlock_extra_mode(13); added = 1;
            }
            break;
        case 1:
            if (save_has_extra_costume(13) == 0) {
                SUB->kind = 2; SUB->no = 13; save_unlock_extra_costume(13); added = 1;
            }
            break;
        case 2:
            if (save_has_extra_costume(6) == 0) {
                SUB->kind = 2; SUB->no = 6; save_unlock_extra_costume(6); added = 1;
            }
            break;
        case 3:
            if (save_has_extra_costume(4) == 0) {
                SUB->kind = 2; SUB->no = 4; save_unlock_extra_costume(4); added = 1;
            }
            break;
        case 4:
            if (save_has_extra_costume(5) == 0) {
                SUB->kind = 2; SUB->no = 5; save_unlock_extra_costume(5); added = 1;
            }
            break;
        case 5:
            if (save_is_extra_mode_unlocked(5) == 0) {
                SUB->kind = 5; SUB->no = 1; save_unlock_extra_mode(5); added = 1;
            }
            break;
        case 6:
            if (save_is_extra_mode_unlocked(15) == 0) {
                SUB->kind = 5; SUB->no = 3; save_unlock_extra_mode(15); added = 1;
            }
            break;
        case 7:
            if (save_is_weapon_select_unlocked() == 0) {
                SUB->kind = 5; SUB->no = 4; save_unlock_weapon_select(); added = 1;
            }
            break;
        case 8:
            if (save_is_metal_mode_unlocked() == 0) {
                SUB->kind = 5; SUB->no = 5; save_unlock_metal_mode(); added = 1;
            }
            break;
        }
    }
    if (sel >= 0 || item >= 0 || set >= 0) {
        Task *t;
        g_task_current = g_mode_work.task;
        t = task_create(8, 1, gallery_unlock_notice_task, k_task_name_gallery_unlock_notice);
        if (t) {
            t->card = sel;
            t->stage = set;
            t->mission = item;
        }
    }
    return added;
}

void gallery_screen_dimmer_task(void)
{
    Dim *d;
    Box q;
    int n;
    unsigned color;
    d = &g_task_current->dim;
    if (g_mode_work.mode == 5 || g_match_pads[0]->held != 0) {
        d->time = 0;
        if (d->level > 0) d->level = -d->level;
        else if (d->level < 0) d->level++;
    } else if (d->time++ >= 18000) {
        if (++d->level > 64) d->level = 64;
        d->time--;
    } else if (d->level < 0) d->level++;
    if (d->level != 0) {
        n = d->level > 0 ? d->level : -d->level;
        q.x = 0.0f; q.y = 0.0f; q.w = 640.0f; q.h = 480.0f; q.z = 100.0f + g_menu_window_depth; color = n * 160 / 64 << 24;
        render_fill_box(&q, color, 2);
    }
}

void gallery_blackout_task(void)
{
    Box q;
    register unsigned a;

    if (g_mode_work.mode != 5) {
        task_destroy(g_task_current, 0);
        return;
    }
    {
        int t = g_task_current->time++;
        a = t * 255 / 48;
    }
    if (a > 255) a = 255;
    if (a != 0) {
        q.x = 0.0f; q.y = 0.0f; q.w = 640.0f; q.h = 480.0f; q.z = 100.0f + g_menu_window_depth;
        render_fill_box(&q, a << 24, 2);
    }
}
