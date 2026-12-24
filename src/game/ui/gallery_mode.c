/* @unit 8c051e40-8c053480 @fill NOP -round=zero -speed */
/* Art gallery: the mode itself, the cards the player owns, and drawing lists and thumbnails. */
#include "game/sc_ui_defs.h"

#define TAG_LENGTH 8
#define STATE_WORDS 304
#define SAVE_WORDS 936
#define CARD_COUNT 465
#define CATEGORY_COUNT 17
#define ALL_CARDS 0x152 /* owned cards that open everything */
#define MISSION_COUNT 200
#define FLAG_BIT_MASK 31 /* bit number inside a flag word */
#define LIST_END 255
#define THUMBNAIL_WIDTH 64.0f
#define THUMBNAIL_HEIGHT 48.0f
#define MAX_POINTS_SHOWN 999999
#define DIM_WAIT_FRAMES 18000 /* five minutes */
#define DIM_LEVEL_MAX 64
#define DIM_ALPHA 160
#define BLACKOUT_FRAMES 48
#define REWARD_NUMBER 63 /* the lower bits of a reward number the unlocked item */

#define PICTURE_START -1 /* state->want: the loaded file is opened, then decoded a part per frame */
#define PICTURE_DECODE -2

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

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
typedef struct {
    short id[4];
} Item;
typedef struct {
    short count;
    char locked, hidden;
    char unk_04[4];
    char names[4][64];
    Item *items[1];
} Set;
typedef struct {
    int count;
    int unk_04, unk_08;
    Set *sets[1];
} SetList;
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
typedef struct {
    int error, w, h;
    char unk_0C[8];
    int cols, rows;
} Image;
typedef struct {
    char unk_00[16];
    short count;
    short unk_12;
} Group;
typedef struct {
    char unk_00000[0xd8210];
    int held, pressed, repeat, unk_D821C, unk_D8220, kind, no;
} Sub;
typedef struct {
    short unk_00, flags;
} Reward;
typedef struct {
    unsigned short held, pressed;
} Pad;
typedef struct {
    int time, level;
} Dim;
typedef struct Task_ {
    char unk_00[56];
    int time;
    int unk_3C;
    Dim dim;
    char unk_48[60];
    int card, stage, mission;
} Task;
typedef struct {
    char unk_00[12];
    struct Pd {
        unsigned short held, pressed, c, d;
    } * pad;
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
typedef struct {
    char pad_00[8];
    unsigned format;
    char pad_0C[16];
    unsigned addr;
    char pad_20[32];
} Tex;
typedef struct {
    float x, y, w, h, z;
} Box;
typedef struct {
    int c[4];
} Quad;
typedef struct {
    int tex[64];
} IconTable;
typedef union {
    unsigned l;
    unsigned char b[4];
} Color;

extern Work *g_work_ram;
extern State g_mode_work;
extern int g_system_language;
extern char k_fmt_card_thumbnail_unknown[], k_fmt_category_with_count[],
    k_fmt_category_two_lines_with_count[], k_fmt_category[], k_fmt_category_two_lines[];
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
    State *state = &g_mode_work;

    if (strncmp(state->tag, k_str_gallery_from_mission_tag, TAG_LENGTH) == 0) {
        again = 1;
        keep = state->unk_10;
    } else {
        again = 0;
        keep = 0;
    }
    memory_clear_words(state, STATE_WORDS);
    strncpy(state->tag, k_str_gallery_exit_tag, TAG_LENGTH);
    mission_save_init(&g_mission_save);
    if (0)
        again = keep; /* SHC regalloc barrier */
    state->mode = 0;
    state->time = 0;
    state->count = 0;
    state->album = ((int)g_work_ram + SC_ALIGN_32) & ~SC_ALIGN_32;
    state->unk_10 = keep;
    state->from_mission = again;
    state->picture = -1;
    g_menu_help_hidden = 1;
    g_work_ram->spawn_arrows = 1;
    mode_change(SC_MODE_GALLERY);
    fighter_invalidate_loaded_files(g_fighters);
    fighter_invalidate_loaded_files(g_fighter_2p);
}

/* Runs one frame of the current mode, then goes on unpacking the wanted picture. */
void gallery_mode_update(void)
{
    State *state;
    int buffer;
    int mode;
    int want;
    int zero;
    Pads *source;
    Work *w;
    int offset;
    w = g_work_ram;
    offset = 0x262000;
    source = &g_match;
    zero = 0;
    ((Sub *)(offset + (int)w->sub))->held = source->pad->held;
    ((Sub *)(offset + (int)g_work_ram->sub))->pressed = source->pad->pressed;
    ((Sub *)(offset + (int)g_work_ram->sub))->repeat = source->pad->d;
    state = &g_mode_work;
    mode = state->mode;
    while (0)
        *(int *)state = (int)source; /* SHC regalloc barrier */
    (*g_gallery_state_table[mode])();
    if (mode != state->mode) {
        state->time = zero;
        state->count = zero;
        state->tick = zero;
    } else
        state->time++;
    buffer = state->buf;
    want = state->want;
    if (want > 0) {
        if (state->loaded != want) {
            int load_end = gallery_request_picture_load(want, buffer, &state->size);
            state->pixels = ((load_end + SC_ALIGN_32) & ~SC_ALIGN_32) + state->buf;
            state->loaded = want;
            state->want = PICTURE_START;
        } else
            state->want = zero;
        state->picture = want;
    } else if ((want < 0) && (state->size != 0)) {
        switch (want) {
        case PICTURE_START: {
            Image image;
            jpeg_open(buffer, state->pixels - buffer, &image);
            if (image.error == 0) {
                state->width = image.w;
                state->height = image.h;
                state->cols = image.cols;
                state->rows = image.rows;
                state->done = zero;
                state->total = state->cols * state->rows;
                state->want = PICTURE_DECODE;
            } else {
                unsigned short *header = (unsigned short *)state->buf;
                state->width = header[6];
                state->height = header[7];
                state->pixels = (int)(header + 8);
                while (0)
                    state = (State *)header; /* SHC regalloc barrier */
                state->want = zero;
            }
            state->hurry = zero;
            break;
        }

        case PICTURE_DECODE: {
            int step;
            int end;
            int y;
            int x;
            int i;
            i = state->done;
            end = i + 26;
            if ((state->hurry != 0) || (end > state->total))
                end = state->total;
            y = i / state->cols;
            x = i - (y * state->cols);
            step = state->width / 2;
            y *= step;
            for (; i < end; i++) {
                int pixels = state->pixels;
                pixels += ((x * 8) + (y * 16)) * 4;
                jpeg_decode_next_macroblock(pixels);
                if ((++x) >= state->cols) {
                    y += step;
                    x = zero;
                }
            }

            state->done = i;
            if (i >= state->total) {
                state->want = zero;
                state->hurry = zero;
            }
            break;
        }
        }
    }
    if (state->task)
        task_run_all();
}

int gallery_is_set_15_open(void)
{
    return gallery_is_category_open(&g_mission_save, 15) != 0;
}

int mission_count_final_clears(void)
{
    int i, total, count;

    count = 0;
    total = 0;
    i = 0;
    while (1) {
        if (g_mission_place_table[i].count < 0)
            break;
        total += g_mission_place_table[i].count;
        i++;
    }
    count = 0;
    if (g_mission_save.clears[total - 2] > 0)
        count++;
    if (g_mission_save.clears[total - 1] > 0)
        count++;
    return count;
}

int mission_any_cleared(void)
{
    int i, total, cleared, mission;

    total = 0;
    i = 0;
    while (1) {
        if (g_mission_place_table[i].count < 0)
            break;
        total += g_mission_place_table[i].count;
        i++;
    }
    cleared = 0;
    for (i = 0; i < total; i++) {
        if (g_mission_save.clears[mission = i] > 0) {
            cleared = 1;
            break;
        }
    }
    return cleared;
}

int mission_all_cleared(void)
{
    int i, total, bad, mission;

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
        if (g_mission_save.clears[mission = i] == 0) {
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
    return g_mission_save.owned >= ALL_CARDS;
}

int gallery_check_always_true(void)
{
    return 1;
}

int gallery_get_reward_flag(int flag)
{
    return g_mission_save.reward_flags & (1 << flag);
}

int theater_is_demo_unlocked(int id)
{
    int i;

    switch (id) {
    case SC_CHAR_MITSURUGI:
    case SC_CHAR_MAXI:
    case SC_CHAR_IVY:
    case SC_CHAR_KILIK:
    case SC_CHAR_XIANGHUA:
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
void mission_save_init(Save *save)
{
    int i;
    int j;
    unsigned char *first;
    unsigned short *card_id;
    if (strncmp(save->magic, k_str_mission_save_magic, 4) == 0)
        return;
    memory_clear_words(save, SAVE_WORDS);
    save->magic[0] = 'C';
    save->magic[1] = 'G';
    save->magic[2] = 'M';
    save->magic[3] = 'S';
    for (first = k_save_initial_gallery_categories, i = 0; i < 1; i++)
        gallery_set_category_open(save, *first++, 1);
    for (card_id = k_save_initial_art_cards, i = 0; (unsigned)i < 57; i += 3) {
        gallery_set_card_owned(save, *card_id++, 1);
        gallery_set_card_owned(save, *card_id++, 1);
        gallery_set_card_owned(save, *card_id++, 1);
    }
    for (i = 0;; i++) {
        if (k_save_initial_mission_places[i] == LIST_END)
            break;
        mission_set_place_flag(save, k_save_initial_mission_places[i], 1);
    }
    for (i = 0;; i++) {
        if (k_save_initial_missions[i] == LIST_END)
            break;
        mission_set_unlock_flag(save, k_save_initial_missions[i], 1);
    }
    for (i = 0; i < MISSION_COUNT; i++) {
        g_mission_save.plays[i] = 0;
        g_mission_save.clears[i] = 0;
    }
    save->page = k_save_initial_mission_position[0];
    save->x = k_save_initial_mission_position[1];
    save->y = k_save_initial_mission_position[2];
}

/* Adds or removes an item, keeping the number owned up to date. */
void gallery_set_card_owned(Save *save, int card, int on)
{
    int word_index, had;

    card--;
    if (card >= 0 && card < CARD_COUNT) {
        word_index = card >> 5;
        card = 1 << (card & FLAG_BIT_MASK);
        had = save->items[word_index] & card;
        if (on) {
            save->items[word_index] |= card;
            if (!had)
                save->owned++;
        } else {
            save->items[word_index] &= ~card;
            if (had)
                save->owned--;
        }
    }
}

int gallery_is_card_owned(Save *save, int card)
{
    int word_index;

    card--;
    if (card >= 0 && card < CARD_COUNT) {
        word_index = card >> 5;
        card = 1 << (card & FLAG_BIT_MASK);
        word_index = save->items[word_index] & card;
    } else
        word_index = 0;
    return word_index != 0;
}

void gallery_set_category_open(Save *save, int category, int on)
{
    int word_index;

    if (category >= 0 && category < CATEGORY_COUNT) {
        word_index = category >> 5;
        category = 1 << (category & FLAG_BIT_MASK);
        if (on)
            save->chars[word_index] |= category;
        else
            save->chars[word_index] &= ~category;
    }
}

int gallery_is_category_open(Save *save, int category)
{
    int word_index;

    if (category >= 0 && category < CATEGORY_COUNT) {
        word_index = category >> 5;
        category = 1 << (category & FLAG_BIT_MASK);
        word_index = save->chars[word_index] & category;
    } else
        word_index = 0;
    return word_index != 0;
}

/* Counts the items of a set that are owned. */
int gallery_count_owned_in_set(Set *set)
{
    int left, total = 0;
    Item **next_item = set->items;
    for (left = set->count; left > 0; left--) {
        Item *item = *next_item++;
        if (gallery_is_card_owned(&g_mission_save, item->id[0]))
            total++;
    }
    return total;
}

int gallery_request_picture_load(int picture, int buffer, int *done)
{
    int load_end;
    *done = 0;
    load_end = archive_read_file(8, picture, 0, buffer, 0, done);
    return load_end - buffer;
}

/* Draws an icon, scaled about its centre, or a placeholder when texture_index < 0. */
/* Draws an icon with the texture strip, or a placeholder box and text when there is none. */
void gallery_draw_card_thumbnail(int x, int y, int texture_index, unsigned level, float z,
                                 float scale)
{
    unsigned color = level << 16 | level << 8 | level | SC_COLOR_OPAQUE;

    if (texture_index < 0) {
        Box box;
        text_printf_centered((float)(x + 32), (float)(y + 7), k_fmt_card_thumbnail_unknown, color,
                             z + 0.0001f);
        box.x = (float)x;
        box.y = (float)y;
        box.w = THUMBNAIL_WIDTH;
        box.h = THUMBNAIL_HEIGHT;
        box.z = z;
        render_fill_box(&box, SC_COLOR_BLACK, SC_LIST_OPAQUE);
    } else {
        unsigned *write_place = g_vertex_buffer_desc;
        Header *header;
        Sprite *sprite;
        float w, height;
        int left, top;
        Sprite *next;
        register unsigned end;

        QACR0 = QACR1 = *write_place >> 24;
        header = (Header *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
        header->pcw = SC_PCW_SPRITE_PAIR;
        header->isp = SC_ISP_SPRITE_GREATER;
        if (scale == 1.0f)
            header->tsp = 0x949180db;
        else
            header->tsp = 0x9491a0db;
        header->tcw = (g_texture_table[g_gallery_card_texture_ids.tex[texture_index]].addr >> 3 &
                       SC_TCW_ADDRESS) |
                      g_texture_table[g_gallery_card_texture_ids.tex[texture_index]].format;
        header->color = color;
        header->offset = 0;
        prefetch(header);
        sprite = (Sprite *)(header + 1);
        left = (int)((float)(x + 32) - scale * (THUMBNAIL_WIDTH / 2.0f));
        {
            int center_y = y + 24;
            top = (int)((float)center_y - scale * (THUMBNAIL_HEIGHT / 2.0f));
        }
        w = scale * THUMBNAIL_WIDTH;
        height = scale * THUMBNAIL_HEIGHT;
        sprite->pcw = SC_TA_VERTEX_END;
        sprite->z0 = sprite->z1 = sprite->z2 = z;
        sprite->x0 = (float)left;
        sprite->y0 = (float)top;
        sprite->x1 = (float)left + w;
        sprite->y1 = (float)top;
        sprite->x2 = (float)left + w;
        sprite->y2 = (float)top + height;
        sprite->x3 = (float)left;
        sprite->y3 = (float)top + height;
        sprite->uv0 = 0;
        sprite->uv1 = 0x3f800000;
        sprite->uv2 = render_pack_uv16(1.0f, 0.75f);
        prefetch(sprite);
        prefetch((char *)sprite + SC_CACHE_LINE);
        next = sprite + 1;
        end = QUEUE_AREA;
        end &= *write_place;
        end |= (unsigned)next & QUEUE_OFFSET;
        *write_place = end;
    }
}

/* Formats up to five lines of the set list, starting at line first. */
int gallery_format_category_list(SetList *list, int first, int line)
{
    char buffer[128];
    int row = line;
    int total = 0;
    int rows;
    int i;
    char *name;
    Set **next_set = list->sets;
    int skip = -first;
    char *dash;
    g_work_ram->shown[0] = -1;
    rows = 0;
    for (i = 0; i < list->count; i++, next_set++) {
        if (gallery_is_category_open(&g_mission_save, i)) {
            total += (*next_set)->count;
            rows++;
            if (skip < 0 || skip >= 5) {
                skip++;
                continue;
            }
            g_work_ram->shown[skip] = i;
            g_work_ram->shown[skip + 1] = -1;
            if ((*next_set)->locked == 0 && (*next_set)->hidden == 0) {
                dash = strchr(name = (*next_set)->names[g_system_language - 1], '-');
                if (dash == 0) {
                    sprintf(buffer, k_fmt_category_with_count,
                            (*next_set)->names[g_system_language - 1],
                            gallery_count_owned_in_set(*next_set), (*next_set)->count);
                } else {
                    *dash = 0;
                    sprintf(buffer, k_fmt_category_two_lines_with_count, name, dash + 2,
                            gallery_count_owned_in_set(*next_set), (*next_set)->count);
                    *dash = '-';
                }
            } else {
                dash = strchr(name = (*next_set)->names[g_system_language - 1], '-');
                if (dash == 0) {
                    sprintf(buffer, k_fmt_category, (*next_set)->names[g_system_language - 1]);
                } else {
                    *dash = 0;
                    sprintf(buffer, k_fmt_category_two_lines, name, dash + 2);
                    *dash = '-';
                }
            }
            _builtin_strcpy(g_work_ram->lines[row], buffer);
            row++;
            skip++;
        }
    }
    g_mode_work.row_count = rows;
    g_mode_work.card_total = total;
    return row - line;
}

/* Draws a bevelled box whose face is a quarter as bright as the outline. */
void menu_draw_bevel_box(float x, float y, float width, float height, float z, unsigned color)
{
    unsigned colors[9];
    Quad quad;
    Color dark;
    Box box;
    quad = k_bevel_box_round_corners;
    dark.l = color;
    colors[8] = color;
    dark.b[2] >>= 2;
    dark.b[1] >>= 2;
    dark.b[0] >>= 2;
    colors[4] = colors[5] = colors[6] = colors[7] = dark.l;
    colors[1] = SC_COLOR_LIGHT_GREY;
    colors[3] = SC_COLOR_GREY;
    colors[0] = colors[2] = 0xff808080;
    box.x = x;
    box.y = y;
    box.w = width;
    box.h = height;
    box.z = z;
    menu_draw_gradient_box(&box, 8.0f, colors, &quad);
}

extern int g_gallery_points;
extern char k_fmt_gallery_points[], k_fmt_card_count_template[];
extern short g_scroll_plane;
extern int text_printf(char *fmt, ...);
extern void texture_set_page(int n);
extern void scroll_load_texture(int a, int b, int c, int d, int e);

void gallery_draw_points(void)
{
    int points = g_gallery_points;

    if (points > MAX_POINTS_SHOWN)
        points = MAX_POINTS_SHOWN;
    text_printf(k_fmt_gallery_points, SC_COLOR_WHITE, 600.0, points);
}

void gallery_draw_card_count(int owned, int total, int digits)
{
    char buffer[256];

    sprintf(buffer, k_fmt_card_count_template, digits, digits);
    text_printf(buffer, SC_COLOR_WHITE, 600.0, owned, total);
}

void gallery_upload_current_picture(void)
{
    texture_set_page(0);
    g_scroll_plane = g_mode_work.picture_tile;
    scroll_load_texture(g_mode_work.width, g_mode_work.height, SC_TEXTURE_YUV, 0,
                        g_mode_work.pixels);
}

extern SetList *g_mission_reward_sets;
extern unsigned char g_mission_reward_stage_ids[];
extern Task *g_task_current;
extern Pad *g_match_pads[];
extern float g_menu_window_depth;
extern char k_task_name_gallery_unlock_notice[];
extern int mission_is_place_open(Save *, int);
extern int save_is_stage_unlocked(int), save_is_extra_mode_unlocked(int),
    save_has_extra_costume(int), save_is_weapon_select_unlocked(void),
    save_is_metal_mode_unlocked(void);
extern void save_unlock_stage(int), save_unlock_extra_mode(int), save_unlock_extra_costume(int),
    save_unlock_weapon_select(void), save_unlock_metal_mode(void);
extern Task *task_create(int, int, void (*)(void), char *);
extern void task_destroy(Task *, int);
extern void gallery_unlock_notice_task(void);

#define SUB ((Sub *)(g_work_ram->sub + 0x262000))

/* Hands out what a cleared mission unlocks; returns 1 when a picture was added. */
int mission_grant_rewards(Reward *reward)
{
    int i, place_index, k;
    int sel = -1, set = -1, item = -1;
    SetList *list = g_mission_reward_sets;
    int added = 0;

    if (reward->flags & 0x8000) {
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
    if (reward->flags & REWARD_NUMBER) {
        place_index = (reward->flags & REWARD_NUMBER) - 1;
        if (mission_is_place_open(&g_mission_save, place_index) == 0) {
            set = place_index;
            mission_set_place_flag(&g_mission_save, place_index, 1);
        }
        k = 0;
        for (i = 0; i < place_index; i++)
            k += g_mission_place_table[i].count;
        for (i = 0; i < g_mission_place_table[place_index].count; i++, k++) {
            if (mission_is_unlocked(&g_mission_save, k) == 0) {
                mission_set_unlock_flag(&g_mission_save, k, 1);
                item = place_index;
                break;
            }
        }
    }
    if (reward->flags & 0x4000) {
        place_index = g_mission_save.stage_rewards++;
        if ((unsigned)place_index < 9 &&
            save_is_stage_unlocked(g_mission_reward_stage_ids[place_index]) == 0) {
            SUB->kind = SC_UNLOCK_STAGE;
            SUB->no = g_mission_reward_stage_ids[place_index];
            save_unlock_stage(g_mission_reward_stage_ids[place_index]);
            added = 1;
        }
    }
    if (reward->flags & 0x2000) {
        place_index = g_mission_save.theater_rewards++;
        if (place_index == 0) {
            if (save_is_extra_mode_unlocked(SC_RULE_EXHIBITION_THEATER) == 0) {
                SUB->kind = SC_UNLOCK_FEATURE;
                SUB->no = 0;
                save_unlock_extra_mode(SC_RULE_EXHIBITION_THEATER);
                added = 1;
            }
        } else if ((unsigned)place_index < 15) {
            SUB->kind = SC_UNLOCK_EXHIBITION, SUB->no = g_mission_reward_theater_ids[place_index];
            added = 1;
        }
    }
    if (reward->flags & 0x800) {
        place_index = g_mission_save.extra_rewards++;
        switch (place_index) {
        case 0:
            if (save_is_extra_mode_unlocked(SC_RULE_CHARACTER_PROFILES) == 0) {
                SUB->kind = SC_UNLOCK_FEATURE;
                SUB->no = SC_FEATURE_PROFILES;
                save_unlock_extra_mode(SC_RULE_CHARACTER_PROFILES);
                added = 1;
            }
            break;
        case 1:
            if (save_has_extra_costume(SC_CHAR_XIANGHUA) == 0) {
                SUB->kind = SC_UNLOCK_COSTUME;
                SUB->no = SC_CHAR_XIANGHUA;
                save_unlock_extra_costume(SC_CHAR_XIANGHUA);
                added = 1;
            }
            break;
        case 2:
            if (save_has_extra_costume(SC_CHAR_SOPHITIA) == 0) {
                SUB->kind = SC_UNLOCK_COSTUME;
                SUB->no = SC_CHAR_SOPHITIA;
                save_unlock_extra_costume(SC_CHAR_SOPHITIA);
                added = 1;
            }
            break;
        case 3:
            if (save_has_extra_costume(SC_CHAR_MAXI) == 0) {
                SUB->kind = SC_UNLOCK_COSTUME;
                SUB->no = SC_CHAR_MAXI;
                save_unlock_extra_costume(SC_CHAR_MAXI);
                added = 1;
            }
            break;
        case 4:
            if (save_has_extra_costume(SC_CHAR_VOLDO) == 0) {
                SUB->kind = SC_UNLOCK_COSTUME;
                SUB->no = SC_CHAR_VOLDO;
                save_unlock_extra_costume(SC_CHAR_VOLDO);
                added = 1;
            }
            break;
        case 5:
            if (save_is_extra_mode_unlocked(SC_RULE_EXTRA_SURVIVAL) == 0) {
                SUB->kind = SC_UNLOCK_FEATURE;
                SUB->no = SC_FEATURE_EXTRA_SURVIVAL;
                save_unlock_extra_mode(SC_RULE_EXTRA_SURVIVAL);
                added = 1;
            }
            break;
        case 6:
            if (save_is_extra_mode_unlocked(SC_RULE_OPENING_DIRECTION) == 0) {
                SUB->kind = SC_UNLOCK_FEATURE;
                SUB->no = SC_FEATURE_OPENING_DIRECTION;
                save_unlock_extra_mode(SC_RULE_OPENING_DIRECTION);
                added = 1;
            }
            break;
        case 7:
            if (save_is_weapon_select_unlocked() == 0) {
                SUB->kind = SC_UNLOCK_FEATURE;
                SUB->no = SC_FEATURE_WEAPON_SELECT;
                save_unlock_weapon_select();
                added = 1;
            }
            break;
        case 8:
            if (save_is_metal_mode_unlocked() == 0) {
                SUB->kind = SC_UNLOCK_FEATURE;
                SUB->no = SC_FEATURE_METAL_MODE;
                save_unlock_metal_mode();
                added = 1;
            }
            break;
        }
    }
    if (sel >= 0 || item >= 0 || set >= 0) {
        Task *task;
        g_task_current = g_mode_work.task;
        task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, gallery_unlock_notice_task,
                           k_task_name_gallery_unlock_notice);
        if (task) {
            task->card = sel;
            task->stage = set;
            task->mission = item;
        }
    }
    return added;
}

void gallery_screen_dimmer_task(void)
{
    Dim *dim;
    Box box;
    int level;
    unsigned color;
    dim = &g_task_current->dim;
    if (g_mode_work.mode == 5 || g_match_pads[0]->held != 0) {
        dim->time = 0;
        if (dim->level > 0)
            dim->level = -dim->level;
        else if (dim->level < 0)
            dim->level++;
    } else if (dim->time++ >= DIM_WAIT_FRAMES) {
        if (++dim->level > DIM_LEVEL_MAX)
            dim->level = DIM_LEVEL_MAX;
        dim->time--;
    } else if (dim->level < 0)
        dim->level++;
    if (dim->level != 0) {
        level = dim->level > 0 ? dim->level : -dim->level;
        box.x = 0.0f;
        box.y = 0.0f;
        box.w = SC_SCREEN_WIDTH_F;
        box.h = SC_SCREEN_HEIGHT_F;
        box.z = 100.0f + g_menu_window_depth;
        color = level * DIM_ALPHA / DIM_LEVEL_MAX << 24;
        render_fill_box(&box, color, SC_LIST_TRANSLUCENT);
    }
}

void gallery_blackout_task(void)
{
    Box box;
    register unsigned alpha;

    if (g_mode_work.mode != 5) {
        task_destroy(g_task_current, SC_TASK_END);
        return;
    }
    {
        int time = g_task_current->time++;
        alpha = time * 255 / BLACKOUT_FRAMES;
    }
    if (alpha > SC_COLOR_MAX)
        alpha = SC_COLOR_MAX;
    if (alpha != 0) {
        box.x = 0.0f;
        box.y = 0.0f;
        box.w = SC_SCREEN_WIDTH_F;
        box.h = SC_SCREEN_HEIGHT_F;
        box.z = 100.0f + g_menu_window_depth;
        render_fill_box(&box, alpha << 24, SC_LIST_TRANSLUCENT);
    }
}
