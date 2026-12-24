/* @unit 8c0642e0-8c064874 -round=zero -speed */
/* Loads the fonts; also reads numbers out of a text. */
#include "game/sc_ui_defs.h"

typedef struct {
    int uv[4];
} Glyph;
typedef struct {
    Glyph *glyphs;
    unsigned char *text;
    unsigned short w, h, x, y;
    unsigned char cols, gapX, gapY, flags;
} Font;
extern int render_pack_uv16(float, float);

/* Fills in the texture corners of each glyph on a font sheet.  text is the list
 * of characters in sheet order, or a plain count of consecutive characters. */
void texture_build_glyph_uvs(Font *font, float texW, float texH)
{
    int column;
    int gapX;
    int gapY;
    unsigned char *chars = font->text;
    Glyph *base = font->glyphs;
    unsigned height;
    int x;
    int y;
    unsigned code;
    int swap;
    unsigned width;
    int count = 0;
    int flags;
    register Glyph *glyph;
    int caseBits;
    int cols;

    if ((unsigned)chars < 1024) {
        count = (int)chars;
        chars = 0;
    }
    x = font->x;
    y = font->y;
    column = 0;
    width = font->w;
    height = font->h;
    cols = font->cols;
    gapX = font->gapX;
    gapY = font->gapY;
    flags = font->flags;
    swap = flags & 0xf0;
    caseBits = flags & 15;
    if (chars)
        code = *chars;
    else
        code = 0;
    while ((chars && code) || count > 0) {
        glyph = &base[code];
        glyph->uv[0] = render_pack_uv16(x / texW, y / texH);
        glyph->uv[1] = render_pack_uv16((x + width) / texW, y / texH);
        if (!swap) {
            glyph->uv[2] = render_pack_uv16((x + width) / texW, (y + height) / texH);
            glyph->uv[3] = render_pack_uv16(x / texW, (y + height) / texH);
        } else {
            glyph->uv[2] = render_pack_uv16(x / texW, (y + height) / texH);
            glyph->uv[3] = render_pack_uv16((x + width) / texW, (y + height) / texH);
        }
        /* Lower case shares the upper case glyphs. */
        if (caseBits == 0 && code >= 'A' && code <= 'Z') {
            register Glyph *lower = glyph + 32;
            *lower = *glyph;
        }
        x += gapX + width;
        column++;
        if (column == cols) {
            column = 0;
            y += gapY + height;
            x = font->x;
        }
        if (chars) {
            code = *++chars;
        } else {
            count--;
            code++;
        }
    }
}

typedef struct {
    int unk_00[2];
    unsigned address;
    int unk_0C[4];
    unsigned base;
    int unk_20[2];
} Surface;
typedef struct {
    char unk_00[60];
    short w, h;
    char texels[4];
} Texture;
extern Texture *g_work_ram;
typedef struct {
    Surface surface;
    int unk_28[3];
    unsigned address;
} Sheet;
extern Surface g_font_surface;
extern Sheet g_title_logo_sheet;
extern unsigned g_font_texture_word, g_palette_dirty_banks;
extern unsigned short g_font_palettes[], g_font_base_palette[];
extern Font g_font_table[6];
extern Glyph g_font_medium_glyph_uvs[], g_font_digit_glyph_uvs[];
extern char g_font_texture_lz[], g_font_sheet_texture_lz[];
extern void lz_decompress(char *, Texture *), texture_set_page(int),
    texture_alloc_surface(Surface *, int, int, int);
extern void kmLoadTexture(Surface *, void *, int, int),
    kmCreateTextureSurface(Surface *, int, int, int), kmSetPaletteMode(int);
extern int kmQueryFinishLastTextureDMA(void);
extern void palette_load(unsigned short *, unsigned, unsigned, unsigned);

/* Loads the font sheet and its palette, and works out the texture corners of the six fonts. */
void text_load_fonts(void)
{
    Surface *surface = &g_font_surface;
    unsigned short *to, *palette, *from;
    Sheet *sheet;
    Texture *texture = g_work_ram;
    unsigned short colors[16];
    int font;
    char unused[88];
    unsigned short i;
    if (texture) {
        lz_decompress(g_font_texture_lz, texture);
        texture_set_page(-999);
        texture_alloc_surface(surface, texture->w << 2, texture->h, SC_TEXTURE_PALETTE_4BIT);
        kmLoadTexture(surface, texture->texels, 0, 0);
        while (kmQueryFinishLastTextureDMA())
            ;
        sheet = &g_title_logo_sheet;
        lz_decompress(g_font_sheet_texture_lz, texture);
        kmCreateTextureSurface(&sheet->surface, 512, 512, SC_TEXTURE_PALETTE_4BIT);
        kmLoadTexture(&sheet->surface, texture->texels, 0, 0);
        sheet->address = sheet->surface.address | ((sheet->surface.base >> 3) & SC_TCW_ADDRESS);
        while (kmQueryFinishLastTextureDMA())
            ;
    }
    g_font_texture_word = surface->address | ((surface->base >> 3) & SC_TCW_ADDRESS);
    g_palette_dirty_banks = 0;
    kmSetPaletteMode(0);
    palette_load(g_font_palettes, 16, 240, SC_PALETTE_OPAQUE);
    palette_load(palette = g_font_base_palette, 0, 16, SC_PALETTE_OPAQUE), from = palette;
    colors[0] = 0;
    colors[1] = 0;
    from += 2;
    to = &colors[2];
    for (i = 2; i < 16; i++) {
        *to = *from++, to++;
    }
    palette_load(colors, 224, 16, 0);
    for (font = 0; font < 6; font++)
        texture_build_glyph_uvs(&g_font_table[font], 512.0f, 512.0f);
    g_font_medium_glyph_uvs[123] = g_font_medium_glyph_uvs[40];
    g_font_digit_glyph_uvs[123] = g_font_digit_glyph_uvs[40];
    g_font_digit_glyph_uvs[125] = g_font_digit_glyph_uvs[41];
}

/* Reads a decimal number and moves the pointer past it and a slash. */
float text_parse_float(char **text)
{
    register char *next = *text;
    register int digit;
    register float value = 0.0f, scale = 0.1f;
    register int point = 0, minus = 0;
    register unsigned char letter;
    do
        letter = *next++;
    while (letter <= ' ');
    for (;;) {
        digit = letter >= '0' && letter <= '9';
        if (digit) {
            if (!point)
                value = value * 10.0f + (float)(letter - '0');
            else {
                value += (float)(letter - '0') * scale, scale *= 0.1f;
            }
        } else if (letter == '-')
            minus = 1;
        else if (letter == '.')
            point = 1;
        else
            break;
        letter = *next++;
    }
    if (minus)
        value = -value;
    if (letter != '/')
        next--;
    *text = next;
    return value;
}

/* Reads a whole number and moves the pointer past it and a slash. */
int text_parse_int(char **text)
{
    char *next = *text;
    int value = 0;
    unsigned letter;
    do
        letter = *next++;
    while (letter - 1 < 32);
    while (letter == '-' || (letter >= '0' && letter <= '9')) {
        if (letter != '-')
            value = value * 10 + letter - '0';
        else
            value = -value;
        letter = *next++;
    }
    if (letter != '/')
        next--;
    *text = next;
    return value;
}
