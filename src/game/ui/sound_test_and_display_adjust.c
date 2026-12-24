/* @unit 8c0b8fa0-8c0bd340 -round=zero -speed */
#include <machine.h>
#include <umachine.h>
#include <private.h>
#include "game/sc_ui_defs.h"

/* The sound test page. */
#define BUTTON_DEPTH (1.0f / 0.00058f)
#define BUTTON_WIDTH 64.0f
#define BUTTON_HEIGHT 20.0f
#define OUTLINE_COLOR 0xC0808000 /* dark yellow frames that pulse */
#define OUTLINE_COLOR_EXIT 0xC0F00000
#define HINT_TEXT_COLOR 0xFF7070E0
#define SPECTRUM_HUE 64
#define SPECTRUM_SATURATION 29
#define SPECTRUM_VALUE 192
#define SPECTRUM_BARS 8
#define MAX_TRACK_SUBMINUTE_FRAMES 3599 /* 3,599 frames, just under one minute */
#define FRAMES_PER_MINUTE 3600
#define MESSAGE_FADE_FRAMES 4
/* The controller popup. */
#define VIBRATION_FULL_POWER 50.0f /* power that gives full strength */
#define POPUP_TEXT_SCALE 1.1f
#define POPUP_LETTER_WIDTH 14
#define SELECTED_ROW_COLOR 0xffe0e000
#define NO_VIBRATION_ROW_COLOR 0xffe01040
#define DISABLED_ROW_COLOR 0xc080e0a0
#define POPUP_ARROW_COLOR 0xe0e00000

/* Five pages of the option menu that share one unit:
     1. sound test        sound_test_*
     2. display adjust    display_adjust_*, adjust_start
     3. drawing helpers   menu_message_*, menu_draw_*
     4. pad settings      pad_config_*, pad_is_arcade_stick
     5. vibration         vibration_*

   The statements under `if (0)` make no code: they only weigh on the register allocator of the
   SHC compiler.  KEEP is the usual form, a value read and written back. */
#define KEEP(temp, place) \
    temp = place;         \
    place = temp

#define TRACK_COUNT 30

/* Player.mode of the sound test. */
#define PLAY_ONE 0
#define PLAY_ONE_RANDOM 1
#define PLAY_ALL 2
#define PLAY_ALL_RANDOM 3
#define PLAY_RANDOM_BIT 1

/* Player.state of the sound test. */
#define TRACK_STOPPED 0
#define TRACK_PLAYING 1
#define TRACK_PAUSED 2

#define TRACK_TIME_LIMIT 359999 /* in frames */

/* Rows of the pad settings window; 1 to 6 are the buttons. */
#define ROW_TYPE 0
#define ROW_VIBRATION 7
#define ROW_CLOSE 8
#define ROW_COUNT 9

/* Setup.kind: the controller found in the port. */
#define PAD_NONE -1
#define PAD_STANDARD 0
#define PAD_ARCADE_STICK 1
#define PAD_FIXED 2 /* a keyboard: its keys cannot be changed */

#define LAYOUT_CUSTOM 3 /* Setup.mode: the player's own button layout */
#define LAYOUT_FIXED 4

extern void *memset(void *at, int value, unsigned int size);

typedef struct {
    char *shown;
    char *text;
    int fade;
    float x;
    float y;
    unsigned int color;
    int kind;
    int unk_1C;
    int align;
} Message;

typedef struct {
    int track;
    int open;
    char *title;
    char *subtitle;
} Track;

typedef struct {
    int state;
    int current;
    int loop;
    int mode;
    int count;
    int time;
    int name;
    int playing;
    int total;
} Player;

typedef struct {
    int unk_00;
    int size;
} Entry;
typedef struct {
    int v;
} One;
typedef struct {
    char unk_00[0x1C];
    unsigned short width, height;
    char texels[4];
} Picture;
typedef struct {
    char unk_00[64];
} Surface;
typedef struct {
    int index;
    int unk_04[4];
    int unit;
    int unk_18;
    int picked_unit;
    int unk_20[10];
    char *file[3];
    char *memory;
    char *wave;
    int ready;
    void *model[8];
    Message message[4];
    int loaded;
    char *samples;
} Work;
typedef struct {
    int flags;
    char unk_04[24];
} Unlock;

extern int g_sound_test_active;
extern Player g_sound_test_player;
extern Track g_sound_test_tracks[TRACK_COUNT];
extern Unlock g_option_page_flags[];
extern Work g_option_menu;
extern char *g_fft_work;
extern char *g_work_ram;
extern Surface g_human_page_textures[];
extern int bgm_get_name(int track);
extern void game_exit_if_requested(void);
extern void texture_set_human_page(unsigned int mode);
extern void texture_alloc_human_surface(Surface *surface, int width, int height, unsigned int type);
extern void lz_decompress(void *from, void *to);
extern void kmLoadTexture(Surface *surface, void *texels, int mipmap, int dither);
extern void fft_make_sine_table(int count, float *table);
extern void fft_make_bit_reversal(int count, int *table);
int sound_test_count_tracks(void);
void menu_message_init(Message *message, int kind, void *unused, char *text, float x, float y,
                       unsigned int color, int align);

extern int g_sound_test_track_stages[];
extern int stage_is_unlocked(int item);
extern int save_count_cleared_characters(void);
extern int save_is_extra_mode_unlocked(int item);
extern int gallery_is_set_15_open(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* ---- 1. Sound test ---- */

/* Work out which of the 30 entries are open; returns how many. */
int sound_test_count_tracks(void)
{
    register Track *entry;
    register int i;
    register int open;
    register int count;

    entry = g_sound_test_tracks;
    count = 0;
    for (i = 0; i < TRACK_COUNT; i++) {
        open = 0;
        if ((i >= 0 && i <= 11) || (i >= 20 && i <= 21))
            open = 1;
        else if (i >= 12 && i <= 18) {
            if (stage_is_unlocked(g_sound_test_track_stages[i - 12]))
                open = 1;
        } else if (i >= 23 && i <= 29) {
            if (save_count_cleared_characters())
                open = 1;
        } else if (i == 22) {
            if (save_is_extra_mode_unlocked(SC_RULE_OPENING_DIRECTION))
                open = 1;
        } else if (i == 19) {
            if (gallery_is_set_15_open())
                open = 1;
        }
        entry->open = open;
        if (open)
            count++;
        entry++;
    }
    return count;
}

/* Start the page: messages, the textures of the panel and the tables for the spectrum. */
void sound_test_open(void)
{
    register Surface *surface;
    int count;
    Message *message;
    register Entry *entry;
    register int i;
    register Work *loader;
    Work *work;
    char *samples;
    register char *data;
    Picture *picture;
    Player *player;

    g_sound_test_active = 1;
    player = &g_sound_test_player;
    player->state = 0;
    player->current = 0;
    player->playing = -1;
    player->total = sound_test_count_tracks();
    player->name = bgm_get_name(g_sound_test_tracks[player->current].track);
    work = &g_option_menu;
    g_option_page_flags[work->index].flags |= 8;
    message = work->message;
    menu_message_init(message, 4, work->wave, g_sound_test_tracks[player->current].title,
                      SC_SCREEN_CENTER_X, 260.0f, SC_COLOR_LIGHT_GREY, SC_ALIGN_CENTER);
    menu_message_init(message + 1, 5, work->wave, g_sound_test_tracks[player->current].subtitle,
                      SC_SCREEN_CENTER_X, 284.0f, SC_COLOR_LIGHT_GREY, SC_ALIGN_CENTER);
    loader = (Work *)+(int)work;
    loader->picked_unit = loader->unit;
    while (!loader->ready)
        game_exit_if_requested();
    if (!loader->loaded) {
        surface = g_human_page_textures;
        data = g_work_ram;
        entry = (Entry *)data;
        data += ABS(((One *)data)[2].v);
        entry += 2;
        data += ABS(entry->size);
        entry++;
        data += ABS(entry->size);
        entry++;
        data += ABS(entry->size);
        picture = (Picture *)loader->wave;
        entry++;
        texture_set_human_page(0);
        for (i = 0; i < 7; i++) {
            lz_decompress(data, picture);
            texture_alloc_human_surface(surface, picture->width, picture->height, 256);
            kmLoadTexture(surface, picture->texels, 0, 0);
            data += ABS(entry->size);
            entry++;
            surface++;
        }
        loader->loaded = 1;
    }
    count = 0x800;
    samples = loader->memory;
    loader->wave = samples + 0xC000;
    count = 0x800;
    memset(samples, 0, 0x8000);

    loader->samples = samples;
    fft_make_sine_table(count, (float *)(samples + 0x8000));
    fft_make_bit_reversal(count, (int *)(samples + 0xA000));
}

void sound_test_clear_waveform(void)
{
    memset(g_fft_work, 0, 0x8000);
}

typedef struct {
    unsigned short held, pressed, unk_04, repeat;
} Pad;
typedef struct {
    char unk_00[8];
    int value;
    char unk_0C[0x38];
} MenuItem;
typedef struct {
    unsigned int time : 32;
} Clock;
typedef struct {
    unsigned char number;
    char unk_01[19];
} Sprite;

extern Pad g_system_pad_merged;
extern MenuItem g_option_item_bgm_volume;
extern int g_sound_test_slide;
extern int g_system_blink_16;
extern Sprite g_sound_test_sprites[];
extern char *g_pad_button_icon_texts[][8];
extern char g_sound_test_unknown_name[], g_option_small_scale_style[],
    g_sound_test_track_playing_fmt[], g_sound_test_track_fmt[], g_sound_test_name_fmt[],
    g_sound_test_time_fmt[], g_button_x_glyph_text[], g_button_y_glyph_text[],
    g_button_a_glyph_text[], g_button_b_glyph_text[];
extern int rand(void);
extern int bgm_set_loop(int loop);
extern int bgm_is_playing(void);
extern void bgm_play(int track);
extern void bgm_toggle_pause(void);
extern void bgm_stop(void);
extern int option_item_step(MenuItem *item, int step);
extern void text_reset(void);
extern void text_printf(char *format, ...);
extern void text_printf_centered(float x, float y, char *format, ...);
extern void menu_draw_arrows(float x, float y, float z, float w, float h, float gap, int buttons,
                             int flags, unsigned int color);
extern void menu_draw_sprite(float x, float y, float z, float w, float h, Sprite *sprite);
int pad_is_arcade_stick(void);
void menu_message_draw(Message *message, void *unused, float z, float scale);
void menu_draw_pulse_outline(float x, float y, float z, float width, float height,
                             unsigned int value);
void sound_test_draw_spectrum(float *levels, float x, float y, float z, float width, float height);
void menu_draw_pulse_panel(float x, float y, float z, float width, float height,
                           unsigned int value);

/* Sound test: picks a track, plays, pauses or stops it, and draws the player page.
   The statements under `if (0)` make no code: they only weigh on the register allocator. */
int sound_test_update(void)
{
    int result;
    unsigned int shade;
    register Track *track;
    register int start;
    register int seconds;
    float z;
    int on;
    int index;
    register float x;
    register int loop;
    register int low;
    register Work *work;
    Pad *pad;
    register Message *title;
    float tall;
    int minutes;
    Sprite *button;
    register int number;
    register float depth;
    Player *player;
    register int track_choice;
    register int spare;
    register float y;
    register int high;
    register float top;
    register char **caption;
    register int playing;
    float at;
    float *left;
    int kind;
    Message *subtitle;
    int time;
    Sprite *sprites;
    float *data;
    register int step;
    register int pressed;
    float height;
    float *right;
    register MenuItem *option;
    register int state;
    register int turn;
    register int mode;
    int repeat;
    Track *first;
    int stop;
    int unused1;
    int unused2;
    int unused3;
    int limit;
    register int wrap;
    register int change;
    float *left_samples;
    register float *unused4;
    register int unused5;
    int hue;
    register int ink;
    Sprite *lead;
    float across;
    float down;
    Sprite *mark;
    register Sprite *sprite;
    float width;

    result = 0;
    work = &g_option_menu;
    title = (Message *)(128 + (int)work);
    player = &g_sound_test_player;
    pad = &g_system_pad_merged;
    pressed = pad->pressed;
    repeat = pad->repeat;

    /* X: repeat on or off.  Y: next way of playing. */
    if (pressed == SC_PAD_X) {
        loop = player->loop;
        loop ^= 1;
        if (player->mode < PLAY_ALL) {
            if (!bgm_set_loop(loop))
                player->loop = loop;
        } else {
            player->count = player->total - 1;
            player->loop = loop;
        }
    }
    if (pressed == SC_PAD_Y) {
        mode = player->mode + 1;
        low = 0;
        high = PLAY_ALL_RANDOM;
        if (mode < low)
            mode = high;
        else if (mode > high)
            mode = low;
        if (0) {
            stop++;
        } /* SHC regalloc barrier */
        player->mode = mode;
        if (mode >= PLAY_ALL) {
            player->count = player->total - 1;
            bgm_set_loop(0);
        } else
            bgm_set_loop(player->loop);
    }

    /* Left and right pick a track, unless the tracks are random. */
    subtitle = title + 1;
    if (!(player->mode & PLAY_RANDOM_BIT)) {
        if (repeat & SC_PAD_LEFT)
            step = -1;
        else if (repeat & SC_PAD_RIGHT)
            step = 1;
        else
            step = 0;
        if (step) {
            g_sound_test_slide = step * 8;
            wrap = player->current;
            change = step;
            low = 0;
            wrap += change;
            high = TRACK_COUNT - 1;
            if (0)
                g_sound_test_slide = change; /* SHC regalloc barrier */
            if (wrap < low)
                wrap = high;
            else if (wrap > high)
                wrap = low;
            first = &g_sound_test_tracks[wrap];
            if (0) {
                goto halt;
            } /* SHC regalloc barrier */
            player->current = wrap;
            if (first->open) {
                player->name = bgm_get_name(first->track);
                title->text = first->title;
                subtitle->text = first->subtitle;
            } else {
                player->name = (int)g_sound_test_unknown_name;
                title->text = subtitle->text = 0;
                if (0) {
                    g_sound_test_slide = (int)z;
                } /* SHC regalloc barrier */
            }
        }
    }

    /* The triggers set the volume. */
    if (repeat & SC_PAD_PAGE_LEFT)
        turn = -1;
    else if (repeat & SC_PAD_PAGE_RIGHT)
        turn = 1;
    else
        turn = 0;
    if (turn) {
        change = turn;
        option_item_step(&g_option_item_bgm_volume, change);
    }

    /* A plays or pauses, B stops; when a track ends, the ways to play all start the next. */
    state = player->state;
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (pressed & SC_PAD_A)
        start = 1;
    else
        start = 0;
    playing = bgm_is_playing();
    stop = pressed & SC_PAD_CANCEL;
    if (!playing) {
        if (state == TRACK_PAUSED) {
            if (start) {
                state--;
                if (player->current != player->playing)
                    goto play;
                bgm_toggle_pause();
            } else if (stop) {
                bgm_stop();
                if (0) {
                    button++;
                } /* SHC regalloc barrier */
                player->playing = -1;
                state = TRACK_STOPPED;
                if (0) {
                    subtitle++;
                    subtitle++;
                    subtitle++;
                } /* SHC regalloc barrier */
            }
        } else {
            if (state == TRACK_STOPPED && stop)
                result = -1;
            switch (player->mode) {
            case PLAY_ONE_RANDOM:
                if (!start)
                    goto halt;
                if (0) {
                    g_sound_test_slide = stop;
                } /* SHC regalloc barrier */
                track_choice = rand() % TRACK_COUNT;
                low = 0;
                high = TRACK_COUNT - 1;
                for (;;) {
                    if (track_choice < low)
                        track_choice = high;
                    else if (track_choice > high)
                        track_choice = low;
                    track = &g_sound_test_tracks[track_choice];
                    if (track->open)
                        break;
                    track_choice = rand() % TRACK_COUNT;
                }
                player->current = track_choice;
                player->name = bgm_get_name(track->track);
                title->text = track->title;
                subtitle->text = track->subtitle;
            case PLAY_ONE:
                if (start && state != TRACK_PLAYING) {
                play:
                    if (g_sound_test_tracks[player->current].open) {
                        Player *current_player = player;

                        state = TRACK_PLAYING;
                        bgm_play(g_sound_test_tracks[current_player->current].track);
                        bgm_set_loop(current_player->loop);
                        current_player->time = 0;
                        current_player->playing = current_player->current;
                        break;
                    }
                }
            halt:
                state = TRACK_STOPPED;
                player->playing = -1;
                break;
            case PLAY_ALL:
            case PLAY_ALL_RANDOM:
                if (start) {
                    state = TRACK_PLAYING;
                    if (!player->count)
                        player->count = player->total;
                }
                if (state == TRACK_PLAYING) {
                    if (!player->count) {
                        player->playing = -1;
                        state = TRACK_STOPPED;
                        break;
                    }
                    if (player->mode & PLAY_RANDOM_BIT)
                        track_choice = rand() % TRACK_COUNT;
                    else {
                    next:
                        if (!start)
                            track_choice = player->playing + 1;
                        else {
                            track_choice = player->current;
                            if (!g_sound_test_tracks[track_choice].open) {
                                state = TRACK_STOPPED;
                                if (0) {
                                    subtitle++;
                                    subtitle++;
                                    result++;
                                } /* SHC regalloc barrier */
                                break;
                            }
                        }
                    }
                    if (start) {
                        player->count = player->total;
                        player->time = 0;
                    }
                    low = 0;
                    high = TRACK_COUNT - 1;
                    for (;;) {
                        if (track_choice < low)
                            track_choice = high;
                        else if (track_choice > high)
                            track_choice = low;
                        track = &g_sound_test_tracks[track_choice];
                        if (track->open)
                            break;
                        if (player->mode & PLAY_RANDOM_BIT)
                            track_choice = rand() % TRACK_COUNT;
                        else
                            track_choice++;
                    }
                    {
                        Player *current_player = player;

                        current_player->current = track_choice;
                        current_player->name = bgm_get_name(track->track);
                        title->text = track->title;
                        subtitle->text = track->subtitle;
                        bgm_play(g_sound_test_tracks[current_player->current].track);
                        bgm_set_loop(0);
                        current_player->playing = current_player->current;
                        if (!current_player->loop)
                            player->count--;
                    }
                }
                break;
            }
            if (0) {
                on = high;
            } /* SHC regalloc barrier */
        }
    } else {
        if (start) {
            if (player->current != player->playing) {
                if (g_sound_test_tracks[player->current].open) {
                    if (player->mode >= PLAY_ALL)
                        goto next;
                    goto play;
                    if (0) {
                        spare = state;
                    } /* SHC regalloc barrier */
                }
            } else {
                bgm_toggle_pause();
                state = TRACK_PAUSED;
            }
        } else if (stop) {
            bgm_stop();
            state = TRACK_STOPPED;
            player->playing = -1;
        } else
            player->time++;
    }
    player->state = state;

    /* Draw the track, its time and the buttons. */
    caption = g_pad_button_icon_texts[pad_is_arcade_stick()];
    sprites = g_sound_test_sprites;
    text_reset();
    text_printf(g_option_small_scale_style, 1.0f);
    if (player->current == player->playing && g_system_blink_16)
        text_printf_centered(SC_SCREEN_CENTER_X, 228.0f, g_sound_test_track_playing_fmt, 6, 7,
                             player->current + 1, 6, 30);
    else
        text_printf_centered(SC_SCREEN_CENTER_X, 228.0f, g_sound_test_track_fmt, 6, 7,
                             player->current + 1, 6, 30);
    text_printf_centered(SC_SCREEN_CENTER_X, 244.0f, g_sound_test_name_fmt, 4, player->name);
    time = player->time;
    limit = TRACK_TIME_LIMIT;
    if (time > limit)
        player->time = +(time = MAX_TRACK_SUBMINUTE_FRAMES);
    minutes = time / FRAMES_PER_MINUTE;
    time -= minutes * FRAMES_PER_MINUTE;
    seconds = time / 60;
    time -= seconds * 60;
    time = time * 99 / 59;
    text_printf_centered(SC_SCREEN_CENTER_X, 320.0f, g_sound_test_time_fmt, 5, minutes, seconds,
                         time);
    menu_draw_pulse_panel(20.0f, 218.0f, 1.0f / 0.00062f, 600.0f, 172.0f, 0xA0806040);
    x = 150.0f;
    y = 364.0f;
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(hue, g_sound_test_slide);
    } /* SHC regalloc barrier */
    number = 140;
    on = !(player->mode & PLAY_RANDOM_BIT) && g_sound_test_slide < 0 ? 1 : 0;
    sprite = &sprites[on];
    if (0)
        number = on; /* SHC regalloc barrier */
    sprite->number = number++;
    menu_draw_sprite(70.0f, y, BUTTON_DEPTH, BUTTON_WIDTH, BUTTON_HEIGHT, sprite);
    sprite = &sprites[player->state];
    button = sprite;
    sprite->number = number++;
    top = 342.0f;
    at = 126.0f;
    text_printf_centered(at, top, g_button_a_glyph_text);
    menu_draw_sprite(at, y, BUTTON_DEPTH, BUTTON_WIDTH, BUTTON_HEIGHT, button);
    sprite = &sprites[player->state ? 0 : 1];
    button = sprite;
    sprite->number = number++;
    at = 174.0f;
    text_printf_centered(at, top, g_button_b_glyph_text);
    menu_draw_sprite(at, y, BUTTON_DEPTH, BUTTON_WIDTH, BUTTON_HEIGHT, button);
    on = !(player->mode & PLAY_RANDOM_BIT) && g_sound_test_slide > 0 ? 1 : 0;
    sprite = &sprites[on];
    if (0)
        number = on; /* SHC regalloc barrier */
    sprite->number = number++;
    menu_draw_sprite(230.0f, y, BUTTON_DEPTH, BUTTON_WIDTH, BUTTON_HEIGHT, sprite);
    if (!(player->mode & PLAY_RANDOM_BIT))
        menu_draw_arrows(x, 348.0f, 1.0f / 0.00056f, 152.0f, 16.0f, 16.0f, 0, 12, 0xE0E0E000);
    depth = 1.0f / 0.0006f;
    shade = OUTLINE_COLOR;
    menu_draw_pulse_outline(x, y, depth, 232.0f, 36.0f, shade);
    x = SC_SCREEN_CENTER_X;
    on = player->loop ? 1 : 0;
    lead = &sprites[on];
    if (0)
        number = on; /* SHC regalloc barrier */
    lead->number = number++;
    menu_draw_sprite(x, y, BUTTON_DEPTH, BUTTON_WIDTH, BUTTON_HEIGHT, lead);
    text_printf_centered(x, top, g_button_x_glyph_text);
    menu_draw_pulse_outline(x, y, depth, 96.0f, 36.0f, shade);
    x = 490.0f;
    on = player->mode >= PLAY_ALL;
    if (0) {
        stop++;
    } /* SHC regalloc barrier */
    sprite = &sprites[on];
    if (0)
        number = on; /* SHC regalloc barrier */
    sprite->number = number++;
    menu_draw_sprite(434.0f, y, BUTTON_DEPTH, BUTTON_WIDTH, BUTTON_HEIGHT, sprite);
    on = player->mode & PLAY_RANDOM_BIT ? 1 : 0;
    sprite = &sprites[on];
    if (0)
        number = on; /* SHC regalloc barrier */
    sprite->number = number;
    menu_draw_sprite(546.0f, y, BUTTON_DEPTH, BUTTON_WIDTH, BUTTON_HEIGHT, sprite);
    text_printf_centered(x, top, g_button_y_glyph_text);
    menu_draw_pulse_outline(x, y, depth, 232.0f, 36.0f, shade);

    /* The spectrum of the left and the right channel. */
    left = (float *)work->samples;
    right = left + 0x800;
    left_samples = left;
    if (0) {
        result++;
        result++;
        result++;
    } /* SHC regalloc barrier */
    if (0) {
        result++;
        result++;
        result++;
    } /* SHC regalloc barrier */
    if (0) {
        left++;
    } /* SHC regalloc barrier */
    width = 180.0f;
    z = 1.0f / 0.00064f;
    height = 104.0f;
    tall = 280.0f;
    if (0)
        g_sound_test_slide = (int)left; /* SHC regalloc barrier */
    sound_test_draw_spectrum(left_samples, 150.0f, tall, z, width, height);
    if (0) {
        sound_test_draw_spectrum(0, tall, tall, tall, z, height);
    } /* SHC regalloc barrier */
    sound_test_draw_spectrum(right, 490.0f, tall, z, width, height);
    if (0) {
        KEEP(ink, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(ink, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(ink, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(ink, g_sound_test_slide);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(ink, g_sound_test_slide);
    } /* SHC regalloc barrier */

    /* The volume, with arrows only where it can still move. */
    x = 530.0f;
    y = 128.0f;
    option = &g_option_item_bgm_volume;
    track_choice = option->value;
    if (track_choice == 0)
        kind = 1;
    else if (track_choice == 15)
        kind = 2;
    else
        kind = 3;
    menu_draw_arrows(x, y, 1.0f / 0.0005f, 32.0f, 16.0f, 16.0f, 0, kind << 2, 0xE0E00000);
    text_printf_centered(482.0f, 120.0f, caption[7]);
    text_printf_centered(578.0f, 120.0f, caption[6]);
    menu_message_draw(title, work->wave, 1.0f / 0.0005f, 1.0f);
    menu_message_draw(subtitle, work->wave, 1.0f / 0.0005f, 1.0f);
    if (g_sound_test_slide < 0)
        g_sound_test_slide++;
    if (g_sound_test_slide > 0)
        g_sound_test_slide--;
    if (result == -1) {
        g_sound_test_active = 0;
        g_option_page_flags[work->index].flags &= ~8;
    }

    if (0)
        result = *(int *)&button; /* SHC regalloc barrier */
    return result;
}

/* ---- 2. Display adjust, and the messages of all pages ---- */

typedef union {
    struct {
        unsigned char b, g, r, a;
    } c;
    unsigned int value;
} Color;

typedef struct {
    char unk_00[0x30];
    int (*start)(int); /* 0x30 */
    char unk_34[0x44 - 0x34];
} Mode;

typedef struct {
    int x, y;
} Adjust;

extern Mode g_display_adjust_position_items[2];
extern Adjust g_display_adjust;
extern void kmAdjustDisplayCenter(int x, int y);
extern float math_floor(float x);
extern float text_measure(char *format, ...);
extern char g_menu_message_style[], g_menu_message_fmt[];

int adjust_start(int unused);

/* Both position items call adjust_start when they change. */
void display_adjust_install(void)
{
    Mode *mode = g_display_adjust_position_items;
    int (*start)(int) = adjust_start;

    mode->start = start;
    mode++;
    mode->start = start;
    adjust_start(0);
}

/* At 8c0ba098, inside the range functions.txt gives display_adjust_install. */
int adjust_start(register int unused)
{
    register Adjust *adjust = &g_display_adjust;

    kmAdjustDisplayCenter(((One *)adjust)->v, ((One *)adjust)[1].v + 1);
    kmAdjustDisplayCenter(((One *)adjust)->v, ((One *)adjust)[1].v);
    return 0;
}

/* align: one of SC_ALIGN_*. */
void menu_message_init(Message *message, int kind, void *unused, char *text, float x, float y,
                       unsigned int color, int align)
{
    message->shown = message->text = text;
    message->fade = 0;
    message->x = x;
    message->y = y;
    message->color = color;
    message->kind = kind;
    message->align = align;
}

/* A changed text fades out over four frames, then the new one fades in. */
void menu_message_draw(Message *message, void *unused, float z, float scale)
{
    Color color;
    register Color *text_color;
    register int fade;
    float width;
    float length;
    register float dim;
    float x;

    color = *(Color *)&message->color;
    text_color = &color;
    if (!message->fade && message->shown != message->text) {
        message->fade = 1;
        message->shown = message->text;
    }
    fade = message->fade;
    if (fade > 0) {
        fade++;
        if (fade > MESSAGE_FADE_FRAMES) {
            message->shown = message->text;
            fade = -MESSAGE_FADE_FRAMES;
        }
    } else if (fade < 0)
        fade++;
    message->fade = fade;
    if (message->shown) {
        text_reset();
        text_printf(g_menu_message_style, 1, 7, scale);
        length = text_measure(message->shown);
        dim = 1.0f - (fade < 0 ? -fade : fade) / 4.0f;
        text_color->c.a *= dim;
        width = scale * length;
        switch (message->align) {
        case SC_ALIGN_LEFT:
            x = message->x;
            break;
        case SC_ALIGN_CENTER:
            width /= 2.0f;
        case SC_ALIGN_RIGHT:
        default:
            x = message->x - width;
            break;
        }
        text_printf(g_menu_message_fmt, text_color->value, math_floor(x), math_floor(message->y), z,
                    message->shown);
    }
}

typedef struct {
    char unk_0000[0x5C30];
    int character; /* 0x5C30 */
    char unk_5C34[0x7CB8 - 0x5C34];
    int round_wins;
    int rounds_to_win;
    char unk_7CC0[0x7CC8 - 0x7CC0];
    int win_streak;
    char win_icons[8]; /* 0x7CCC */
    char unk_7CD4[0x7D54 - 0x7CD4];
    float life;
    char unk_7D58[0x86DC - 0x7D58];
} Fighter;

typedef struct {
    char unk_00[0x74];
    int scene;
    char unk_78[0x92 - 0x78];
    short clock_seconds;
    char unk_94[0x138 - 0x94];
    short round_seconds;
} Match;

extern Fighter g_fighters[];
extern Match g_match;
extern int g_display_adjust_win_icons[][2];
extern float g_camera_pitch;
extern void hud_life_chips_setup(void);
extern void hud_life_chips_reset_all(void);

/* Fill in a sample fight, with every counter at its widest, to show the display. */
int display_adjust_open(void)
{
    register Fighter *player;
    register int i;
    char *icon;
    register int *source;

    hud_life_chips_setup();
    hud_life_chips_reset_all();
    player = g_fighters;
    g_match.scene = SC_SCENE_CHALLENGER_IN_REPLAY;
    g_match.clock_seconds = g_match.round_seconds;
    g_camera_pitch = -0.187744141f;
    for (i = 0; i < 2; i++, player++) {
        source = (int *)g_display_adjust_win_icons + i * 2;
        player->life = 240.0f;
        player->rounds_to_win = 9999;
        player->round_wins = 9999;
        player->win_streak = 99;
        for (icon = player->win_icons; icon < player->win_icons + 8;) {
            *icon = *source++;
            icon++;
            *icon = *source++;
            icon++;
        }
        if (i == 0)
            player->character = SC_CHAR_KILIK;
        else
            player->character = SC_CHAR_NIGHTMARE;
    }
    return 0;
}

typedef struct {
    float x, y, width, height;
} Area;
typedef struct {
    float x, y;
    int unk_08, unk_0C;
} Shift;

extern MenuItem g_display_adjust_shift_items[];
extern int g_system_settings_changed;
extern Area g_display_adjust_areas[4];
extern Shift g_system_hud_offsets[2];
extern char g_option_small_scale_style[], g_option_color_fmt[], g_default_setting_start_text[],
    g_display_adjust_exit_text[], g_button_y_glyph_text[], g_button_a_glyph_text[];
extern void sound_play_se(int kind, int number, int pitch, int player);
extern void option_reset_item(int id);
extern int option_item_can_step(MenuItem *item, int step);
extern void option_set_help_line(int line, int message, unsigned int color);
extern void hud_draw(void);
void menu_draw_pulse_outline(float x, float y, float z, float width, float height,
                             unsigned int value);
void menu_draw_pulse_panel(float x, float y, float z, float width, float height,
                           unsigned int value);
void menu_draw_dpad_arrows(float x, float y, float z, float size, int pressed);

/* The blocks under `if (0)` make no code: they only weigh on the register allocator. */

/* Y held moves the display of player 1, A that of player 2, neither the whole screen;
   Start puts the chosen one back. */
int display_adjust_update(void)
{
    register int i;
    register int pressed;
    register unsigned int color;
    register Area *area;
    register float width;
    register MenuItem *other;
    register Shift *shift;
    register int step;
    register Pad *pad;
    register int mode;
    register float y;
    register MenuItem *item;
    register int moved;
    register int held;
    register float x;
    float height;
    int repeat;

    item = g_display_adjust_shift_items;
    pad = &g_system_pad_merged;
    repeat = pad->repeat;
    held = pad->held;
    pressed = pad->pressed;
    if ((held & (SC_PAD_A | SC_PAD_Y)) == SC_PAD_Y)
        mode = 0;
    else if ((held & (SC_PAD_A | SC_PAD_Y)) == SC_PAD_A)
        mode = 1;
    else
        mode = 2;
    item += mode * 2;
    moved = 0;
    if (pressed & SC_PAD_START) {
        step = mode * 2 + 15;
        option_reset_item(step);
        option_reset_item(step + 1);
        sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_2P, 0, 0);
        g_system_settings_changed |= 1;
    } else {
        if (mode < 2 && (pressed & (SC_PAD_A | SC_PAD_Y)))
            sound_play_se(SC_SE_BANK_MENU, SC_SE_ENTER, 0, 0);
        if (repeat & SC_PAD_LEFT)
            step = -1;
        else if (repeat & SC_PAD_RIGHT)
            step = 1;
        else
            step = 0;
        if (step) {
            if (option_item_can_step(item, step)) {
                option_item_step(item, step);
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, SC_SE_VOICE_CURSOR_1P);
                if (step == 1)
                    moved = SC_PAD_RIGHT;
                else
                    moved = SC_PAD_LEFT;
            } else
                sound_play_se(SC_SE_BANK_MENU, SC_SE_REFUSED, 0, SC_SE_VOICE_CURSOR_1P);
            g_system_settings_changed |= 1;
        }
        if (repeat & SC_PAD_UP)
            step = -1;
        else if (repeat & SC_PAD_DOWN)
            step = 1;
        else
            step = 0;
        if (step) {
            other = item + 1;
            if (option_item_can_step(other, step)) {
                if (0) {
                    item->unk_00[0] = 0;
                } /* SHC regalloc barrier */
                option_item_step(other, step);
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0, SC_SE_VOICE_CURSOR_2P);
                if (step == 1)
                    moved |= SC_PAD_DOWN;
                else
                    moved |= SC_PAD_UP;
            } else
                sound_play_se(SC_SE_BANK_MENU, SC_SE_REFUSED, 0, SC_SE_VOICE_CURSOR_2P);
            g_system_settings_changed |= 1;
        }
    }
    text_reset();
    text_printf(g_option_small_scale_style, 1.0f);
    area = g_display_adjust_areas;
    shift = g_system_hud_offsets;
    for (i = 0; i < 4; i++) {
        x = area->x;
        y = area->y;
        if (i < 2) {
            x += shift->x;
            y += shift->y;
            shift++;
        }
        width = area->width;
        height = area->height;
        if (i == 3)
            color = OUTLINE_COLOR_EXIT;
        else
            color = OUTLINE_COLOR;
        menu_draw_pulse_outline(x, y, 0.01f * 1.2f, width, height, color);
        if (i == 0)
            text_printf_centered(x, y - 8.0f, g_button_y_glyph_text);
        else if (i == 1)
            text_printf_centered(x, y - 8.0f, g_button_a_glyph_text);
        if (i == mode) {
            color = 0xA0008080;
            menu_draw_pulse_panel(x - width / 2.0f, y - height / 2.0f, 0.01f * 1.1f, width, height,
                                  color);
            menu_draw_dpad_arrows(x, y, 1562.5f, 40.0f, moved);
        } else if (i != 3)
            menu_draw_arrows(x, y, 1562.5f, 40.0f, 8.0f, 16.0f, 0, 15, 0xE0E0E000);
        area++;
        if (0) {
            area++;
            area++;
            area++;
            area++;
            area++;
        } /* SHC regalloc barrier */
        if (0) {
            g_system_settings_changed = i;
        } /* SHC regalloc barrier */
    }
    text_printf(g_option_color_fmt, 7);
    text_printf_centered(SC_SCREEN_CENTER_X, 288.0f, g_default_setting_start_text, HINT_TEXT_COLOR);
    text_printf_centered(SC_SCREEN_CENTER_X, 308.0f, g_display_adjust_exit_text, HINT_TEXT_COLOR);
    option_set_help_line(0, mode + 59, SC_COLOR_WHITE);
    option_set_help_line(1, mode + 68, SC_COLOR_WHITE);
    hud_draw();
    return 0;
}

/* ---- 3. Drawing helpers ---- */

typedef struct {
    float x, y, z, w;
} Vec4;

extern int g_system_tick;
extern void render_line_gradient(Vec4 *a, Vec4 *b, unsigned int color_a, unsigned int color_b,
                                 unsigned int mode, int size);

/* The outline of a box, four units thick, pulsing with the frame counter. */
void menu_draw_pulse_outline(float x, float y, float z, float width, float height,
                             unsigned int value)
{
    register Color *tint;
    register float alpha;
    Vec4 *end;
    Color color;
    float bottom;
    Vec4 v[2];
    float half;
    float left;
    unsigned int flat;
    float level;
    float cosine;
    float sine;
    register float right;
    float four;
    Vec4 *start;
    float top;

    tint = &color;
    tint->value = value;
    alpha = tint->c.a;
    fsca(g_system_tick << 8, &sine, &cosine);
    level = sine < 0.0f ? -sine : sine;
    alpha *= level;
    tint->c.a = alpha;
    start = v;
    end = start + 1;
    width *= 0.5f;
    if (0) {
        y++;
    } /* SHC regalloc barrier */
    height *= 0.5f;
    left = x - width;
    four = 4.0f;
    start->z = end->z = z;
    start->w = end->w = 0.0f;
    start->x = left;
    top = -height + y;
    if (0) {
        top = z;
    } /* SHC regalloc barrier */
    x += width;
    right = x - four;
    start->y = top;
    end->x = right;
    end->y = top;
    render_line_gradient(start, end, flat, flat = tint->value, SC_BLEND_ALPHA, 4);
    start->y = bottom = y + height - four;
    end->y = bottom;
    render_line_gradient(start, end, flat, flat = tint->value, SC_BLEND_ALPHA, 4);
    start->x = left;
    start->y = top;
    end->x = left;
    end->y = bottom;
    render_line_gradient(start, end, flat, flat = tint->value, SC_BLEND_ALPHA, 4);
    start->x = right;
    end->x = right;
    render_line_gradient(start, end, flat, flat = tint->value, SC_BLEND_ALPHA, 4);
    if (0) {
        start->x = four;
        start->x = top;
        start->x = right;
        start->x = right;
    } /* SHC regalloc barrier */
}

typedef struct {
    float x, y, width, height, z;
} Box;

typedef struct {
    int unk_00[4];
} Corners;

extern unsigned int g_effect_hsv_color; /* the colour render_set_color_from_hsv made */
extern Corners g_panel_corner_flags;
extern float log10f(float value);
extern void render_set_color_from_hsv(int hue, int saturation, int value);
extern void render_gradient_box(Box *box, unsigned int *colors, int kind, unsigned int mode);
extern void menu_draw_gradient_box(Box *box, float radius, unsigned int *colors, Corners *corners);

/* Eight bars of a spectrum, one per octave of levels. */
void sound_test_draw_spectrum(float *levels, float x, float y, register float z, float width,
                              float height)
{
    float inner;
    register float bar;
    register float step;
    register unsigned int *shade;
    register Box *at;
    Box box;
    register int band;
    register float v;
    register int i;
    register unsigned int colors[4];
    register float level;

    at = &box;
    step = width / 8.0f;
    band = SPECTRUM_BARS;
    shade = colors;
    x -= width / 2.0f;
    y += height / 2.0f;
    at->z = z;
    render_set_color_from_hsv(SPECTRUM_HUE, SPECTRUM_SATURATION, SPECTRUM_VALUE);
    shade[2] = shade[3] = g_effect_hsv_color | 0xC0000000;
    inner = step - 4.0f;
    for (i = 0; i < SPECTRUM_BARS; i++) {
        level = levels[band];
        level = level < 0.0f ? -level : level;
        if (level < 1.0f)
            level = 0.0f;
        v = 20.0f * log10f(level) / 80.0f;
        if (v > 1.0f)
            v = 1.0f;
        bar = v * height;
        at->x = x + 2.0f;
        at->y = y - bar;
        at->width = inner;
        at->height = bar;
        render_set_color_from_hsv((int)(64.0f - v * 64.0f), SPECTRUM_SATURATION, SPECTRUM_VALUE);
        shade[0] = shade[1] = g_effect_hsv_color | 0xC0000000;
        render_gradient_box(at, shade, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
        x += step;
        band *= 2;
    }
}

/* A rounded panel that pulses with the frame counter. */
void menu_draw_pulse_panel(float x, float y, float z, float width, float height, unsigned int value)
{
    Color color;
    register Color colors[9];
    float sine;
    float cosine;
    float green;
    float red;
    register float level;
    Box box;
    register Color *tint;
    Box *at;
    Color *shade = colors;
    float blue;

    tint = &color;
    tint->value = value;
    red = tint->c.r;
    green = tint->c.g;
    blue = tint->c.b;
    fsca(g_system_tick << 8, &sine, &cosine);
    level = sine < 0.0f ? -sine : sine;
    red *= level;
    green *= level;
    blue *= level;
    tint->c.r = red;
    tint->c.g = green;
    tint->c.b = blue;
    shade[8].value = tint->value;
    red *= 0.25f;
    green *= 0.25f;
    if (0)
        red = red; /* SHC regalloc barrier */
    blue *= 0.25f;
    tint->c.r = red;
    tint->c.g = green;
    tint->c.b = blue;
    shade[4] = shade[5] = shade[6] = shade[7] = *tint;
    shade[1].value = SC_COLOR_LIGHT_GREY;
    shade[3].value = SC_COLOR_GREY;
    shade[0].value = shade[2].value = 0xFF808080;
    at = &box;
    at->x = x;
    at->y = y;
    at->z = z;
    at->width = width;
    at->height = height;
    menu_draw_gradient_box(at, 8.0f, (unsigned int *)shade, &g_panel_corner_flags);
}

extern void render_fill_polygon(int kind, Vec4 *place, Color *color, int count, unsigned int mode);

#define TEN(x) \
    x;         \
    x;         \
    x;         \
    x;         \
    x;         \
    x;         \
    x;         \
    x;         \
    x;         \
    x

/* The four arrows of a direction pad; the ones pressed are drawn bright. */
void menu_draw_dpad_arrows(float x, float y, float z, float size, int pressed)
{
    Color color;
    Color shade[2][4];
    Vec4 corners[4];
    register Vec4 *corner3;
    register Vec4 *corner1;
    register Vec4 *corner0;
    register Vec4 *corner2;
    register Color *light;
    Color *dark;
    float top, left, right, bottom;
    float side;
    float unused1, unused2, unused3, unused4; /* f, g and j: only in dead code */
    float unused5, unused6, unused7, unused8, unused9, unused10;
    int unused11, unused12, unused13;
    register float inner;
    register float wide;
    register float edge;
    register Color *first;
    register Color *second;

    if (0)
        color.c.a = 1; /* SHC regalloc barrier */
    color.c.b = color.c.g = color.c.r = color.c.a = 0xE0;
    light = shade[0];
    light[0] = light[1] = light[2] = light[3] = color;
    color.c.a = 0xE0;
    color.c.r = 0xE0;
    color.c.g = 0;
    color.c.b = 0;
    dark = light + 4;
    *dark = light[5] = light[6] = light[7] = color;
    corner0 = corners;
    corner1 = corner0 + 1;
    corner2 = corner0 + 2;
    corner3 = corner0 + 3;
    corner0->z = corner1->z = corner2->z = corner3->z = z;
    wide = 4.0f;
    inner = size - 16.0f;
    if (pressed & SC_PAD_UP)
        first = light;
    else
        first = dark;
    if (pressed & SC_PAD_DOWN)
        second = light;
    else
        second = dark;
    if (0) {
        unused5 = corner0->x;
        corner0->y = unused5;
    } /* SHC regalloc barrier */
    if (0) {
        unused6 = corner0->x;
        corner0->y = unused6;
    } /* SHC regalloc barrier */
    if (0) {
        unused7 = corner0->x;
        corner0->y = unused7;
    } /* SHC regalloc barrier */
    if (0) {
        unused8 = corner0->x;
        corner0->y = unused8;
    } /* SHC regalloc barrier */
    if (0) {
        unused9 = corner0->x;
        corner0->y = unused9;
    } /* SHC regalloc barrier */
    if (0) {
        unused10 = corner0->x;
        corner0->y = unused10;
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(unused11, light->value);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(unused12, light->value);
    } /* SHC regalloc barrier */
    if (0) {
        KEEP(unused13, light->value);
    } /* SHC regalloc barrier */
    if (0) {
        y++;
        y++;
        y++;
        y++;
    } /* SHC regalloc barrier */
    if (0) {
        size++;
        size++;
    } /* SHC regalloc barrier */
    if (0) {
        wide++;
    } /* SHC regalloc barrier */
    if (0) { /* SHC regalloc barrier */
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        TEN(corner0++);
        corner0++;
        corner0++;
        corner0++;
        corner0++;
        corner0++;
        corner0++;
        corner0++;
        corner0++;
    }
    if (0) {
        pressed++;
    } /* SHC regalloc barrier */
    left = x - wide;
    corner0->x = left;
    edge = y - inner;
    corner0->y = edge;
    right = x + wide;
    corner1->x = right;
    corner1->y = edge;
    corner2->x = left;
    top = y - wide;
    corner2->y = top;
    corner3->x = right;
    corner3->y = top;
    render_fill_polygon(4, corner0, first, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    side = y + inner;
    corner0->y = side;
    corner1->y = side;
    bottom = y + wide;
    corner2->y = bottom;
    corner3->y = bottom;
    render_fill_polygon(4, corner0, second, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    corner0->x -= wide;
    corner1->x += wide;
    corner2->x = x;
    corner2->y = y + size;
    render_fill_polygon(3, corner0, second, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    corner0->y = edge;
    corner1->y = edge;
    corner2->y = y - size;
    render_fill_polygon(3, corner0, first, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    if (pressed & SC_PAD_LEFT)
        first = light;
    else
        first = dark;
    if (pressed & SC_PAD_RIGHT)
        second = light;
    else
        second = dark;
    corner0->y = top;
    edge = x - inner;
    corner0->x = edge;
    corner1->y = bottom;
    corner1->x = edge;
    corner2->y = top;
    corner2->x = left;
    corner3->y = bottom;
    corner3->x = left;
    render_fill_polygon(4, corner0, first, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    side = x + inner;
    corner0->x = side;
    corner1->x = side;
    corner2->x = right;
    corner3->x = right;
    render_fill_polygon(4, corner0, second, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    if (0) {
        unused1 = corner0->x;
        corner0->y = unused1;
    } /* SHC regalloc barrier */
    if (0) {
        unused2 = corner0->x;
        corner0->y = unused2;
    } /* SHC regalloc barrier */
    if (0) {
        unused3 = corner0->x;
        corner0->y = unused3;
    } /* SHC regalloc barrier */
    if (0) {
        unused4 = corner0->x;
        corner0->y = unused4;
    } /* SHC regalloc barrier */
    corner0->y -= wide;
    corner1->y += wide;
    corner2->y = y;
    corner2->x = x + size;
    render_fill_polygon(3, corner0, second, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    corner0->x = edge;
    corner1->x = edge;
    corner2->x = x - size;
    render_fill_polygon(3, corner0, first, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
}

/* ---- 4. Pad settings, and 5. vibration ---- */

/* Pad settings of one player; mode and keys are per Setup.kind. */
typedef struct {
    int mode[2];
    unsigned char keys[2][8];
    int noVibration;
    int row;
    int last;
    int kind;
    int fade;
    int fadeStep;
    float turn;
} Setup;
typedef struct {
    unsigned short held;
    unsigned short pressed;
    unsigned short unk_04;
    unsigned short repeat;
} Buttons;
typedef struct {
    int state;
    int unk_04[5];
    Buttons *buttons;
    float z;
    int flags;
} Page;
typedef struct {
    unsigned char unk_00[0x60];
    unsigned char type[0x74];
    int blink;
    int slow_blink[22];
    int side;
} Pads;

extern Setup g_pad_config[];
extern char *g_vibration_yes_no_labels[];
extern char *g_pad_action_labels[];
extern char *g_pad_config_type_labels[];
extern int g_pad_popup_row_enabled[];
extern Pads g_system;
extern int g_help_text_enabled;
extern int g_render_scratch;
extern int g_option_help_lines[];
extern short g_player_ports[];
extern char g_option_row_style;
extern char g_option_string_fmt[], g_option_value_fmt[], g_pad_popup_text_style[],
    g_pad_popup_player_fmt[], g_pad_popup_vibration_fmt[], g_pad_popup_cancel_fmt[];
extern char g_pad_config_missing_button_text[], g_pad_popup_default_text_standard_pad[],
    g_pad_popup_default_text_alternate_pad[], g_pad_popup_title_text[];

extern int strlen(char *text);
extern int pdVibMxIsReady(int port);
extern Page *menu_window_get();
extern void menu_window_close(int id);
extern void help_draw(void *lines, int text);
extern int pad_config_store_keys(int side, int kind, unsigned char *keys);
extern void input_reset_custom_layout(int side, int kind);
extern unsigned char *input_get_button_layout(int side, int kind, int mode);
extern void input_apply_button_layout(int side, int kind, int mode);
extern void text_set_position(float x, float y);
extern void option_set_help(int message, unsigned int color);

/* Step a value by `to`, wrapping between 0 and b. */
#define WRAP(to, v, b)                          \
    {                                           \
        int hi = b;                             \
        v += to;                                \
        to = v < zero ? hi : v > hi ? zero : v; \
    }

extern void pdVibMxStop(int port);
void vibration_stop_motor(void *f);

typedef struct {
    float x;
    int unk_04;
    unsigned int color;
} HelpState;

typedef struct {
    unsigned char pad_00[0x5c0c];
    int side;
    int unk_5c10;
    int control_type;
    unsigned char pad_5c18[0x7f60 - 0x5c18];
    int vibration_inc;
    int vibration_freq;
    int vibration_frames;
} VibratingFighter;

extern HelpState g_help_state;

typedef struct {
    char unk_00, unk_01, inc, freq, unk_04;
} VibParam;

extern int g_match_scene;
extern int pdVibMxStart(int port, VibParam *param);

/* Start the window with copies of the own layouts for both kinds of controller. */
void pad_config_popup_open(void)
{
    register int side = g_system.side;
    Setup *setup = &g_pad_config[side];
    Page *window;
    unsigned char *to;
    unsigned char *from;
    int i;

    setup->last = setup->kind = -1;
    setup->row = 0;
    window = menu_window_get();
    window->flags |= 1;
    from = input_get_button_layout(side, 0, 3);
    to = setup->keys[0];
    for (i = 0; i < 8; i++) {
        *to++ = *from++;
    }
    from = input_get_button_layout(side, 1, 3);
    to = setup->keys[1];
    for (i = 0; i < 8; i++) {
        *to++ = *from++;
    }
    g_help_state.color = 0xa0000000;
    g_help_state.x = 395.0f;
}

/* The two expansion sockets of a pad follow it in the port numbers; -1 if neither can vibrate. */
int vibration_find_port(VibratingFighter *fighter)
{
    register int port = -1;
    int side = fighter->side;
    register Setup *setup = &g_pad_config[side];

    if (setup->noVibration == 0) {
        port = g_player_ports[side];
        if (port >= 0) {
            if (pdVibMxIsReady(port * 6 + 2) != 0) {
                port = port * 6 + 2;
            } else if (pdVibMxIsReady(port * 6 + 1) != 0) {
                port = port * 6 + 1;
            } else {
                setup->noVibration = 1;
            }
        } else {
            setup->noVibration = 1;
        }
    }
    return port;
}

void vibration_cancel(VibratingFighter *fighter)
{
    fighter->vibration_frames = 0;
    vibration_stop_motor(fighter);
}

void vibration_stop_motor(void *fighter)
{
    int port = vibration_find_port((VibratingFighter *)fighter);
    if (0) { /* SHC regalloc barrier */
        pdVibMxStop(0);
    }
    if (port >= 0) {
        pdVibMxStop(port);
    }
}

#pragma inline(min, min1, max, max10, square)
static float min(float limit, float value)
{
    return value > limit ? limit : value;
}
static float min1(float value)
{
    value /= VIBRATION_FULL_POWER;
    return value > 1.0f ? 1.0f : value;
}
static float max(float value, float limit)
{
    return value > limit ? value : limit;
}
static int max10(float value)
{
    return value > 10.0f ? value : 10.0f;
}
static float square(float x)
{
    return x * x;
}

/* Shake the pad of a fighter for 10 to 25 frames.  Not in replays, nor for the computer. */
void vibration_start(VibratingFighter *fighter, float power)
{
    float ten;
    int port;
    int freq;
    float strength;
    VibParam param;
    float v;
    int inc;
    float scaled;
    float rise;

    strength = power / VIBRATION_FULL_POWER > 1.0f ? 1.0f : power / VIBRATION_FULL_POWER;
    port = vibration_find_port(fighter);
    if (g_match_scene != SC_SCENE_REPLAY && !fighter->control_type && port >= 0) {
        freq = fighter->vibration_freq = strength * 20.0f + 39.0f;
        fighter->vibration_frames = strength * 25.0f > 10.0f ? strength * 25.0f : 10.0f;
        rise = 1.0f - strength;
        rise = rise * (rise, rise);
        rise = 1.0f - rise;
        inc = fighter->vibration_inc = rise * 7.0f;
        param.unk_00 = 1;
        param.unk_01 = 1;
        param.inc = inc;
        param.freq = freq;
        param.unk_04 = 0;
        pdVibMxStart(port, &param);
        if (0) /* SHC regalloc barrier */
            pdVibMxStart(port, 0);
    }
}

void vibration_update(VibratingFighter *fighter)
{
    if (fighter->vibration_frames && --fighter->vibration_frames == 0)
        vibration_stop_motor(fighter);
}

/* Is the pad of the player in the menu an arcade stick?  It has other button pictures. */
int pad_is_arcade_stick(void)
{
    register int open = 0;
    register int side;
    Pads *state = &g_system;
    unsigned char *port;

    if (state->slow_blink[0] == 0)
        side = 0;
    else
        side = 1;
    side = g_player_ports[side];
    if (side >= 0) {
        side += (int)state->type;
        if (*(unsigned char *)side & SC_DEVICE_STICK_LAYOUT)
            open = 1;
    }
    return open;
}

/* The pad settings window.  It stays open while a layout lacks a button. */
void pad_config_popup_update(int id)
{
    Pads *pads;
    Page *page;
    register int side;
    Setup *setup;
    register int port;
    register int kind;
    register unsigned int repeat;
    register unsigned int pressed;
    int ready;
    int mode;
    register unsigned char *keys;
    register int incomplete;
    int on;
    register int dir;
    register int next;
    register int row;
    register int i;
    register int button;
    register int key;
    int zero;
    unsigned char *to_key;
    register unsigned char *from;
    register unsigned int tint;
    char *text;
    int hue;
    register float x;
    register float y;
    float width;

    pads = &g_system;
    page = menu_window_get(id);
    if (page->state == 2) {
        side = pads->side;
        setup = &g_pad_config[side];
        port = g_player_ports[side];
        if (port >= 0) {
            int type = pads->type[port];
            if (type == SC_DEVICE_KEYBOARD)
                kind = PAD_FIXED;
            else if (type & SC_DEVICE_STICK_LAYOUT)
                kind = PAD_ARCADE_STICK;
            else
                kind = PAD_STANDARD;
        } else
            kind = PAD_NONE;
        repeat = page->buttons->repeat;
        pressed = page->buttons->pressed;
        if (kind == PAD_NONE) {
            menu_window_close(id);
            sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_CLOSE, 0, SC_SE_VOICE_CURSOR_1P);
        } else {
            if (kind != setup->kind) {
                setup->kind = kind;
                setup->last = -1;
                setup->row = 0;
            }
            if (pdVibMxIsReady(port * 6 + 1) || pdVibMxIsReady(port * 6 + 2))
                ready = 1;
            else {
                ready = 0;
                setup->noVibration = 1;
            }
            if (kind == PAD_FIXED) {
                mode = LAYOUT_FIXED;
                keys = 0;
                incomplete = 0;
                for (i = 1; i < ROW_VIBRATION; i++)
                    g_pad_popup_row_enabled[i] = 0;
                on = 0;
                g_pad_popup_row_enabled[ROW_VIBRATION] = ready;
                g_pad_popup_row_enabled[ROW_CLOSE] = 1;
            } else {
                mode = setup->mode[kind];
                if (mode != LAYOUT_CUSTOM) {
                    keys = input_get_button_layout(side, kind, mode);
                    on = incomplete = 0;
                } else {
                    keys = setup->keys[kind];
                    incomplete = pad_config_store_keys(side, kind, keys);
                    on = 1;
                }
                for (i = 1; i < ROW_VIBRATION; i++)
                    g_pad_popup_row_enabled[i] = on;
                if (0) {
                    hue = g_help_text_enabled;
                    g_help_text_enabled = hue + on;
                } /* SHC regalloc barrier */
                if (incomplete) {
                    on = 0;
                    g_pad_popup_row_enabled[ROW_VIBRATION] = 0;
                    g_pad_popup_row_enabled[ROW_CLOSE] = 0;
                } else {
                    on = 1;
                    g_pad_popup_row_enabled[ROW_VIBRATION] = ready;
                    g_pad_popup_row_enabled[ROW_CLOSE] = 1;
                }
            }
            g_pad_popup_row_enabled[ROW_TYPE] = on;

            /* Up and down: the next row that is enabled. */
            if (repeat & SC_PAD_UP)
                dir = -1;
            else if (repeat & SC_PAD_DOWN)
                dir = 1;
            else
                dir = 0;
            if (dir) {
                next = setup->row + dir;
                if (incomplete && (next == ROW_TYPE || next == ROW_VIBRATION))
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_REFUSED, 0, 0);
                else
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, SC_SE_VOICE_CURSOR_1P);
            }
            row = setup->row;
            for (;;) {
                row += dir;
                row = row < 0 ? ROW_CLOSE : row > ROW_CLOSE ? 0 : row;
                if (g_pad_popup_row_enabled[row])
                    break;
                if (!dir)
                    dir = 1;
            }
            setup->row = row;

            /* Left and right: change the row. */
            if (repeat & SC_PAD_LEFT)
                next = -1;
            else if (repeat & SC_PAD_RIGHT)
                next = 1;
            else
                next = 0;
            zero = 0; /* used by WRAP */
            key = row - 1;
            if (kind == PAD_STANDARD && key >= 2)
                key += key / 2;
            if (next) {
                switch (setup->row) {
                case ROW_TYPE:
                    WRAP(setup->mode[kind], next, 3);
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0, SC_SE_VOICE_CURSOR_2P);
                    break;
                case ROW_VIBRATION:
                    WRAP(setup->noVibration, next, 1);
                    if (0)
                        setup->mode[kind]++; /* SHC regalloc barrier */
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0, SC_SE_VOICE_CURSOR_2P);
                    break;
                case ROW_CLOSE:
                    break;
                default:
                    WRAP(setup->keys[kind][key], next, 11);
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0, SC_SE_VOICE_CURSOR_2P);
                    break;
                }
            }
            if (setup->row < ROW_VIBRATION && mode == LAYOUT_CUSTOM && (pressed & SC_PAD_Y)) {
                input_reset_custom_layout(side, kind);
                from = input_get_button_layout(side, kind, LAYOUT_CUSTOM);
                to_key = setup->keys[kind];
                for (i = 0; i < 8; i++)
                    *to_key++ = *from++;
                if (side == 0)
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
                else
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_2P, 0, SC_SE_VOICE_DECIDE_2P);
            }
            if (kind != PAD_FIXED)
                input_apply_button_layout(side, kind, mode);

            /* Draw the window. */
            x = SC_SCREEN_CENTER_X;
            text_reset();
            text_printf(g_pad_popup_text_style, 1.1f, 2, 7, page->z * 1.3f);
            width = 52.0f;
            text_printf_centered(x, width, g_pad_popup_title_text);
            width = 68.0f;
            text_printf_centered(x, width, g_pad_popup_player_fmt, 0xfff59eb9, side + 1);
            for (y = 120.0f, button = i = 0; i < ROW_COUNT; i++) {
                if (i == row) {
                    text_printf(&g_option_row_style, 240, SELECTED_ROW_COLOR, POPUP_TEXT_SCALE);
                    menu_draw_pulse_panel(182.0f, y - 4.0f, page->z * 1.1f, 276.0f, 24.0f,
                                          0xc0008080);
                } else if (!g_pad_popup_row_enabled[i]) {
                    if (i == ROW_VIBRATION)
                        text_printf(&g_option_row_style, 224, NO_VIBRATION_ROW_COLOR, 1.0f);
                    else
                        text_printf(&g_option_row_style, 224, DISABLED_ROW_COLOR, 1.0f);
                } else
                    text_printf(&g_option_row_style, 224, SC_COLOR_LIGHT_GREY, 1.0f);
                if (i == ROW_TYPE) {
                    text = g_pad_config_type_labels[mode];
                    text_printf_centered(x, y, g_option_string_fmt, text);
                    if (i == row) {
                        width = strlen(text) * POPUP_LETTER_WIDTH * POPUP_TEXT_SCALE + 4.0f;
                        menu_draw_arrows(x, y + 8.0f, page->z * 1.2f, width, 10.0f, 8.0f, pressed,
                                         12, POPUP_ARROW_COLOR);
                        if (mode == LAYOUT_CUSTOM)
                            option_set_help(51, SC_COLOR_WHITE);
                        else {
                            option_set_help_line(0, 41, SC_COLOR_WHITE);
                            option_set_help_line(1, mode + 43, SC_COLOR_WHITE);
                        }
                    }
                    y += 8.0f;
                } else if (i == ROW_VIBRATION) {
                    text_printf(g_pad_popup_vibration_fmt, 220.0f, y);
                    if (!ready)
                        tint = 0xffe01040;
                    else if (setup->noVibration && g_pad_popup_row_enabled[row])
                        tint = 0xff20e020;
                    else
                        tint = SC_COLOR_LIGHT_GREY;
                    text_printf_centered(410.0f, y, g_option_value_fmt, tint,
                                         g_vibration_yes_no_labels[setup->noVibration]);
                    if (i == row && g_pad_popup_row_enabled[row]) {
                        menu_draw_arrows(410.0f, y + 8.0f, page->z * 1.2f, 48.0f, 10.0f, 8.0f,
                                         pressed, 12, POPUP_ARROW_COLOR);
                        option_set_help_line(0, 47, SC_COLOR_WHITE);
                        option_set_help_line(1, setup->noVibration + 48, SC_COLOR_WHITE);
                    }
                } else if (i == ROW_CLOSE) {
                    text_printf(g_pad_popup_cancel_fmt, 220.0f, y);
                    if (i == row)
                        option_set_help(52, SC_COLOR_WHITE);
                } else {
                    if (kind != PAD_FIXED) {
                        text_set_position(240.0f, y);
                        text_printf(g_pad_button_icon_texts[kind][button]);
                        text_printf_centered(380.0f, y, g_option_string_fmt,
                                             g_pad_action_labels[keys[button]]);
                        if (i == row && g_pad_popup_row_enabled[row]) {
                            width = strlen(g_pad_action_labels[keys[button]]) * POPUP_LETTER_WIDTH *
                                        POPUP_TEXT_SCALE +
                                    4.0f;
                            menu_draw_arrows(380.0f, y + 8.0f, page->z * 1.2f, width, 10.0f, 8.0f,
                                             pressed, 12, POPUP_ARROW_COLOR);
                            option_set_help(71, SC_COLOR_WHITE);
                        }
                        button =
                            kind == PAD_STANDARD && (i == 2 || i == 4) ? button + 2 : button + 1;
                    }
                    if (i == 6)
                        y += 32.0f;
                }
                y += 24.0f;
            }
            if (incomplete && g_system.blink)
                text_printf_centered(x, 96.0f, g_pad_config_missing_button_text, 0xffe07010);
            menu_draw_pulse_outline(x, 220.0f, page->z * 1.08f, 260.0f, 186.0f, OUTLINE_COLOR);
            if (0) { /* SHC regalloc barrier */
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
            }
            if (mode == LAYOUT_CUSTOM && row < ROW_VIBRATION) {
                y = 302.0f;
                if (kind == PAD_STANDARD)
                    text_printf_centered(x, y, g_pad_popup_default_text_standard_pad,
                                         HINT_TEXT_COLOR);
                else
                    text_printf_centered(x, y, g_pad_popup_default_text_alternate_pad,
                                         HINT_TEXT_COLOR);
                if (0)
                    text_printf_centered(
                        x, y, g_pad_popup_default_text_alternate_pad); /* SHC regalloc barrier */
            }
            if (0) { /* SHC regalloc barrier */
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
                KEEP(hue, g_help_text_enabled);
            }
            if ((!incomplete && (pressed & SC_PAD_CANCEL)) ||
                (setup->row == ROW_CLOSE && (pressed & SC_PAD_DECIDE))) {
                menu_window_close(id);
                sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_CLOSE, 0, SC_SE_VOICE_CURSOR_1P);
            }
            if (0) { /* SHC regalloc barrier */
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + pressed;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + pressed;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + pressed;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + pressed;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + pressed;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue + mode;
            }
        }
    }
    if (g_help_text_enabled)
        help_draw(g_option_help_lines, g_render_scratch);
}

typedef struct {
    int value;
} Offset;
typedef struct {
    int v[2];
} Two;
typedef union {
    int v[4];
    Offset o[4];
} Four;

extern Surface g_option_model_textures[];
extern char *model_unpack_shape(void **model, char *memory, void *file, Surface *texture);
typedef struct {
    int mode;
    int unk_04[17];
    float x;
    float y;
    float z;
    int unk_54;
    float distance;
    int unk_5C[3];
    float pitch;
    int unk_6C[4];
    float yaw;
    int unk_80[10];
    float unk_A8;
} CameraState;
extern CameraState g_camera_state;
void pad_config_set_camera(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))
/* Find the three packed models that follow each other in work memory. */
void option_locate_model_files(void)
{
    char *data;
    Entry *entry;
    Work *work;
    int size;

    work = &g_option_menu;
    data = g_work_ram;
    entry = (Entry *)data;
    data += ABS(((One *)data)[2].v);
    work->file[0] = data;
    entry += 2;
    data += ABS(entry->size);
    work->file[1] = data;
    entry++;
    data += ABS(entry->size);
    work->file[2] = data;
}

/* Start the page with the two controller models. */
int pad_config_open(void)
{
    register Work *work;
    register char *memory;
    register Surface *texture;
    register Message *message;
    register Setup *slot;
    unsigned int i;
    register int left;

    work = &g_option_menu;
    while (!work->ready)
        game_exit_if_requested();
    if (!work->file[0]) {
        option_locate_model_files();
        memory = work->memory;
        texture = g_option_model_textures;
        for (i = 0; i < 3; i++) {
            memory = model_unpack_shape(&work->model[i], memory, work->file[i], texture);
            texture++;
        }
        work->memory = memory;
        work->wave = memory;
    }
    message = work->message;
    menu_message_init(message, 4, work->wave, 0, 160.0f, 398.0f, SC_COLOR_LIGHT_GREY,
                      SC_ALIGN_CENTER);
    menu_message_init(message + 1, 5, work->wave, 0, 160.0f, 422.0f, SC_COLOR_LIGHT_GREY,
                      SC_ALIGN_CENTER);
    menu_message_init(message + 2, 6, work->wave, 0, 480.0f, 398.0f, SC_COLOR_LIGHT_GREY,
                      SC_ALIGN_CENTER);
    menu_message_init(message + 3, 7, work->wave, 0, 480.0f, 422.0f, SC_COLOR_LIGHT_GREY,
                      SC_ALIGN_CENTER);
    slot = g_pad_config;
    for (left = 2; left > 0; left--, slot++) {
        slot->row = 0;
        slot->last = slot->kind = -1;
        slot->fade = 15;
        slot->fadeStep = 0;
        slot->turn = 0.0f;
    }
    pad_config_set_camera();
    option_set_help(67, -1);
    return 0;
}

void pad_config_set_camera(void)
{
    g_camera_state.mode = SC_CAM_MANUAL;
    g_camera_state.distance = 0.5666f;
    g_camera_state.pitch = 0.075f;
    g_camera_state.unk_A8 = 0.0f;
    g_camera_state.yaw = 0.0f;
    g_camera_state.x = 0.0f;
    g_camera_state.y = 0.94f;
    g_camera_state.z = 0.0f;
}
