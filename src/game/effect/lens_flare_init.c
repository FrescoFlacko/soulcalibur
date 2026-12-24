/* @unit 8c08d0c0-8c08d7e0 -round=zero -speed */
/* The lens flare, at the start of a stage. */
#include "game/stage_task.h"
#include "game/sc_ui_defs.h"
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
typedef union {
    unsigned int value;
    struct {
        unsigned char blue, green, red, alpha;
    } part;
} Colour;
typedef struct {
    int sprite;
    Colour colour; /* 0x04 */
    float width, height; /* 0x08 */
    float along_x, along_y; /* 0x10 */
    int unk_18[2];
    float shrink_x, shrink_y; /* 0x20 */
    float wave_a, wave_b; /* 0x28 */
    float angle, spin; /* 0x30 */
    float depth; /* 0x38 */
    float glow; /* 0x3C */
} Element;
typedef struct {
    unsigned int word[8];
} Sprite;
typedef struct {
    int unk_00[3];
    int width, height;
    int unk_14[2];
    unsigned address;
    int unk_20[4];
    int flags;
    int unk_34[3];
} Image;
typedef struct {
    int unk_00[5];
    int palette[130];
    short width, height;
    int pixels[8];
} Picture;
typedef struct {
    Sprite sprite[6];
    Image *image[6]; /* 0xC0 */
    Element element[22]; /* 0xD8 */
    float glow; /* 0x658 */
} FlareData;
typedef struct {
    short unk_00[102];
    short unk_CC;
} View;
typedef struct {
    char unk_00[0x17AFE0];
    char texture_buffer[32];
} Textures;
extern Textures *g_work_ram;
extern View *g_current_stage;
extern FlareData *g_lens_flare;
extern Element g_lens_flare_elements[22];
extern int g_lens_flare_texture_archive;
extern Image g_texture_table[];
extern int g_stage_id;
extern int rand(void);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern int archive_get_entry(int *file, int index);
extern int lz_decompress(int from, Picture *to);
extern unsigned short scroll_load_texture(int width, int height, int kind, int one, int *pixels);
extern void palette_load(int *palette, int first, int count, int);
extern int texture_get_size_code(int size);

/* Sets up the lens flare: its elements, its six pictures and how strongly it glows on this stage.
   The `if (0)` lines emit no code; they only settle register ties. */
int lens_flare_init(int buffer)
{
    int i, next;
    Picture *to;
    Image *image;
    Sprite *sprite;
    int picture;
    float dim;

    if (g_current_stage->unk_CC <= 0)
        return buffer;
    g_lens_flare = (FlareData *)((buffer + SC_ALIGN_32) & ~SC_ALIGN_32);
    next = (int)(g_lens_flare + 1);
    i = 0;
    to = (Picture *)(((int)g_work_ram->texture_buffer & ~31) - ((int)&((Picture *)i)->pixels & 31) +
                     64);
    for (i = 0; i < 22; i++) {
        g_lens_flare->element[i] = g_lens_flare_elements[i];
        g_lens_flare->element[i].wave_a = rand_lfsr_unit();
        g_lens_flare->element[i].wave_b = RANDOM(1.0f);
    }
    if (0)
        rand(); /* SHC regalloc barrier */
    if (0)
        next = (int)g_lens_flare_elements; /* SHC regalloc barrier */
    if (0)
        next = g_stage_id; /* SHC regalloc barrier */
    for (i = 0; i < 6; i++) {
        lz_decompress(archive_get_entry(&g_lens_flare_texture_archive, i), to);
        {
            unsigned short id = scroll_load_texture(to->width * 2, to->height,
                                                    SC_TEXTURE_PALETTE_8BIT, 1, to->pixels);
            picture = id;
        }
        g_lens_flare->image[i] = image = &g_texture_table[picture];
        image->flags =
            texture_get_size_code(image->width) << 3 | texture_get_size_code(image->height);
        sprite = &g_lens_flare->sprite[i];
        sprite->word[0] = SC_PCW_SPRITE_OFFSET_COLOR;
        sprite->word[1] = 0xCC000000;
        sprite->word[2] = image->flags | 0x8491A0C0;
        sprite->word[3] = image->address >> 3 & SC_TCW_ADDRESS | 0x32000000;
        sprite->word[4] = SC_COLOR_WHITE;
        if (0) {
        } /* SHC regalloc barrier */
        sprite->word[5] = 0;
        if (i == 0)
            palette_load(to->palette, 256, 48, 0);
    }
    g_lens_flare->glow = 1.0f;
    if (g_stage_id == SC_STAGE_TAKAMATSU_CASTLE)
        g_lens_flare->glow = 0.9f;
    dim = 0.8f;
    if (g_stage_id == SC_STAGE_EURYDICE_SHRINE)
        g_lens_flare->glow = dim;
    if (g_stage_id == SC_STAGE_PROVING_GROUNDS)
        g_lens_flare->glow = 1.2f;
    if (g_stage_id == SC_STAGE_EMPERORS_GARDEN)
        g_lens_flare->glow = 0.6f;
    if (g_stage_id == SC_STAGE_COLOSSEUM)
        g_lens_flare->glow = dim;
    if (0)
        next = 256; /* SHC regalloc barrier */
    if (0)
        next = 256; /* SHC regalloc barrier */
    if (0)
        next = 0xA084000D; /* SHC regalloc barrier */
    return next;
}
