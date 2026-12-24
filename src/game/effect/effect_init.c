/* @unit 8c0c0a60-8c0c1426 -round=zero -speed */
/* Loads the effect textures, and the colour made from hue, saturation and brightness. */
#include "game/sc_ui_defs.h"

#define HUE_COUNT 192 /* six colour steps of 32 */
#define HUE_STEP 32
#define SATURATION_MAX 31
#define SV_SCALE 992 /* 31 * 32 */
#define SV_ROUND 496
#define WHITE_ALPHA 0x86000000

typedef struct {
    int unk_00[4];
    int red, green, blue; /* 0x10 */
} Light;
typedef struct {
    int unk_00[4];
    unsigned int color; /* 0x10 */
    int unk_14[26];
    char *work; /* 0x7C */
} Fog;
typedef struct {
    float m[16];
} Mtx;
typedef struct {
    char unk_000000[0x7AFE0];
    char file_buffer[0x210E40 - 0x7AFE0];
    char effect_buffer[1];
} Heap;
typedef struct {
    char unk_0000[0x5C0C];
    int side;
    char unk_5C10[0x5C30 - 0x5C10];
    int character; /* 0x5C30 */
    int unk_5C34;
    int costume; /* 0x5C38 */
} Player;

typedef struct {
    int count;
    int size;
} Entry;
typedef struct {
    int unk_00[2];
    int size;
    int unk_0C;
    Entry entry[4];
} Pack;
typedef struct {
    int unk_00[16];
} Texture;
typedef struct {
    int unk_00[10];
} EffectTexture;
typedef struct {
    char unk_00[60];
    short width, height;
    char data[1];
} Image;

extern Texture g_human_page_textures[];
extern char g_boss_texture_error_msg[];
extern void texture_set_human_page(int bank);
extern void lz_decompress(char *from, Image *to);
extern int texture_alloc_human_surface(Texture *texture, int width, int height, int format);
extern void debug_log_stub(char *format, ...);
extern int kmLoadTexture(void *texture, void *data, int unused_r6, int unused_r7);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define GRAY(x) ((x) << 24 | (x) << 16 | (x) << 8 | (x))

extern Light g_scratch_work;
extern Fog g_file_work;
extern Heap *g_work_ram;
extern char *g_effect_extra_buffer;
extern Mtx g_effect_scale_matrices[2];
extern unsigned int g_effect_hue_colors[];
extern unsigned int g_spark_fade_colors_last[], g_ground_burst_fade_colors_last[],
    g_trail_fade_colors_last[];
extern unsigned int g_flash_fade_colors_last[], g_pulse_fade_colors_last[],
    g_body_flame_fade_colors_last[];
extern int g_effect_work;
extern int g_effect_archive_files[];
extern EffectTexture g_effect_textures[];
extern int archive_add_from_memory(int id, int index, int *files, char *source);
extern Pack *archive_get_header(int id);
extern void effect_build_shape_tables(void);
extern void math_mtx_set_scale(Mtx *matrix, float w);
void effect_load_textures(char *file, Image *buffer);
void render_set_color_from_hsv(int hue, register int saturation, int value);

/* Load the effect textures and make the colour ramps. */
void effect_init(char *file, Image *buffer)
{
    register unsigned int *color;
    register Mtx *matrix;
    register unsigned char gray;
    register int level, step;
    register int i;
    int hue;

    g_file_work.work = g_work_ram->file_buffer;
    g_effect_extra_buffer = g_work_ram->effect_buffer;
    effect_load_textures(file, buffer);
    effect_build_shape_tables();
    matrix = g_effect_scale_matrices;
    math_mtx_set_scale(matrix, 1.0f);
    matrix++;
    math_mtx_set_scale(matrix, 1.0f);
    color = g_effect_hue_colors;
    for (hue = 0; hue < 256; hue = hue + 16) {
        render_set_color_from_hsv(hue, 4, 240);
        *color = g_file_work.color | WHITE_ALPHA;
        color++;
        render_set_color_from_hsv(hue, 14, 224);
        *color = g_file_work.color | WHITE_ALPHA;
        color++;
    }
    color = g_spark_fade_colors_last;
    level = 0xe8000;
    step = 0x707c;
    for (i = 32; i > 0; i--) {
        gray = level >> 12;
        *color = GRAY(gray);
        color--;
        level -= step;
    }
    color = g_ground_burst_fade_colors_last;
    level = 0xff000;
    step = 0x7ba2;
    for (i = 32; i > 0; i--) {
        gray = level >> 12;
        *color = GRAY(gray);
        color = color - 1;
        level -= step;
    }
    color = g_trail_fade_colors_last;
    level = 0xe0000;
    step = 0x3723;
    for (i = 64; i > 0; i--) {
        gray = level >> 12;
        *color = GRAY(gray);
        color = color - 1;
        level -= step;
    }
    color = g_flash_fade_colors_last;
    level = 0xe6000;
    step = 0x132aa;
    for (i = 0; i < 16; i++) {
        gray = level >> 12;
        *color = GRAY(gray);
        color--;
        if (i >= 8)
            level -= step;
        else
            level -= 0x2655;
    }
    color = g_pulse_fade_colors_last;
    step = 0x1cc00;
    level = step;
    for (i = 0; i < 16; i++) {
        gray = level >> 12;
        *color = GRAY(gray);
        color--;
        if (i < 8)
            level += step;
        else
            level -= step;
    }
    color = g_body_flame_fade_colors_last;
    level = 0xc6000;
    step = 0x31800;
    for (i = 32; i > 0; i--) {
        gray = level >> 12;
        *color = GRAY(gray);
        color--;
        level -= step;
        if (level <= 0)
            level = 0xc6000;
    }
}

/* Load the sixteen effect textures. */
void effect_load_textures(char *file, Image *buffer)
{
    Entry *entry;
    EffectTexture *texture;
    Image *image;
    int i;
    int size;

    g_effect_work = archive_add_from_memory(0, 1, g_effect_archive_files, file);
    entry = (Entry *)archive_get_header(g_effect_work);
    size = ((entry->count + 2) * 8 + SC_ALIGN_32) & ~SC_ALIGN_32;
    file += size;
    texture = g_effect_textures;
    entry += 2;
    for (i = 15; i > 0; i--) {
        lz_decompress(file, buffer);
        image = buffer;
        kmLoadTexture(texture, image->data, 0, 0);
        file += ABS(entry->size);
        entry++;
        texture++;
    }
    lz_decompress(file, buffer);
    image = buffer;
    kmLoadTexture(texture, (char *)image + 32, 0, 0);
    file += ABS(entry->size);
}

/* Load the four textures of a player's extra costume. */
void effect_load_boss_textures(Player *player, char *file, Image *buffer)
{
    Pack *pack;
    Entry *entry;
    Texture *texture;
    Image *image;
    int error;
    int i;

    if (player->character == SC_CHAR_INFERNO && player->costume == SC_COSTUME_EXTRA) {
        entry = (Entry *)file;
        file += ((Pack *)entry)->size;
        texture = g_human_page_textures;
        texture_set_human_page(player->side * 6 + 5);
        entry += 2;
        for (i = 0; i < 4; i++) {
            lz_decompress(file, buffer);
            image = buffer;
            error = texture_alloc_human_surface(texture, image->width * 4, image->height,
                                                SC_TEXTURE_PALETTE_4BIT);
            if (error)
                debug_log_stub(g_boss_texture_error_msg, error);
            kmLoadTexture(texture, image->data, 0, 0);
            file += ABS(entry->size);
            entry++;
            texture++;
        }
    }
}

/* Set the colour from a hue of 0 to 191 and a saturation and a brightness of 0 to 31. */
void render_set_color_from_hsv(int hue, register int saturation, int value)
{
    register int part;
    register int low;
    register int falling;
    Light *light;
    Fog *fog;

    hue = hue % HUE_COUNT;
    if ((hue >= 168) && (hue < 184))
        saturation /= 2;
    if (saturation <= 0)
        saturation = 0;
    if (saturation >= SATURATION_MAX)
        saturation = SATURATION_MAX;
    part = hue % HUE_STEP;
    low = (((SV_SCALE - (saturation * HUE_STEP)) * value) + SV_ROUND) / SV_SCALE;
    falling = (((SV_SCALE - (saturation * part)) * value) + SV_ROUND) / SV_SCALE;
    saturation = (((SV_SCALE - ((HUE_STEP - part) * saturation)) * value) + SV_ROUND) / SV_SCALE;
    fog = &g_file_work;
    light = &g_scratch_work;
    switch (hue / HUE_STEP) {
    case 0:
        light->red = value;
        light->green = saturation;
        light->blue = low;
        fog->color = ((((unsigned char)value) << 16) | (((unsigned char)saturation) << 8)) |
                     ((unsigned char)low);
        break;
    case 1:
        light->red = falling;
        light->green = value;
        light->blue = low;
        fog->color = ((((unsigned char)falling) << 16) | (((unsigned char)value) << 8)) |
                     ((unsigned char)low);
        break;
    case 2:
        light->red = low;
        light->green = value;
        light->blue = saturation;
        fog->color = ((((unsigned char)low) << 16) | (((unsigned char)value) << 8)) |
                     ((unsigned char)saturation);
        break;
    case 3:
        light->red = low;
        light->green = falling;
        light->blue = value;
        fog->color = ((((unsigned char)low) << 16) | (((unsigned char)falling) << 8)) |
                     ((unsigned char)value);
        break;
    case 4:
        light->red = saturation;
        light->green = low;
        light->blue = value;
        fog->color = ((((unsigned char)saturation) << 16) | (((unsigned char)low) << 8)) |
                     ((unsigned char)value);
        break;
    case 5:
        light->red = value;
        light->green = low;
        light->blue = falling;
        fog->color = ((((unsigned char)value) << 16) | (((unsigned char)low) << 8)) |
                     ((unsigned char)falling);
        break;
    }
}
