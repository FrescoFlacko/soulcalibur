/* @unit 8c0b8fa0-8c0bd340 -round=zero -speed */
#include <machine.h>
#include <umachine.h>
#include <private.h>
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

typedef struct { int track; int open; char *title; char *subtitle; } Track;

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

typedef struct { int unk_00; int size; } Entry;
typedef struct { int v; } One;
typedef struct { char unk_00[0x1C]; unsigned short width, height; char texels[4]; } Picture;
typedef struct { char unk_00[64]; } Surface;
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
typedef struct { int flags; char unk_04[24]; } Unlock;

extern int g_sound_test_active;
extern Player g_sound_test_player;
extern Track g_sound_test_tracks[30];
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
void menu_message_init(Message *message, int kind, void *unused, char *text, float x, float y, unsigned int color, int align);

extern int g_sound_test_track_stages[];
extern int stage_is_unlocked(int item);
extern int save_count_cleared_characters(void);
extern int save_is_extra_mode_unlocked(int item);
extern int gallery_is_set_15_open(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Work out which of the 30 entries are open; returns how many. */
int sound_test_count_tracks(void)
{
    register Track *entry;
    register int i;
    register int open;
    register int count;

    entry = g_sound_test_tracks;
    count = 0;
    for (i = 0; i < 30; i++) {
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
            if (save_is_extra_mode_unlocked(15))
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
    menu_message_init(message, 4, work->wave, g_sound_test_tracks[player->current].title, 320.0f, 260.0f, 0xFFE0E0E0, 1);
    menu_message_init(message + 1, 5, work->wave, g_sound_test_tracks[player->current].subtitle, 320.0f, 284.0f, 0xFFE0E0E0, 1);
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

typedef struct { unsigned short held, pressed, unk_04, repeat; } Pad;
typedef struct { char unk_00[8]; int value; char unk_0C[0x38]; } MenuItem;
typedef struct { unsigned int time : 32; } Clock;
typedef struct { unsigned char number; char unk_01[19]; } Sprite;

extern Pad g_system_pad_merged;
extern MenuItem g_option_item_bgm_volume;
extern int g_sound_test_slide;
extern int g_system_blink_16;
extern Sprite g_sound_test_sprites[];
extern char *g_pad_button_icon_texts[][8];
extern char g_sound_test_unknown_name[], g_option_small_scale_style[], g_sound_test_track_playing_fmt[], g_sound_test_track_fmt[], g_sound_test_name_fmt[], g_sound_test_time_fmt[], g_button_x_glyph_text[], g_button_y_glyph_text[], g_button_a_glyph_text[], g_button_b_glyph_text[];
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
extern void menu_draw_arrows(float x, float y, float z, float w, float h, float gap, int buttons, int flags, unsigned int color);
extern void menu_draw_sprite(float x, float y, float z, float w, float h, Sprite *sprite);
int pad_is_arcade_stick(void);
void menu_message_draw(Message *message, void *unused, float z, float scale);
void menu_draw_pulse_outline(float x, float y, float z, float width, float height, unsigned int value);
void sound_test_draw_spectrum(float *levels, float x, float y, float z, float width, float height);
void menu_draw_pulse_panel(float x, float y, float z, float width, float height, unsigned int value);

/* Sound test: picks a track, plays, pauses or stops it, and draws the player page.
   The statements under `if (0)` make no code: they only weigh on the register allocator. */
int sound_test_update(void)
{
    int result;
    unsigned int shade;
    register Track *track;
    register int start;
    register int minutes;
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
    int hours;
    Sprite *button;
    register int number;
    register float depth;
    Player *player;
    register int n;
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
    int b1;
    int b2;
    int b3;
    int limit;
    register int wrap;
    register int cp;
    float *lp;
    register float *lr;
    register int cr;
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
    if (pressed == 0x200) {
        loop = player->loop;
        loop ^= 1;
        if (player->mode < 2) {
            if (!bgm_set_loop(loop))
                player->loop = loop;
        } else {
            player->count = player->total - 1;
            player->loop = loop;
        }
    }
    if (pressed == 0x100) {
        mode = player->mode + 1;
        low = 0;
        high = 3;
        if (mode < low)
            mode = high;
        else if (mode > high)
            mode = low;
    if (0) { stop++; } /* SHC regalloc barrier */
        player->mode = mode;
        if (mode >= 2) {
            player->count = player->total - 1;
            bgm_set_loop(0);
        } else
            bgm_set_loop(player->loop);
    }
    subtitle = title + 1;
    if (!(player->mode & 1)) {
        if (repeat & 0x800)
            step = -1;
        else if (repeat & 0x400)
            step = 1;
        else
            step = 0;
        if (step) {
            g_sound_test_slide = step * 8;
            wrap = player->current;
            cp = step;
            low = 0;
            wrap += cp;
            high = 29;
            if (0) g_sound_test_slide = cp; /* SHC regalloc barrier */
            if (wrap < low)
                wrap = high;
            else if (wrap > high)
                wrap = low;
            first = &g_sound_test_tracks[wrap];
    if (0) { goto halt; } /* SHC regalloc barrier */
            player->current = wrap;
            if (first->open) {
                player->name = bgm_get_name(first->track);
                title->text = first->title;
                subtitle->text = first->subtitle;
            } else {
                player->name = (int)g_sound_test_unknown_name;
                title->text = subtitle->text = 0;
    if (0) { g_sound_test_slide = (int)z; } /* SHC regalloc barrier */
            }
        }
    }
    if (repeat & 0x14)
        turn = -1;
    else if (repeat & 0x88)
        turn = 1;
    else
        turn = 0;
    if (turn) {
        cp = turn;
        option_item_step(&g_option_item_bgm_volume, cp);
    }
    state = player->state;
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; } /* SHC regalloc barrier */
    if (pressed & 0x40)
        start = 1;
    else
        start = 0;
    playing = bgm_is_playing();
    stop = pressed & 0x20;
    if (!playing) {
        if (state == 2) {
            if (start) {
                state--;
                if (player->current != player->playing)
                    goto play;
                bgm_toggle_pause();
            } else if (stop) {
                bgm_stop();
    if (0) { button++; } /* SHC regalloc barrier */
                player->playing = -1;
                state = 0;
    if (0) { subtitle++; subtitle++; subtitle++; } /* SHC regalloc barrier */
            }
        } else {
            if (state == 0 && stop)
                result = -1;
            switch (player->mode) {
            case 1:
                if (!start)
                    goto halt;
    if (0) { g_sound_test_slide = stop; } /* SHC regalloc barrier */
                n = rand() % 30;
                low = 0;
                high = 29;
                for (;;) {
                    if (n < low)
                        n = high;
                    else if (n > high)
                        n = low;
                    track = &g_sound_test_tracks[n];
                    if (track->open)
                        break;
                    n = rand() % 30;
                }
                player->current = n;
                player->name = bgm_get_name(track->track);
                title->text = track->title;
                subtitle->text = track->subtitle;
            case 0:
                if (start && state != 1) {
play:
                    if (g_sound_test_tracks[player->current].open) {
                        Player *p = player;

                        state = 1;
                        bgm_play(g_sound_test_tracks[p->current].track);
                        bgm_set_loop(p->loop);
                        p->time = 0;
                        p->playing = p->current;
                        break;
                    }
                }
halt:
                state = 0;
                player->playing = -1;
                break;
            case 2:
            case 3:
                if (start) {
                    state = 1;
                    if (!player->count)
                        player->count = player->total;
                }
                if (state == 1) {
                    if (!player->count) {
                        player->playing = -1;
                        state = 0;
                        break;
                    }
                    if (player->mode & 1)
                        n = rand() % 30;
                    else {
next:
                        if (!start)
                            n = player->playing + 1;
                        else {
                            n = player->current;
                            if (!g_sound_test_tracks[n].open) {
                                state = 0;
    if (0) { subtitle++; subtitle++; result++; } /* SHC regalloc barrier */
                                break;
                            }
                        }
                    }
                    if (start) {
                        player->count = player->total;
                        player->time = 0;
                    }
                    low = 0;
                    high = 29;
                    for (;;) {
                        if (n < low)
                            n = high;
                        else if (n > high)
                            n = low;
                        track = &g_sound_test_tracks[n];
                        if (track->open)
                            break;
                        if (player->mode & 1)
                            n = rand() % 30;
                        else
                            n++;
                    }
                    {
                        Player *p = player;

                        p->current = n;
                        p->name = bgm_get_name(track->track);
                        title->text = track->title;
                        subtitle->text = track->subtitle;
                        bgm_play(g_sound_test_tracks[p->current].track);
                        bgm_set_loop(0);
                        p->playing = p->current;
                        if (!p->loop)
                            player->count--;
                    }
                }
                break;
            }
    if (0) { on = high; } /* SHC regalloc barrier */
        }
    } else {
        if (start) {
            if (player->current != player->playing) {
                if (g_sound_test_tracks[player->current].open) {
                    if (player->mode >= 2)
                        goto next;
                    goto play;
    if (0) { spare = state; } /* SHC regalloc barrier */
                }
            } else {
                bgm_toggle_pause();
                state = 2;
            }
        } else if (stop) {
            bgm_stop();
            state = 0;
            player->playing = -1;
        } else
            player->time++;
    }
    player->state = state;
    caption = g_pad_button_icon_texts[pad_is_arcade_stick()];
    sprites = g_sound_test_sprites;
    text_reset();
    text_printf(g_option_small_scale_style, 1.0f);
    if (player->current == player->playing && g_system_blink_16)
        text_printf_centered(320.0f, 228.0f, g_sound_test_track_playing_fmt, 6, 7, player->current + 1, 6, 30);
    else
        text_printf_centered(320.0f, 228.0f, g_sound_test_track_fmt, 6, 7, player->current + 1, 6, 30);
    text_printf_centered(320.0f, 244.0f, g_sound_test_name_fmt, 4, player->name);
    time = player->time;
    limit = 359999;
    if (time > limit)
        player->time = +(time = 3599);
    hours = time / 3600;
    time -= hours * 3600;
    minutes = time / 60;
    time -= minutes * 60;
    time = time * 99 / 59;
    text_printf_centered(320.0f, 320.0f, g_sound_test_time_fmt, 5, hours, minutes, time);
    menu_draw_pulse_panel(20.0f, 218.0f, 1.0f / 0.00062f, 600.0f, 172.0f, 0xA0806040);
    x = 150.0f;
    y = 364.0f;
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; } /* SHC regalloc barrier */
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; }
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; }
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; }
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; }
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; }
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; }
    if (0) { hue = g_sound_test_slide; g_sound_test_slide = hue; }
    number = 140;
    on = !(player->mode & 1) && g_sound_test_slide < 0 ? 1 : 0;
    sprite = &sprites[on];
    if (0) number = on; /* SHC regalloc barrier */
    sprite->number = number++;
    menu_draw_sprite(70.0f, y, 1.0f / 0.00058f, 64.0f, 20.0f, sprite);
    sprite = &sprites[player->state];
    button = sprite;
    sprite->number = number++;
    top = 342.0f;
    at = 126.0f;
    text_printf_centered(at, top, g_button_a_glyph_text);
    menu_draw_sprite(at, y, 1.0f / 0.00058f, 64.0f, 20.0f, button);
    sprite = &sprites[player->state ? 0 : 1];
    button = sprite;
    sprite->number = number++;
    at = 174.0f;
    text_printf_centered(at, top, g_button_b_glyph_text);
    menu_draw_sprite(at, y, 1.0f / 0.00058f, 64.0f, 20.0f, button);
    on = !(player->mode & 1) && g_sound_test_slide > 0 ? 1 : 0;
    sprite = &sprites[on];
    if (0) number = on; /* SHC regalloc barrier */
    sprite->number = number++;
    menu_draw_sprite(230.0f, y, 1.0f / 0.00058f, 64.0f, 20.0f, sprite);
    if (!(player->mode & 1))
        menu_draw_arrows(x, 348.0f, 1.0f / 0.00056f, 152.0f, 16.0f, 16.0f, 0, 12, 0xE0E0E000);
    depth = 1.0f / 0.0006f;
    shade = 0xC0808000;
    menu_draw_pulse_outline(x, y, depth, 232.0f, 36.0f, shade);
    x = 320.0f;
    on = player->loop ? 1 : 0;
    lead = &sprites[on];
    if (0) number = on; /* SHC regalloc barrier */
    lead->number = number++;
    menu_draw_sprite(x, y, 1.0f / 0.00058f, 64.0f, 20.0f, lead);
    text_printf_centered(x, top, g_button_x_glyph_text);
    menu_draw_pulse_outline(x, y, depth, 96.0f, 36.0f, shade);
    x = 490.0f;
    on = player->mode >= 2;
    if (0) { stop++; } /* SHC regalloc barrier */
    sprite = &sprites[on];
    if (0) number = on; /* SHC regalloc barrier */
    sprite->number = number++;
    menu_draw_sprite(434.0f, y, 1.0f / 0.00058f, 64.0f, 20.0f, sprite);
    on = player->mode & 1 ? 1 : 0;
    sprite = &sprites[on];
    if (0) number = on; /* SHC regalloc barrier */
    sprite->number = number;
    menu_draw_sprite(546.0f, y, 1.0f / 0.00058f, 64.0f, 20.0f, sprite);
    text_printf_centered(x, top, g_button_y_glyph_text);
    menu_draw_pulse_outline(x, y, depth, 232.0f, 36.0f, shade);
    left = (float *)work->samples;
    right = left + 0x800;
    lp = left;
    if (0) { result++; result++; result++; } /* SHC regalloc barrier */
    if (0) { result++; result++; result++; }
    if (0) { left++; }
    width = 180.0f;
    z = 1.0f / 0.00064f;
    height = 104.0f;
    tall = 280.0f;
    if (0) g_sound_test_slide = (int)left; /* SHC regalloc barrier */
    sound_test_draw_spectrum(lp, 150.0f, tall, z, width, height);
    if (0) { sound_test_draw_spectrum(0, tall, tall, tall, z, height); } /* SHC regalloc barrier */
    sound_test_draw_spectrum(right, 490.0f, tall, z, width, height);
    if (0) { ink = g_sound_test_slide; g_sound_test_slide = ink; } /* SHC regalloc barrier */
    if (0) { ink = g_sound_test_slide; g_sound_test_slide = ink; }
    if (0) { ink = g_sound_test_slide; g_sound_test_slide = ink; }
    if (0) { ink = g_sound_test_slide; g_sound_test_slide = ink; }
    if (0) { ink = g_sound_test_slide; g_sound_test_slide = ink; }
    x = 530.0f;
    y = 128.0f;
    option = &g_option_item_bgm_volume;
    n = option->value;
    if (n == 0)
        kind = 1;
    else if (n == 15)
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
    
    if (0) result = *(int *)&button; /* SHC regalloc barrier */
    return result;
}

typedef union {
    struct { unsigned char b, g, r, a; } c;
    unsigned int value;
} Color;

typedef struct {
    char unk_00[0x30];
    int (*start)(int);              /* 0x30 */
    char unk_34[0x44 - 0x34];
} Mode;

typedef struct { int x, y; } Adjust;

extern Mode g_display_adjust_position_items[2];
extern Adjust g_display_adjust;
extern void kmAdjustDisplayCenter(int x, int y);
extern float math_floor(float x);
extern float text_measure(char *format, ...);
extern char g_menu_message_style[], g_menu_message_fmt[];

int adjust_start(int unused);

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
    register Adjust *p = &g_display_adjust;

    kmAdjustDisplayCenter(((One *)p)->v, ((One *)p)[1].v + 1);
    kmAdjustDisplayCenter(((One *)p)->v, ((One *)p)[1].v);
    return 0;
}

void menu_message_init(Message *message, int kind, void *unused, char *text, float x, float y, unsigned int color, int align)
{
    message->shown = message->text = text;
    message->fade = 0;
    message->x = x;
    message->y = y;
    message->color = color;
    message->kind = kind;
    message->align = align;
}

void menu_message_draw(Message *message, void *unused, float z, float scale)
{
    Color color;
    register Color *c;
    register int fade;
    float width;
    float length;
    register float dim;
    float x;

    color = *(Color *)&message->color;
    c = &color;
    if (!message->fade && message->shown != message->text) {
        message->fade = 1;
        message->shown = message->text;
    }
    fade = message->fade;
    if (fade > 0) {
        fade++;
        if (fade > 4) {
            message->shown = message->text;
            fade = -4;
        }
    } else if (fade < 0)
        fade++;
    message->fade = fade;
    if (message->shown) {
        text_reset();
        text_printf(g_menu_message_style, 1, 7, scale);
        length = text_measure(message->shown);
        dim = 1.0f - (fade < 0 ? -fade : fade) / 4.0f;
        c->c.a *= dim;
        width = scale * length;
        switch (message->align) {
        case 0:
            x = message->x;
            break;
        case 1:
            width /= 2.0f;
        case 2:
        default:
            x = message->x - width;
            break;
        }
        text_printf(g_menu_message_fmt, c->value, math_floor(x), math_floor(message->y), z, message->shown);
    }
}

typedef struct {
    char unk_0000[0x5C30];
    int voice;                      /* 0x5C30 */
    char unk_5C34[0x7CB8 - 0x5C34];
    int rounds_won;
    int rounds_to_win;
    char unk_7CC0[0x7CC8 - 0x7CC0];
    int win_streak;
    char name[8];                   /* 0x7CCC */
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

int display_adjust_open(void)
{
    register Fighter *player;
    register int i;
    char *p;
    register int *source;

    hud_life_chips_setup();
    hud_life_chips_reset_all();
    player = g_fighters;
    g_match.scene = 21;
    g_match.clock_seconds = g_match.round_seconds;
    g_camera_pitch = -0.187744141f;
    for (i = 0; i < 2; i++, player++) {
        source = (int *)g_display_adjust_win_icons + i * 2;
        player->life = 240.0f;
        player->rounds_to_win = 9999;
        player->rounds_won = 9999;
        player->win_streak = 99;
        for (p = player->name; p < player->name + 8;) {
            *p = *source++;
            p++;
            *p = *source++;
            p++;
        }
        if (i == 0)
            player->voice = 12;
        else
            player->voice = 17;
    }
    return 0;
}

typedef struct { float x, y, width, height; } Area;
typedef struct { float x, y; int unk_08, unk_0C; } Shift;

extern MenuItem g_display_adjust_shift_items[];
extern int g_system_settings_changed;
extern Area g_display_adjust_areas[4];
extern Shift g_system_hud_offsets[2];
extern char g_option_small_scale_style[], g_option_color_fmt[], g_default_setting_start_text[], g_display_adjust_exit_text[], g_button_y_glyph_text[], g_button_a_glyph_text[];
extern void sound_play_se(int kind, int number, int pitch, int player);
extern void option_reset_item(int id);
extern int option_item_can_step(MenuItem *item, int step);
extern void option_set_help_line(int line, int message, unsigned int color);
extern void hud_draw(void);
void menu_draw_pulse_outline(float x, float y, float z, float width, float height, unsigned int value);
void menu_draw_pulse_panel(float x, float y, float z, float width, float height, unsigned int value);
void menu_draw_dpad_arrows(float x, float y, float z, float size, int pressed);

/* The blocks under `if (0)` make no code: they only weigh on the register allocator. */

/* Input test page: tries out both rows of the pressed page and draws the four areas. */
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
    if ((held & 0x140) == 0x100)
        mode = 0;
    else if ((held & 0x140) == 0x40)
        mode = 1;
    else
        mode = 2;
    item += mode * 2;
    moved = 0;
    if (pressed & 0x8000) {
        step = mode * 2 + 15;
        option_reset_item(step);
        option_reset_item(step + 1);
        sound_play_se(3, 38, 0, 0);
        g_system_settings_changed |= 1;
    } else {
        if (mode < 2 && (pressed & 0x140))
            sound_play_se(3, 16, 0, 0);
        if (repeat & 0x800)
            step = -1;
        else if (repeat & 0x400)
            step = 1;
        else
            step = 0;
        if (step) {
            if (option_item_can_step(item, step)) {
                option_item_step(item, step);
                sound_play_se(3, 35, 0, 3);
                if (step == 1)
                    moved = 0x400;
                else
                    moved = 0x800;
            } else
                sound_play_se(3, 50, 0, 3);
            g_system_settings_changed |= 1;
        }
        if (repeat & 0x2000)
            step = -1;
        else if (repeat & 0x1000)
            step = 1;
        else
            step = 0;
        if (step) {
            other = item + 1;
            if (option_item_can_step(other, step)) {
                if (0) { item->unk_00[0] = 0; } /* SHC regalloc barrier */
                option_item_step(other, step);
                sound_play_se(3, 36, 0, 4);
                if (step == 1)
                    moved |= 0x1000;
                else
                    moved |= 0x2000;
            } else
                sound_play_se(3, 50, 0, 4);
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
            color = 0xC0F00000;
        else
            color = 0xC0808000;
        menu_draw_pulse_outline(x, y, 0.01f * 1.2f, width, height, color);
        if (i == 0)
            text_printf_centered(x, y - 8.0f, g_button_y_glyph_text);
        else if (i == 1)
            text_printf_centered(x, y - 8.0f, g_button_a_glyph_text);
        if (i == mode) {
            color = 0xA0008080;
            menu_draw_pulse_panel(x - width / 2.0f, y - height / 2.0f, 0.01f * 1.1f, width, height, color);
            menu_draw_dpad_arrows(x, y, 1562.5f, 40.0f, moved);
        } else if (i != 3)
            menu_draw_arrows(x, y, 1562.5f, 40.0f, 8.0f, 16.0f, 0, 15, 0xE0E0E000);
        area++;
        if (0) { area++; area++; area++; area++; area++; } /* SHC regalloc barrier */
        if (0) { g_system_settings_changed = i; }
    }
    text_printf(g_option_color_fmt, 7);
    text_printf_centered(320.0f, 288.0f, g_default_setting_start_text, 0xFF7070E0);
    text_printf_centered(320.0f, 308.0f, g_display_adjust_exit_text, 0xFF7070E0);
    option_set_help_line(0, mode + 59, 0xFFE8E8E8);
    option_set_help_line(1, mode + 68, 0xFFE8E8E8);
    hud_draw();
    return 0;
}

typedef struct { float x, y, z, w; } Vec4;

extern int g_system_tick;
extern void render_line_gradient(Vec4 *a, Vec4 *b, unsigned int color_a, unsigned int color_b, unsigned int mode, int size);

/* The outline of a box, four units thick, pulsing with the frame counter. */
void menu_draw_pulse_outline(float x, float y, float z, float width, float height, unsigned int value)
{
    register Color *tint;
    register float alpha;
    Vec4 *b;
    Color color;
    float bottom;
    Vec4 v[2];
    float half;
    float left;
    unsigned int flat;
    float level;
    float c;
    float s;
    register float right;
    float four;
    Vec4 *a;
    float top;

    tint = &color;
    tint->value = value;
    alpha = tint->c.a;
    fsca(g_system_tick << 8, &s, &c);
    level = s < 0.0f ? -s : s;
    alpha *= level;
    tint->c.a = alpha;
    a = v;
    b = a + 1;
    width *= 0.5f;
    if (0) { y++; } /* SHC regalloc barrier */
    height *= 0.5f;
    left = x - width;
    four = 4.0f;
    a->z = b->z = z;
    a->w = b->w = 0.0f;
    a->x = left;
    top = -height + y;
    if (0) { top = z; } /* SHC regalloc barrier */
    x += width;
    right = x - four;
    a->y = top;
    b->x = right;
    b->y = top;
    render_line_gradient(a, b, flat, flat = tint->value, 0x94000000, 4);
    a->y = bottom = y + height - four;
    b->y = bottom;
    render_line_gradient(a, b, flat, flat = tint->value, 0x94000000, 4);
    a->x = left;
    a->y = top;
    b->x = left;
    b->y = bottom;
    render_line_gradient(a, b, flat, flat = tint->value, 0x94000000, 4);
    a->x = right;
    b->x = right;
    render_line_gradient(a, b, flat, flat = tint->value, 0x94000000, 4);
    if (0) { a->x = four; a->x = top; a->x = right; a->x = right; } /* SHC regalloc barrier */
}

typedef struct { float x, y, width, height, z; } Box;

typedef struct { int unk_00[4]; } Corners;

extern unsigned int g_effect_hsv_color;     /* the colour render_set_color_from_hsv made */
extern Corners g_panel_corner_flags;
extern float log10f(float value);
extern void render_set_color_from_hsv(int hue, int saturation, int value);
extern void render_gradient_box(Box *box, unsigned int *colors, int kind, unsigned int mode);
extern void menu_draw_gradient_box(Box *box, float radius, unsigned int *colors, Corners *corners);

/* Eight bars of a spectrum, one per octave of levels. */
void sound_test_draw_spectrum(float *levels, float x, float y, register float z, float width, float height)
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
    band = 8;
    shade = colors;
    x -= width / 2.0f;
    y += height / 2.0f;
    at->z = z;
    render_set_color_from_hsv(64, 29, 192);
    shade[2] = shade[3] = g_effect_hsv_color | 0xC0000000;
    inner = step - 4.0f;
    for (i = 0; i < 8; i++) {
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
        render_set_color_from_hsv((int)(64.0f - v * 64.0f), 29, 192);
        shade[0] = shade[1] = g_effect_hsv_color | 0xC0000000;
        render_gradient_box(at, shade, 2, 0x84000000);
        x += step;
        band *= 2;
    }
}

/* A rounded panel that pulses with the frame counter. */
void menu_draw_pulse_panel(float x, float y, float z, float width, float height, unsigned int value)
{
    Color color;
    register Color colors[9];
    float s;
    float c;
    float g;
    float r;
    register float level;
    Box box;
    register Color *tint;
    Box *at;
    Color *shade = colors;
    float b;

    tint = &color;
    tint->value = value;
    r = tint->c.r;
    g = tint->c.g;
    b = tint->c.b;
    fsca(g_system_tick << 8, &s, &c);
    level = s < 0.0f ? -s : s;
    r *= level;
    g *= level;
    b *= level;
    tint->c.r = r;
    tint->c.g = g;
    tint->c.b = b;
    shade[8].value = tint->value;
    r *= 0.25f;
    g *= 0.25f;
    if (0) r = r; /* SHC regalloc barrier */
    b *= 0.25f;
    tint->c.r = r;
    tint->c.g = g;
    tint->c.b = b;
    shade[4] = shade[5] = shade[6] = shade[7] = *tint;
    shade[1].value = 0xFFE0E0E0;
    shade[3].value = 0xFFD0D0D0;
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

#define TEN(x) x; x; x; x; x; x; x; x; x; x

/* The four arrows of a direction pad; the ones pressed are drawn bright. */
void menu_draw_dpad_arrows(float x, float y, float z, float size, int pressed)
{
    Color color;
    Color shade[2][4];
    Vec4 v[4];
    register Vec4 *d;
    register Vec4 *b;
    register Vec4 *a;
    register Vec4 *c;
    register Color *light;
    Color *dark;
    float top, left, right, bottom;
    float side;
    float f1, f2, f3, f4;           /* f, g and j: only in dead code */
    float g1, g2, g3, g4, g5, g6;
    int j1, j2, j3;
    register float inner;
    register float wide;
    register float edge;
    register Color *first;
    register Color *second;

    if (0) color.c.a = 1; /* SHC regalloc barrier */
    color.c.b = color.c.g = color.c.r = color.c.a = 0xE0;
    light = shade[0];
    light[0] = light[1] = light[2] = light[3] = color;
    color.c.a = 0xE0;
    color.c.r = 0xE0;
    color.c.g = 0;
    color.c.b = 0;
    dark = light + 4;
    *dark = light[5] = light[6] = light[7] = color;
    a = v;
    b = a + 1;
    c = a + 2;
    d = a + 3;
    a->z = b->z = c->z = d->z = z;
    wide = 4.0f;
    inner = size - 16.0f;
    if (pressed & 0x2000)
        first = light;
    else
        first = dark;
    if (pressed & 0x1000)
        second = light;
    else
        second = dark;
    if (0) { g1 = a->x; a->y = g1; } /* SHC regalloc barrier */
    if (0) { g2 = a->x; a->y = g2; }
    if (0) { g3 = a->x; a->y = g3; }
    if (0) { g4 = a->x; a->y = g4; }
    if (0) { g5 = a->x; a->y = g5; }
    if (0) { g6 = a->x; a->y = g6; }
    if (0) { j1 = light->value; light->value = j1; }
    if (0) { j2 = light->value; light->value = j2; }
    if (0) { j3 = light->value; light->value = j3; }
    if (0) { y++; y++; y++; y++; }
    if (0) { size++; size++; }
    if (0) { wide++; }
    if (0) {
        TEN(a++); TEN(a++); TEN(a++); TEN(a++); TEN(a++); TEN(a++);
        TEN(a++); TEN(a++); TEN(a++); TEN(a++); TEN(a++); a++;
        a++; a++; a++; a++; a++; a++;
        a++;
    }
    if (0) { pressed++; }
    left = x - wide;
    a->x = left;
    edge = y - inner;
    a->y = edge;
    right = x + wide;
    b->x = right;
    b->y = edge;
    c->x = left;
    top = y - wide;
    c->y = top;
    d->x = right;
    d->y = top;
    render_fill_polygon(4, a, first, 2, 0x84000000);
    side = y + inner;
    a->y = side;
    b->y = side;
    bottom = y + wide;
    c->y = bottom;
    d->y = bottom;
    render_fill_polygon(4, a, second, 2, 0x84000000);
    a->x -= wide;
    b->x += wide;
    c->x = x;
    c->y = y + size;
    render_fill_polygon(3, a, second, 2, 0x84000000);
    a->y = edge;
    b->y = edge;
    c->y = y - size;
    render_fill_polygon(3, a, first, 2, 0x84000000);
    if (pressed & 0x800)
        first = light;
    else
        first = dark;
    if (pressed & 0x400)
        second = light;
    else
        second = dark;
    a->y = top;
    edge = x - inner;
    a->x = edge;
    b->y = bottom;
    b->x = edge;
    c->y = top;
    c->x = left;
    d->y = bottom;
    d->x = left;
    render_fill_polygon(4, a, first, 2, 0x84000000);
    side = x + inner;
    a->x = side;
    b->x = side;
    c->x = right;
    d->x = right;
    render_fill_polygon(4, a, second, 2, 0x84000000);
    if (0) { f1 = a->x; a->y = f1; } /* SHC regalloc barrier */
    if (0) { f2 = a->x; a->y = f2; }
    if (0) { f3 = a->x; a->y = f3; }
    if (0) { f4 = a->x; a->y = f4; }
    a->y -= wide;
    b->y += wide;
    c->y = y;
    c->x = x + size;
    render_fill_polygon(3, a, second, 2, 0x84000000);
    a->x = edge;
    b->x = edge;
    c->x = x - size;
    render_fill_polygon(3, a, first, 2, 0x84000000);
}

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
extern char g_option_string_fmt[], g_option_value_fmt[], g_pad_popup_text_style[], g_pad_popup_player_fmt[], g_pad_popup_vibration_fmt[], g_pad_popup_cancel_fmt[];
extern char g_pad_config_missing_button_text[], g_pad_popup_default_text_standard_pad[], g_pad_popup_default_text_alternate_pad[], g_pad_popup_title_text[];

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
#define WRAP(to, v, b) { int hi = b; v += to; to = v < zero ? hi : v > hi ? zero : v; }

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
    int is_cpu;
    unsigned char pad_5c18[0x7f60 - 0x5c18];
    int vibration_inc;
    int vibration_freq;
    int vibration_frames;
} VibratingFighter;

extern HelpState g_help_state;

typedef struct { char unk_00, unk_01, inc, freq, unk_04; } VibParam;

extern int g_match_scene;
extern int pdVibMxStart(int port, VibParam *param);

void pad_config_popup_open(void)
{
    register int idx = g_system.side;
    Setup *s = &g_pad_config[idx];
    Page *p;
    unsigned char *dst;
    unsigned char *src;
    int i;

    s->last = s->kind = -1;
    s->row = 0;
    p = menu_window_get();
    p->flags |= 1;
    src = input_get_button_layout(idx, 0, 3);
    dst = s->keys[0];
    for (i = 0; i < 8; i++) {
        *dst++ = *src++;
    }
    src = input_get_button_layout(idx, 1, 3);
    dst = s->keys[1];
    for (i = 0; i < 8; i++) {
        *dst++ = *src++;
    }
    g_help_state.color = 0xa0000000;
    g_help_state.x = 395.0f;
}

int vibration_find_port(VibratingFighter *f)
{
    register int ret = -1;
    int side = f->side;
    register Setup *s = &g_pad_config[side];

    if (s->noVibration == 0) {
        ret = g_player_ports[side];
        if (ret >= 0) {
            if (pdVibMxIsReady(ret * 6 + 2) != 0) {
                ret = ret * 6 + 2;
            } else if (pdVibMxIsReady(ret * 6 + 1) != 0) {
                ret = ret * 6 + 1;
            } else {
                s->noVibration = 1;
            }
        } else {
            s->noVibration = 1;
        }
    }
    return ret;
}

void vibration_cancel(VibratingFighter *f)
{
    f->vibration_frames = 0;
    vibration_stop_motor(f);
}

void vibration_stop_motor(void *f)
{
    int port = vibration_find_port((VibratingFighter *)f);
    if (0) { /* SHC regalloc barrier */
        pdVibMxStop(0);
    }
    if (port >= 0) {
        pdVibMxStop(port);
    }
}

#pragma inline(min, min1, max, max10, square)
static float min(float b, float a) { return a > b ? b : a; }
static float min1(float a) { a /= 50.0f; return a > 1.0f ? 1.0f : a; }
static float max(float a, float b) { return a > b ? a : b; }
static int max10(float a) { return a > 10.0f ? a : 10.0f; }
static float square(float x) { return x * x; }

void vibration_start(VibratingFighter *f, float power)
{
    float ten;
    int port;
    int freq;
    float t;
    VibParam param;
    float v;
    int inc;
    float scaled;
    float u;

    t = power / 50.0f > 1.0f ? 1.0f : power / 50.0f;
    port = vibration_find_port(f);
    if (g_match_scene != 23 && !f->is_cpu && port >= 0) {
        freq = f->vibration_freq = t * 20.0f + 39.0f;
        f->vibration_frames = t * 25.0f > 10.0f ? t * 25.0f : 10.0f;
        u = 1.0f - t;
        u = u * (u, u);
        u = 1.0f - u;
        inc = f->vibration_inc = u * 7.0f;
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

void vibration_update(VibratingFighter *f)
{
    if (f->vibration_frames && --f->vibration_frames == 0)
        vibration_stop_motor(f);
}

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
        if (*(unsigned char *)side & 128)
            open = 1;
    }
    return open;
}
/* The controller settings page. The `if (0)` lines emit no code: they only
   raise the register priority of the variables live there. */
void pad_config_popup_update(int id)
{
    Pads *pads;
    Page *page;
    register int side;
    Setup *s;
    register int port;
    register int kind;
    register unsigned int repeat;
    register unsigned int pressed;
    int ready;
    int mode;
    register unsigned char *keys;
    register int bad;
    int on;
    register int dir;
    register int next;
    register int row;
    register int i;
    register int n;
    register int to;
    int zero;
    unsigned char *k;
    register unsigned char *from;
    register unsigned int tint;
    char *text;
    int hue;
    register float x;
    register float y;
    float w;

    pads = &g_system;
    page = menu_window_get(id);
    if (page->state == 2) {
        side = pads->side;
        s = &g_pad_config[side];
        port = g_player_ports[side];
        if (port >= 0) {
            int type = pads->type[port];
            if (type == 5)
                kind = 2;
            else if (type & 0x80)
                kind = 1;
            else
                kind = 0;
        } else
            kind = -1;
        repeat = page->buttons->repeat;
        pressed = page->buttons->pressed;
        if (kind == -1) {
            menu_window_close(id);
            sound_play_se(3, 48, 0, 3);
        } else {
            if (kind != s->kind) {
                s->kind = kind;
                s->last = -1;
                s->row = 0;
            }
            if (pdVibMxIsReady(port * 6 + 1) || pdVibMxIsReady(port * 6 + 2))
                ready = 1;
            else {
                ready = 0;
                s->noVibration = 1;
            }
            if (kind == 2) {
                mode = 4;
                keys = 0;
                bad = 0;
                for (i = 1; i < 7; i++)
                    g_pad_popup_row_enabled[i] = 0;
                on = 0;
                g_pad_popup_row_enabled[7] = ready;
                g_pad_popup_row_enabled[8] = 1;
            } else {
                mode = s->mode[kind];
                if (mode != 3) {
                    keys = input_get_button_layout(side, kind, mode);
                    on = bad = 0;
                } else {
                    keys = s->keys[kind];
                    bad = pad_config_store_keys(side, kind, keys);
                    on = 1;
                }
                for (i = 1; i < 7; i++)
                    g_pad_popup_row_enabled[i] = on;
                if (0) { hue = g_help_text_enabled; g_help_text_enabled = hue + on; } /* SHC regalloc barrier */
                if (bad) {
                    on = 0;
                    g_pad_popup_row_enabled[7] = 0;
                    g_pad_popup_row_enabled[8] = 0;
                } else {
                    on = 1;
                    g_pad_popup_row_enabled[7] = ready;
                    g_pad_popup_row_enabled[8] = 1;
                }
            }
            g_pad_popup_row_enabled[0] = on;
            if (repeat & 0x2000)
                dir = -1;
            else if (repeat & 0x1000)
                dir = 1;
            else
                dir = 0;
            if (dir) {
                next = s->row + dir;
                if (bad && (next == 0 || next == 7))
                    sound_play_se(3, 50, 0, 0);
                else
                    sound_play_se(3, 35, 0, 3);
            }
            row = s->row;
            for (;;) {
                row += dir;
                row = row < 0 ? 8 : row > 8 ? 0 : row;
                if (g_pad_popup_row_enabled[row])
                    break;
                if (!dir)
                    dir = 1;
            }
            s->row = row;
            if (repeat & 0x800)
                next = -1;
            else if (repeat & 0x400)
                next = 1;
            else
                next = 0;
            zero = 0;
            to = row - 1;
            if (kind == 0 && to >= 2)
                to += to / 2;
            if (next) {
                switch (s->row) {
                case 0:
                    WRAP(s->mode[kind], next, 3);
                    sound_play_se(3, 36, 0, 4);
                    break;
                case 7:
                    WRAP(s->noVibration, next, 1);
if (0) s->mode[kind]++; /* SHC regalloc barrier */
                    sound_play_se(3, 36, 0, 4);
                    break;
                case 8:
                    break;
                default:
                    WRAP(s->keys[kind][to], next, 11);
                    sound_play_se(3, 36, 0, 4);
                    break;
                }
            }
            if (s->row < 7 && mode == 3 && (pressed & 0x100)) {
                input_reset_custom_layout(side, kind);
                from = input_get_button_layout(side, kind, 3);
                k = s->keys[kind];
                for (i = 0; i < 8; i++)
                    *k++ = *from++;
                if (side == 0)
                    sound_play_se(3, 37, 0, 5);
                else
                    sound_play_se(3, 38, 0, 6);
            }
            if (kind != 2)
                input_apply_button_layout(side, kind, mode);
            x = 320.0f;
            text_reset();
            text_printf(g_pad_popup_text_style, 1.1f, 2, 7, page->z * 1.3f);
            w = 52.0f;
            text_printf_centered(x, w, g_pad_popup_title_text);
            w = 68.0f;
            text_printf_centered(x, w, g_pad_popup_player_fmt, 0xfff59eb9, side + 1);
            for (y = 120.0f, n = i = 0; i < 9; i++) {
                if (i == row) {
                    text_printf(&g_option_row_style, 240, 0xffe0e000, 1.1f);
                    menu_draw_pulse_panel(182.0f, y - 4.0f, page->z * 1.1f, 276.0f, 24.0f, 0xc0008080);
                } else if (!g_pad_popup_row_enabled[i]) {
                    if (i == 7)
                        text_printf(&g_option_row_style, 224, 0xffe01040, 1.0f);
                    else
                        text_printf(&g_option_row_style, 224, 0xc080e0a0, 1.0f);
                } else
                    text_printf(&g_option_row_style, 224, 0xffe0e0e0, 1.0f);
                if (i == 0) {
                    text = g_pad_config_type_labels[mode];
                    text_printf_centered(x, y, g_option_string_fmt, text);
                    if (i == row) {
                        w = strlen(text) * 14 * 1.1f + 4.0f;
                        menu_draw_arrows(x, y + 8.0f, page->z * 1.2f, w, 10.0f, 8.0f, pressed, 12, 0xe0e00000);
                        if (mode == 3)
                            option_set_help(51, 0xffe8e8e8);
                        else {
                            option_set_help_line(0, 41, 0xffe8e8e8);
                            option_set_help_line(1, mode + 43, 0xffe8e8e8);
                        }
                    }
                    y += 8.0f;
                } else if (i == 7) {
                    text_printf(g_pad_popup_vibration_fmt, 220.0f, y);
                    if (!ready)
                        tint = 0xffe01040;
                    else if (s->noVibration && g_pad_popup_row_enabled[row])
                        tint = 0xff20e020;
                    else
                        tint = 0xffe0e0e0;
                    text_printf_centered(410.0f, y, g_option_value_fmt, tint, g_vibration_yes_no_labels[s->noVibration]);
                    if (i == row && g_pad_popup_row_enabled[row]) {
                        menu_draw_arrows(410.0f, y + 8.0f, page->z * 1.2f, 48.0f, 10.0f, 8.0f, pressed, 12, 0xe0e00000);
                        option_set_help_line(0, 47, 0xffe8e8e8);
                        option_set_help_line(1, s->noVibration + 48, 0xffe8e8e8);
                    }
                } else if (i == 8) {
                    text_printf(g_pad_popup_cancel_fmt, 220.0f, y);
                    if (i == row)
                        option_set_help(52, 0xffe8e8e8);
                } else {
                    if (kind != 2) {
                        text_set_position(240.0f, y);
                        text_printf(g_pad_button_icon_texts[kind][n]);
                        text_printf_centered(380.0f, y, g_option_string_fmt, g_pad_action_labels[keys[n]]);
                        if (i == row && g_pad_popup_row_enabled[row]) {
                            w = strlen(g_pad_action_labels[keys[n]]) * 14 * 1.1f + 4.0f;
                            menu_draw_arrows(380.0f, y + 8.0f, page->z * 1.2f, w, 10.0f, 8.0f, pressed, 12, 0xe0e00000);
                            option_set_help(71, 0xffe8e8e8);
                        }
                        n = kind == 0 && (i == 2 || i == 4) ? n + 2 : n + 1;
                    }
                    if (i == 6)
                        y += 32.0f;
                }
                y += 24.0f;
            }
            if (bad && g_system.blink)
                text_printf_centered(x, 96.0f, g_pad_config_missing_button_text, 0xffe07010);
            menu_draw_pulse_outline(x, 220.0f, page->z * 1.08f, 260.0f, 186.0f, 0xc0808000);
            if (0) { /* SHC regalloc barrier */
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
            }
            if (mode == 3 && row < 7) {
                y = 302.0f;
                if (kind == 0)
                    text_printf_centered(x, y, g_pad_popup_default_text_standard_pad, 0xff7070e0);
                else
                    text_printf_centered(x, y, g_pad_popup_default_text_alternate_pad, 0xff7070e0);
                if (0) text_printf_centered(x, y, g_pad_popup_default_text_alternate_pad); /* SHC regalloc barrier */
            }
            if (0) { /* SHC regalloc barrier */
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
                hue = g_help_text_enabled;
                g_help_text_enabled = hue;
            }
            if ((!bad && (pressed & 0x20)) || (s->row == 8 && (pressed & 0x240))) {
                menu_window_close(id);
                sound_play_se(3, 48, 0, 3);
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

typedef struct { int value; } Offset;
typedef struct { int v[2]; } Two;
typedef union { int v[4]; Offset o[4]; } Four;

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

int pad_config_open(void)
{
    register Work *work;
    register char *memory;
    register Surface *texture;
    register Message *message;
    register Setup *slot;
    unsigned int i;
    register int n;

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
    menu_message_init(message, 4, work->wave, 0, 160.0f, 398.0f, 0xFFE0E0E0, 1);
    menu_message_init(message + 1, 5, work->wave, 0, 160.0f, 422.0f, 0xFFE0E0E0, 1);
    menu_message_init(message + 2, 6, work->wave, 0, 480.0f, 398.0f, 0xFFE0E0E0, 1);
    menu_message_init(message + 3, 7, work->wave, 0, 480.0f, 422.0f, 0xFFE0E0E0, 1);
    slot = g_pad_config;
    for (n = 2; n > 0; n--, slot++) {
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
    g_camera_state.mode = 23;
    g_camera_state.distance = 0.5666f;
    g_camera_state.pitch = 0.075f;
    g_camera_state.unk_A8 = 0.0f;
    g_camera_state.yaw = 0.0f;
    g_camera_state.x = 0.0f;
    g_camera_state.y = 0.94f;
    g_camera_state.z = 0.0f;
}
