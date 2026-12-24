/* @unit 8c06cd40-8c06db40 @fill NOP -round=zero -speed */
#include "game/sc_ui_defs.h"

#define IMAGE_JPEG 0
#define IMAGE_TEXTURE 1 /* a file with texture data */

/* A texture's surface, as Kamui describes it. */
typedef struct {
    int kind, one;
    unsigned mode;
    int width, height;
    unsigned size; /* 0x14 */
    int flags;
    unsigned address; /* 0x1C */
    int unk_20, unk_24;
} Surface;
typedef struct {
    Surface surface;
    int unk_28[4];
    unsigned left;
    int unk_3C;
} Slot;
typedef struct {
    int unk_00[17];
    short count;
    short unk_46;
    int unk_48[455];
    Slot slot[1];
} SlotTable;
typedef struct {
    int unk_00[6];
    Slot own[2];
    Slot shared[4];
    int unk_198[4369];
} Player;
typedef struct {
    unsigned short count;
    short unk_02, unk_04, unk_06;
    unsigned mode; /* 0x08 */
    float x, y, z; /* 0x0C */
    float unk_18, unk_1C;
    float scale_x, scale_y; /* 0x20 */
    unsigned color;
    int unk_2C;
    char unk_30[0x3800];
    unsigned char grid[16][16];
} Sheet;
extern SlotTable g_render_state;
extern unsigned g_texture_page, g_texture_page_used;
extern unsigned g_texture_human_page, g_texture_human_page_used;
extern short g_texture_page_total, g_stage_texture_page_first;
extern Sheet g_scroll_plane;
extern int g_scroll_cells[];
extern Slot g_texture_page_slots[];
extern unsigned g_texture_format_bits[], g_texture_layout_bits[];
extern Player g_fighter_models[];
extern char k_msg_texture_page_error[], k_fmt_free_texture_pages_log[],
    k_msg_kanji_memory_too_large[], k_msg_human_texture_page_error[],
    k_msg_human_texture_page_over[];
extern void debug_log_stub(char *, ...);

/* Sets the slots before `first` empty and the ones from it full. */
void texture_reset_free_slots(int first)
{
    int i;
    Slot *slot = g_render_state.slot;
    for (i = 0; i < first; i++) {
        slot->left = 0;
        slot++;
    }
    for (i = first; i < g_render_state.count - 1; i++) {
        slot->left = slot->surface.size;
        slot++;
    }
}

/* Moves on to slot `first`; -999 is the last one. */
void texture_set_page(int first)
{
    int last = g_render_state.count;
    last--;
    if (first == -999) {
        Slot *slot;
        first = last;
        slot = g_render_state.slot + first;
        slot->left = slot->surface.size;
        goto end;
    }
    if ((unsigned)first >= (unsigned)last) {
        debug_log_stub(k_msg_texture_page_error, first);
        first = 0;
    }
    texture_reset_free_slots(first);
end:
    g_texture_page = first;
    g_texture_page_used = 0;
}

void texture_free_stage_pages(void)
{
    g_texture_page = g_stage_texture_page_first;
    g_texture_page_used = 0;
    g_scroll_plane.count = 0;
    texture_reset_free_slots(g_texture_page);
    debug_log_stub(k_fmt_free_texture_pages_log, g_texture_page, g_texture_page_total - 1);
}

void texture_free_all_pages(void)
{
    g_texture_page = 0;
    g_texture_page_used = 0;
    g_scroll_plane.count = 0;
    texture_reset_free_slots(g_texture_page);
}

#define FLAGS(mode, format)                                              \
    (((mode) == 0x40000000 ? 8 : 0) | ((mode) == 0x6000000 ? 16 : 0) |   \
     ((mode) == 0x28000000 ? 32 : 0) | ((mode) == 0x30000000 ? 32 : 0) | \
     (((format)&0x80000000) != 0) | ((mode) == 0 ? 4 : 0))

/* Finds room for a texture in the slots; -1 if there is none. */
int texture_alloc_surface(Surface *to, int width, int height, unsigned type)
{
    long format;
    int mode, step, rest, offset;
    long i;
    unsigned address;
    int left;
    unsigned free;
    long halved, start;
    unsigned size;
    Surface *out;
    unsigned order;
    Slot *slot;
    out = to;
    size = width;
    format = type >> 8 & 0xff;
    order = 0xff & type;
    if (5 == format || 6 == format)
        size >>= 2;
    else if (format == 7 || format == 8)
        size >>= 1;
    size = size * height * 2;
    if (!(1 & format)) {
        step = size >> 2;
        for (halved = width >> 1; 0 < halved; halved >>= 1) {
            size += step;
            step = (int)step >> 2;
            if (!step)
                step = 1;
        }
        rest = size & 31;
        size >>= 5;
        size <<= 5;
        if (rest)
            size += 32;
    }
    i = g_texture_page;
first: /* SHC loads &g_render_state again after a label */
    slot = &g_render_state.slot[i];
    address = slot->surface.address;
    left = slot->left;
    if (size > left) {
        start = i;
        do {
            i++;
            if ((unsigned)i >= g_render_state.count - 1)
                i = 0;
            slot = &g_render_state.slot[i];
            address = slot->surface.address;
            free = slot->left;
            left = free;
            if (left >= size)
                goto found;
        } while (i != start);
        return -1;
    }
found:
    offset = slot->surface.size - slot->left;
    slot->left -= size;
    format = g_texture_format_bits[format];
    mode = 0x7fffffff & format;
    out->kind = 2;
    out->one = 1;
    out->mode = format | g_texture_layout_bits[order];
    out->width = width;
    out->height = height;
    out->size = size;
    out->flags = FLAGS(mode, format);
    out->address = address + offset;
    out->unk_20 = 0;
    out->unk_24 = 0;
    g_texture_page = i;
    g_texture_page_used = size + offset;
    return 0;
}

/* The same at a given place in the last slots, which are 8 KB each. */
int texture_alloc_surface_at(Surface *out, int width, int height, unsigned type, unsigned place)
{
    unsigned format = type >> 8 & 0xff;
    unsigned order = type & 0xff;
    unsigned size = width;
    unsigned mode, step, rest, address;
    int halved, i;
    Slot *slot;
    if (format == 5 || format == 6)
        size >>= 2;
    else if (format == 7 || format == 8)
        size >>= 1;
    size = size * height * 2;
    if (!(format & 1)) {
        step = size >> 2;
        for (halved = width >> 1; halved > 0; halved >>= 1) {
            size += step;
            step = (int)step >> 2;
            if (!step)
                step = 1;
        }
        rest = size & 31;
        size >>= 5;
        size <<= 5;
        if (rest)
            size += 32;
    }
    i = place >> 13;
    place &= 0x1fff;
    if (0x2000 - place < size) {
        i++;
        place = 0;
        if (size > 0x2000) {
            debug_log_stub(k_msg_kanji_memory_too_large, size);
            return -1;
        }
    }
    slot = g_texture_page_slots + (14 - i);
    address = slot->surface.address;
    format = g_texture_format_bits[format];
    mode = format & 0x7fffffff;
    out->kind = 2;
    out->one = 1;
    out->mode = g_texture_layout_bits[order] | format;
    out->width = width;
    out->height = height;
    out->size = size;
    out->flags = FLAGS(mode, format);
    out->address = place + address;
    out->unk_20 = 0;
    out->unk_24 = 0;
    return 0;
}

void texture_set_human_page(unsigned bank)
{
    if (bank >= 12) {
        debug_log_stub(k_msg_human_texture_page_error, bank);
        bank = 0;
    }
    g_texture_human_page = bank;
    g_texture_human_page_used = 0;
}

void texture_reset_human_page(void)
{
    g_texture_human_page = 0;
    g_texture_human_page_used = 0;
}

/* The slot of a player's bank; there are six of them. */
Slot *texture_get_human_slot(int player, int bank)
{
    if (bank < 2)
        return &g_fighter_models[player].own[bank];
    else if (bank < 6)
        return &g_fighter_models[player].shared[bank - 2];
    else
        return 0;
}

/* Finds room for a texture in the players' banks. */
int texture_alloc_human_surface(Surface *to, int width, int height, unsigned type)
{
    unsigned i, player, format, order, size, mode, step, rest, address, limit, bank, used;
    int halved;
    unsigned across;
    Slot *slot;
    Surface *out;
    format = type >> 8 & 0xff;
    order = type & 0xff;
    out = to;
    across = width;
    if (format == 5 || format == 6)
        across >>= 2;
    else if (format == 7 || format == 8)
        across >>= 1;
    bank = g_texture_human_page;
    used = g_texture_human_page_used;
    size = across * height * 2;
    if (!(format & 1)) {
        step = size >> 2;
        for (halved = width >> 1; halved > 0; halved >>= 1) {
            size += step;
            step = (int)step >> 2;
            if (!step)
                step = 1;
        }
        rest = size & 31;
        size >>= 5;
        size <<= 5;
        if (rest)
            size += 32;
    }
again:
    if (bank >= 6) {
        player = 1;
        i = bank;
        i = i - 6;
    } else {
        player = 0;
        i = bank;
    }
    slot = texture_get_human_slot(player, i);
    if (!slot)
        goto full;
    address = slot->surface.address;
    limit = slot->surface.size;
    if (size + used > limit)
        goto next;
    goto found;
next:
    used = 0;
    bank++;
    if (bank >= 12)
        goto full;
    goto again;
full:
    debug_log_stub(k_msg_human_texture_page_over);
    return -1;
found:
    format = g_texture_format_bits[format];
    mode = format & 0x7fffffff;
    out->kind = 2;
    out->one = 1;
    out->mode = g_texture_layout_bits[order] | format;
    out->width = width;
    out->height = height;
    out->size = size;
    out->flags = FLAGS(mode, format);
    out->address = address + used;
    out->unk_20 = 0;
    out->unk_24 = 0;
    g_texture_human_page = bank;
    used += size;
    g_texture_human_page_used = used;
    return 0;
}

/* Empties the page of glyphs. */
void scroll_clear_cells(void)
{
    register int *cell;
    register int i, j;
    cell = g_scroll_cells;
    i = 16;
    do {
        for (j = 0; j < 4; j++)
            *cell++ = -1;
    } while (--i);
}

void scroll_reset_view(void)
{
    g_scroll_plane.unk_02 = 0;
    g_scroll_plane.unk_04 = 0;
    g_scroll_plane.unk_06 = 0;
    g_scroll_plane.mode = SC_BLEND_ALPHA;
    g_scroll_plane.x = SC_SCREEN_CENTER_X;
    g_scroll_plane.y = SC_SCREEN_CENTER_Y;
    g_scroll_plane.z = 0.01f;
    g_scroll_plane.scale_x = 1.0f;
    g_scroll_plane.scale_y = 1.0f;
    g_scroll_plane.unk_18 = 0.0f;
    g_scroll_plane.unk_1C = 0.0f;
    g_scroll_plane.color = SC_COLOR_WHITE;
    g_scroll_plane.unk_2C = 0;
}

void scroll_reset(void)
{
    texture_free_all_pages();
    g_scroll_plane.count = 0;
    scroll_reset_view();
    scroll_clear_cells();
}


typedef struct {
    char unk_00[28];
    int address;
} Queue;
extern Queue g_texture_table[];

/* Clears one word, over and over. */
void scroll_clear_reserve_word(void)
{
    int slot;
    for (slot = 0; slot < 224; slot++)
        g_texture_table[0].address = 0;
}

/* The code of a texture's size: 0 for 8, 7 for 1024. */
int texture_get_size_code(unsigned size)
{
    int code = 0;
    if (size > 1024)
        return 7;
    size >>= 4;
    while (size) {
        size >>= 1;
        code++;
    }
    return code;
}

/* Takes the bits of `x` and `y` in turns, as twiddled textures want them. */
unsigned texture_twiddle_index(unsigned x, unsigned y, unsigned last)
{
    register int up = 1;
    register int result = 0;
    int over = 0;
    unsigned bit = 1;
    while (bit <= last) {
        result |= (bit & x) << up;
        up += 1;
        result = (((bit & y) << over)) | result;
        bit <<= 1;
        over += 1;
    }
    return result;
}

void scroll_place_image_cells(unsigned int w, unsigned int height, int x, int y, int id)
{
    int i;
    unsigned char *row;
    row = (unsigned char *)g_scroll_cells + y * 16 + x;
    w = (w + 63) >> 6;
    for (height = (height + 63) >> 6; height > 0; height--) {
        unsigned char *cell = row;
        for (i = (int)w; i > 0; i--) {
            *cell++ = (unsigned char)id++;
        }
        row += 16;
    }
    scroll_reset_view();
}

void scroll_fit_image(unsigned int width, unsigned int height, int id)
{
    int i;
    unsigned int *clear_from;
    unsigned int cells_wide, cells_high, rem;
    int first_row, offset_x, offset_y, first_column;
    unsigned char *row, *cell;
    float scaleX, scaleY;

    clear_from = (unsigned int *)(&g_scroll_plane.grid[16][0]);
    for (i = 64; i != 0; i -= 2) {
        *--clear_from = 0xffffffff;
        *--clear_from = 0xffffffff;
    }
    if (0U) {
        *(volatile int *)&g_texture_page = i;
    } /* SHC regalloc barrier */
    cells_wide = (width + 63) >> 6;
    cells_high = (height + 63) >> 6;
    offset_x = (cells_wide & 1) ? 64 : 0;
    rem = height & 63;
    if (rem != 0)
        rem = (64 - rem) >> 1;
    offset_y = ((cells_high & 1) ? 32 : 0) - rem;
    first_column = 8 - (cells_wide >> 1);
    first_row = 8 - (cells_high >> 1);
    row = &g_scroll_plane.grid[first_row][first_column];
    {
        unsigned int k;
        for (; cells_high > 0; cells_high--) {
            cell = row;
            /* SHC regalloc barrier */
            if (0U) {
                *(volatile int *)&g_texture_page_used =
                    (int)k + (int)k + (int)k + (int)k + (int)k + (int)cells_high + (int)cells_high +
                    (int)cells_high + (int)cells_high + (int)cells_wide + (int)cells_wide +
                    (int)cells_wide + (int)cells_wide + (int)row + (int)row + (int)row + (int)cell +
                    (int)cell + (int)height + (int)height + (int)k + (int)k + (int)k + (int)k +
                    (int)cell;
            } /* SHC regalloc barrier */
            for (;;) {
                break;
            }
            for (k = cells_wide; k > 0; k--) {
                *cell++ = (unsigned char)id++;
            }
            row += 16;
        }
    }
    scroll_reset_view();
    scaleX = SC_SCREEN_WIDTH_F / (float)width;
    scaleY = SC_SCREEN_HEIGHT_F / (float)height;
    if (scaleY > scaleX)
        scaleY = scaleX;
    else
        scaleX = scaleY;
    g_scroll_plane.scale_x = scaleX;
    g_scroll_plane.scale_y = scaleY;
    if (offset_x != 0)
        g_scroll_plane.x -= 32.0f * scaleX;
    if (offset_y != 0)
        g_scroll_plane.y -= (float)offset_y * scaleY;
}


typedef struct {
    int fmt;
    short width, height;
    char *pixels;
    int err;
} ImgInfo;

typedef struct {
    int err;
    int width;
    int height;
} JpgWork;

typedef struct {
    char pad_00[24];
    int fmt;
    unsigned short w, h;
} GbixHdr;

typedef struct {
    char pad_00[8];
    int fmt;
    unsigned short w, h;
} PvrtHdr;

typedef struct {
    int magic;
    int flags;
    char pad_08[8];
    short w2, h2;
    char pad_14[40];
    short w0, h0;
    char pad_40[0x1dc];
    short w1, h1;
} TimHdr;

extern char k_str_jpg_extension[], k_str_jfif_magic[], k_msg_image_read_failed[],
    k_msg_image_unpack_failed[];
extern char k_str_gbix_magic[], k_str_pvrt_magic[], k_msg_tim_24bit_unsupported[],
    k_msg_image_unknown_data[];
extern int g_file_read_size;
extern ImgInfo g_image_decoded;

extern void debug_log_stub(char *msg, ...);
extern int file_load(char *dst, char *path, int a, int flag);
extern void jpeg_decode(char *in, int sz, char *out, JpgWork *work);
extern void lz_decompress(char *in, char *out);

int text_has_prefix_nocase(char *text, char *pat)
{
    char letter;
    do {
        int code;
        letter = *text++;
        code = letter;
        if (code >= 'a' && code <= 'z')
            letter -= 32;
    } while (*pat && *pat++ == (int)letter);
    if (*pat == 0)
        return 1;
    return 0;
}

/* Decodes a picture into buffer and describes it in g_image_decoded. It comes from the file path, or from source if path
 * is 0. Returns 0, or a negative error.
 *
 * The name or the contents tell the kind: JPEG, compressed (a name that ends in Z, or flag without a path) or
 * plain. The last two hold a GBIX, PVRT or TIM picture. */
int image_decode_file(char *path, int flag, char *buffer, char *source)
{
    struct {
        int err;
        int fmt;
        int width;
        int height;
        char *tmp;
    } picture;
    char *pixels;
    int type;
    char *data;
    int letter;
    picture.err = 0;
    picture.width = 0;
    picture.height = 0;
    picture.fmt = 0;
    /* What kind is it? */
    type = 2;
    /* SHC regalloc barrier */
    if (0U) {
        ((volatile int *)&picture)[10] = 0;
        ((volatile int *)&picture)[11] = 0;
        ((volatile int *)&picture)[30] = flag;
        ((volatile int *)&picture)[31] = flag;
        ((volatile int *)&picture)[40] = (int)buffer;
        ((volatile int *)&picture)[50] = (int)source;
        ((volatile int *)&picture)[51] = (int)path;
        ((volatile int *)&picture)[52] = (int)path;
        ((volatile int *)&picture)[53] = (int)path;
    } /* SHC regalloc barrier */

    if (path != 0) {
        data = path;
        while ((letter = *data) != 0 && (char)letter != '.')
            data++;
        if (*data != 0) {
            data++;
            if (text_has_prefix_nocase(data, k_str_jpg_extension)) {
                type = IMAGE_JPEG;
            } else {
                while (data[1] != 0)
                    data++;
                if (*data == 'Z' || *data == 'z') {
                    type = IMAGE_TEXTURE;
                }
            }
        }
    } else {
        if (flag != 0) {
            type = IMAGE_TEXTURE;
        } else {
            picture.tmp = source;
            if (text_has_prefix_nocase(picture.tmp + 6, k_str_jfif_magic)) {
                type = IMAGE_JPEG;
            }
        }
    }

    /* Load and unpack it. */
    switch (type) {
    case IMAGE_JPEG: {
        JpgWork *work = (JpgWork *)(((unsigned int)buffer + SC_ALIGN_32) & ~SC_ALIGN_32);
        char *in = (char *)work + 0x380;
        char *out = in;
        unsigned int file_size;
        if (path != 0) {
            if (!file_load(in, path, 0, flag)) {
                debug_log_stub(k_msg_image_read_failed);
                picture.err = -1;
            }
            file_size = (unsigned int)g_file_read_size;
            out += ((file_size + 0x400) >> 2) << 2;
        } else {
            file_size = 0x20000;
            in = source;
        }
        if (picture.err == 0) {
            jpeg_decode(in, file_size, out, work);
            if (work->err == 0) {
                picture.width = work->width;
                picture.height = work->height;
            } else {
                debug_log_stub(k_msg_image_unpack_failed);
                picture.err = -2;
            }
        }
        picture.fmt = SC_TEXTURE_YUV;
        pixels = out;
        break;
    }
    case IMAGE_TEXTURE: {
        char *in = (char *)(((unsigned int)buffer + SC_ALIGN_32) & ~SC_ALIGN_32);
        data = in;
        if (path != 0) {
            if (!file_load(in, path, 0, flag)) {
                debug_log_stub(k_msg_image_read_failed);
                picture.err = -1;
            }
            data += ((g_file_read_size + 0x400) / 4) * 4;
        } else {
            in = source;
        }
        lz_decompress(in, data);
    }
    /* The header tells the size, the format and where the pixels start. */
    decode:
        if (text_has_prefix_nocase(data, k_str_gbix_magic)) {
            GbixHdr *gbix = (GbixHdr *)data;
            picture.width = gbix->w;
            picture.height = gbix->h;
            pixels = data + 32;
            picture.fmt = gbix->fmt;
        } else if (text_has_prefix_nocase(data, k_str_pvrt_magic)) {
            PvrtHdr *pvrt_header = (PvrtHdr *)data;
            picture.width = pvrt_header->w;
            picture.height = pvrt_header->h;
            pixels = data + 16;
            picture.fmt = pvrt_header->fmt;
        } else {
            int magic = ((TimHdr *)data)->magic;
            magic &= 0xff;
            if (magic == 16) {
                int flags = ((TimHdr *)data)->flags;
                switch (flags & 7) {
                case 0: {
                    TimHdr *tim = (TimHdr *)data;
                    picture.width = tim->w0;
                    picture.height = tim->h0;
                    pixels = data + 64;
                    picture.fmt = 0xd00;
                    break;
                }
                case 1: {
                    TimHdr *tim = (TimHdr *)data;
                    picture.width = tim->w1;
                    picture.height = tim->h1;
                    pixels = (char *)tim + 0x220;
                    picture.fmt = 0xf00;
                    break;
                }
                case 2: {
                    TimHdr *tim = (TimHdr *)data;
                    picture.width = tim->w2;
                    picture.height = tim->h2;
                    pixels = data + 20;
                    picture.fmt = 0x900;
                    break;
                }
                default:
                    debug_log_stub(k_msg_tim_24bit_unsupported);
                    picture.err = -3;
                    break;
                }
            } else {
                for (;;) {
                    break;
                }
                debug_log_stub(k_msg_image_unknown_data);
                picture.err = -3;
            }
        }
        break;
    default:
        data = (char *)(((unsigned int)buffer + SC_ALIGN_32) & ~SC_ALIGN_32);
        if (path != 0) {
            if (!file_load(data, path, 0, flag)) {
                debug_log_stub(k_msg_image_read_failed);
                picture.err = -1;
            }
        } else {
            data = source;
        }
        goto decode;
    }

    {
        register ImgInfo *info = &g_image_decoded;
        info->width = picture.width;
        info->height = picture.height;
        info->pixels = pixels;
        info->err = picture.err;
        info->fmt = picture.fmt;
    }
    return picture.err;
}