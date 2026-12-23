/* @unit 8c0642e0-8c064874 -round=zero -speed */

typedef struct { int uv[4]; } Glyph;
typedef struct {
    Glyph *glyphs;
    unsigned char *text;
    unsigned short w, h, x, y;
    unsigned char cols, gapX, gapY, flags;
} Font;
extern int render_pack_uv16(float, float);

/* Fills in the texture corners of each glyph on a font sheet.  text is the list
 * of characters in sheet order, or a plain count of consecutive characters. */
void texture_build_glyph_uvs(Font *f, float texW, float texH)
{
    int col;
    int gapX;
    int gapY;
    unsigned char *chars = f->text;
    Glyph *base = f->glyphs;
    unsigned h;
    int x;
    int y;
    unsigned ch;
    int swap;
    unsigned w;
    int count = 0;
    int flags;
    register Glyph *g;
    int caseBits;
    int cols;

    if ((unsigned)chars < 1024) {
        count = (int)chars;
        chars = 0;
    }
    x = f->x;
    y = f->y;
    col = 0;
    w = f->w;
    h = f->h;
    cols = f->cols;
    gapX = f->gapX;
    gapY = f->gapY;
    flags = f->flags;
    swap = flags & 0xf0;
    caseBits = flags & 15;
    if (chars) ch = *chars;
    else ch = 0;
    while ((chars && ch) || count > 0) {
        g = &base[ch];
        g->uv[0] = render_pack_uv16(x / texW, y / texH);
        g->uv[1] = render_pack_uv16((x + w) / texW, y / texH);
        if (!swap) {
            g->uv[2] = render_pack_uv16((x + w) / texW, (y + h) / texH);
            g->uv[3] = render_pack_uv16(x / texW, (y + h) / texH);
        } else {
            g->uv[2] = render_pack_uv16(x / texW, (y + h) / texH);
            g->uv[3] = render_pack_uv16((x + w) / texW, (y + h) / texH);
        }
        /* Lower case shares the upper case glyphs. */
        if (caseBits == 0 && ch >= 'A' && ch <= 'Z') {
            register Glyph *lower = g + 32;
            *lower = *g;
        }
        x += gapX + w;
        col++;
        if (col == cols) {
            col = 0;
            y += gapY + h;
            x = f->x;
        }
        if (chars) {
            ch = *++chars;
        } else {
            count--;
            ch++;
        }
    }
}

typedef struct { int unk_00[2]; unsigned address; int unk_0C[4]; unsigned base; int unk_20[2]; } Surface;
typedef struct { char unk_00[60]; short w, h; char texels[4]; } Texture;
extern Texture *g_work_ram;
typedef struct { Surface surface; int unk_28[3]; unsigned address; } Sheet;
extern Surface g_font_surface;
extern Sheet g_title_logo_sheet;
extern unsigned g_font_texture_word, g_palette_dirty_banks;
extern unsigned short g_font_palettes[], g_font_base_palette[];
extern Font g_font_table[6];
extern Glyph g_font_medium_glyph_uvs[], g_font_digit_glyph_uvs[];
extern char g_font_texture_lz[], g_font_sheet_texture_lz[];
extern void lz_decompress(char *, Texture *), texture_set_page(int), texture_alloc_surface(Surface *, int, int, int);
extern void kmLoadTexture(Surface *, void *, int, int), kmCreateTextureSurface(Surface *, int, int, int), kmSetPaletteMode(int);
extern int kmQueryFinishLastTextureDMA(void);
extern void palette_load(unsigned short *, unsigned, unsigned, unsigned);

/* Loads the font sheet and its palette, and works out the texture corners of the six fonts. */
void text_load_fonts(void)
{
    Surface *a = &g_font_surface;
    unsigned short *to, *q, *from;
    Sheet *b;
    Texture *t = g_work_ram;
    unsigned short colors[16];
    int n;
    char un[88];
    unsigned short i;
    if (t) {
        lz_decompress(g_font_texture_lz, t);
        texture_set_page(-999);
        texture_alloc_surface(a, t->w << 2, t->h, 1280);
        kmLoadTexture(a, t->texels, 0, 0);
        while (kmQueryFinishLastTextureDMA()) ;
        b = &g_title_logo_sheet;
        lz_decompress(g_font_sheet_texture_lz, t);
        kmCreateTextureSurface(&b->surface, 512, 512, 1280);
        kmLoadTexture(&b->surface, t->texels, 0, 0);
        b->address = b->surface.address | ((b->surface.base >> 3) & 0x1fffff);
        while (kmQueryFinishLastTextureDMA()) ;
    }
    g_font_texture_word = a->address | ((a->base >> 3) & 0x1fffff);
    g_palette_dirty_banks = 0;
    kmSetPaletteMode(0);
    palette_load(g_font_palettes, 16, 240, 0x18000);
    palette_load(q = g_font_base_palette, 0, 16, 0x18000),
    from = q;
    colors[0] = 0; colors[1] = 0; from += 2; to = &colors[2];
    for (i = 2; i < 16; i++) { *to = *from++, to++; }
    palette_load(colors, 224, 16, 0);
    for (n = 0; n < 6; n++) texture_build_glyph_uvs(&g_font_table[n], 512.0f, 512.0f);
    g_font_medium_glyph_uvs[123] = g_font_medium_glyph_uvs[40];
    g_font_digit_glyph_uvs[123] = g_font_digit_glyph_uvs[40];
    g_font_digit_glyph_uvs[125] = g_font_digit_glyph_uvs[41];
}

/* Reads a decimal number and moves the pointer past it and a slash. */
float text_parse_float(char **text)
{
    register char *p = *text;
    register int digit;
    register float value = 0.0f, scale = 0.1f;
    register int point = 0, minus = 0;
    register unsigned char c;
    do c = *p++; while (c <= ' ');
    for (;;) {
        digit = c >= '0' && c <= '9';
        if (digit) {
            if (!point) value = value * 10.0f + (float)(c - '0');
            else { value += (float)(c - '0') * scale, scale *= 0.1f; }
        } else if (c == '-') minus = 1;
        else if (c == '.') point = 1;
        else break;
        c = *p++;
    }
    if (minus) value = -value;
    if (c != '/') p--;
    *text = p;
    return value;
}

/* Reads a whole number and moves the pointer past it and a slash. */
int text_parse_int(char **text)
{
    char *p = *text;
    int value = 0;
    unsigned c;
    do c = *p++; while (c - 1 < 32);
    while (c == '-' || (c >= '0' && c <= '9')) {
        if (c != '-') value = value * 10 + c - '0';
        else value = -value;
        c = *p++;
    }
    if (c != '/') p--;
    *text = p;
    return value;
}
