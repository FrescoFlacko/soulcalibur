/* @unit 8c06cd40-8c06db40 @fill NOP -round=zero -speed */

/* A texture's surface, as Kamui describes it. */
typedef struct {
    int kind, one;
    unsigned mode;
    int width, height;
    unsigned size;                      /* 0x14 */
    int flags;
    unsigned address;                   /* 0x1C */
    int unk_20, unk_24;
} Surface;
typedef struct { Surface surface; int unk_28[4]; unsigned left; int unk_3C; } Slot;
typedef struct { int unk_00[17]; short count; short unk_46; int unk_48[455]; Slot slot[1]; } SlotTable;
typedef struct { int unk_00[6]; Slot own[2]; Slot shared[4]; int unk_198[4369]; } Player;
typedef struct {
    unsigned short count;
    short unk_02, unk_04, unk_06;
    unsigned mode;                      /* 0x08 */
    float x, y, z;                      /* 0x0C */
    float unk_18, unk_1C;
    float scale_x, scale_y;             /* 0x20 */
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
extern char k_msg_texture_page_error[], k_fmt_free_texture_pages_log[], k_msg_kanji_memory_too_large[], k_msg_human_texture_page_error[], k_msg_human_texture_page_over[];
extern void debug_log_stub(char *, ...);

/* Sets the slots before `first` empty and the ones from it full. */
void texture_reset_free_slots(int first)
{
    int i;
    Slot *s = g_render_state.slot;
    for (i = 0; i < first; i++) {
        s->left = 0;
        s++;
    }
    for (i = first; i < g_render_state.count - 1; i++) {
        s->left = s->surface.size;
        s++;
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

#define FLAGS(mode, format) \
    (((mode) == 0x40000000 ? 8 : 0) | ((mode) == 0x6000000 ? 16 : 0) | ((mode) == 0x28000000 ? 32 : 0) \
     | ((mode) == 0x30000000 ? 32 : 0) | (((format) & 0x80000000) != 0) | ((mode) == 0 ? 4 : 0))

/* Finds room for a texture in the slots; -1 if there is none. */
int texture_alloc_surface(Surface *to, int width, int height, unsigned type)
{
    long format;
    int mode, step, rest, offset;
    long i;
    unsigned address;
    int left;
    unsigned free;
    long n, start;
    unsigned size;
    Surface *out;
    unsigned order;
    Slot *s;
    out = to;
    size = width;
    format = type >> 8 & 0xff;
    order = 0xff & type;
    if (5 == format || 6 == format) size >>= 2;
    else if (format == 7 || format == 8) size >>= 1;
    size = size * height * 2;
    if (!(1 & format)) {
        step = size >> 2;
        for (n = width >> 1; 0 < n; n >>= 1) {
            size += step;
            step = (int)step >> 2;
            if (!step) step = 1;
        }
        rest = size & 31;
        size >>= 5;
        size <<= 5;
        if (rest) size += 32;
    }
    i = g_texture_page;
first:                                  /* SHC loads &g_render_state again after a label */
    s = &g_render_state.slot[i];
    address = s->surface.address;
    left = s->left;
    if (size > left) {
        start = i;
        do {
            i++;
            if ((unsigned)i >= g_render_state.count - 1) i = 0;
            s = &g_render_state.slot[i];
            address = s->surface.address;
            free = s->left;
            left = free;
            if (left >= size) goto found;
        } while (i != start);
        return -1;
    }
found:
    offset = s->surface.size - s->left;
    s->left -= size;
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
    int n, i;
    Slot *s;
    if (format == 5 || format == 6) size >>= 2;
    else if (format == 7 || format == 8) size >>= 1;
    size = size * height * 2;
    if (!(format & 1)) {
        step = size >> 2;
        for (n = width >> 1; n > 0; n >>= 1) {
            size += step;
            step = (int)step >> 2;
            if (!step) step = 1;
        }
        rest = size & 31;
        size >>= 5;
        size <<= 5;
        if (rest) size += 32;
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
    s = g_texture_page_slots + (14 - i);
    address = s->surface.address;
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
    if (bank < 2) return &g_fighter_models[player].own[bank];
    else if (bank < 6) return &g_fighter_models[player].shared[bank - 2];
    else return 0;
}

/* Finds room for a texture in the players' banks. */
int texture_alloc_human_surface(Surface *to, int width, int height, unsigned type)
{
    unsigned i, player, format, order, size, mode, step, rest, address, limit, bank, used;
    int n;
    unsigned across;
    Slot *s;
    Surface *out;
    format = type >> 8 & 0xff;
    order = type & 0xff;
    out = to;
    across = width;
    if (format == 5 || format == 6) across >>= 2;
    else if (format == 7 || format == 8) across >>= 1;
    bank = g_texture_human_page;
    used = g_texture_human_page_used;
    size = across * height * 2;
    if (!(format & 1)) {
        step = size >> 2;
        for (n = width >> 1; n > 0; n >>= 1) {
            size += step;
            step = (int)step >> 2;
            if (!step) step = 1;
        }
        rest = size & 31;
        size >>= 5;
        size <<= 5;
        if (rest) size += 32;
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
    s = texture_get_human_slot(player, i);
    if (!s) goto full;
    address = s->surface.address;
    limit = s->surface.size;
    if (size + used > limit) goto next;
    goto found;
next:
    used = 0;
    bank++;
    if (bank >= 12) goto full;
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
    register int *p;
    register int i, j;
    p = g_scroll_cells;
    i = 16;
    do {
        for (j = 0; j < 4; j++) *p++ = -1;
    } while (--i);
}

void scroll_reset_view(void)
{
    g_scroll_plane.unk_02 = 0;
    g_scroll_plane.unk_04 = 0;
    g_scroll_plane.unk_06 = 0;
    g_scroll_plane.mode = 0x94000000;
    g_scroll_plane.x = 320.0f;
    g_scroll_plane.y = 240.0f;
    g_scroll_plane.z = 0.01f;
    g_scroll_plane.scale_x = 1.0f;
    g_scroll_plane.scale_y = 1.0f;
    g_scroll_plane.unk_18 = 0.0f;
    g_scroll_plane.unk_1C = 0.0f;
    g_scroll_plane.color = 0xffe8e8e8;
    g_scroll_plane.unk_2C = 0;
}

void scroll_reset(void)
{
    texture_free_all_pages();
    g_scroll_plane.count = 0;
    scroll_reset_view();
    scroll_clear_cells();
}


typedef struct { char unk_00[28]; int address; } Queue;
extern Queue g_texture_table[];

/* Clears one word, over and over. */
void scroll_clear_reserve_word(void)
{
    int n;
    for (n = 0; n < 224; n++) g_texture_table[0].address = 0;
}

/* The code of a texture's size: 0 for 8, 7 for 1024. */
int texture_get_size_code(unsigned size)
{
    int code = 0;
    if (size > 1024) return 7;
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

void scroll_place_image_cells(unsigned int w, unsigned int h, int x, int y, int id)
{
    int i;
    unsigned char *row;
    row = (unsigned char *)g_scroll_cells + y * 16 + x;
    w = (w + 63) >> 6;
    for (h = (h + 63) >> 6; h > 0; h--) {
        unsigned char *p = row;
        for (i = (int)w; i > 0; i--) {
            *p++ = (unsigned char)id++;
        }
        row += 16;
    }
    scroll_reset_view();
}

void scroll_fit_image(unsigned int w, unsigned int h, int id)
{
    int i;
    unsigned int *clr;
    unsigned int cw, ch, rem;
    int sy, ox, oy, sx;
    unsigned char *row, *p;
    float scaleX, scaleY;

    clr = (unsigned int *)(&g_scroll_plane.grid[16][0]);
    for (i = 64; i != 0; i -= 2) {
        *--clr = 0xffffffff;
        *--clr = 0xffffffff;
    }
    if (0U) { *(volatile int *)&g_texture_page = i; } /* SHC regalloc barrier */
    cw = (w + 63) >> 6;
    ch = (h + 63) >> 6;
    ox = (cw & 1) ? 64 : 0;
    rem = h & 63;
    if (rem != 0) rem = (64 - rem) >> 1;
    oy = ((ch & 1) ? 32 : 0) - rem;
    sx = 8 - (cw >> 1);
    sy = 8 - (ch >> 1);
    row = &g_scroll_plane.grid[sy][sx];
    {
        unsigned int k;
        for (; ch > 0; ch--) {
            p = row;
            /* SHC regalloc barrier */
            if (0U) { *(volatile int *)&g_texture_page_used = (int)k + (int)k + (int)k + (int)k + (int)k + (int)ch + (int)ch + (int)ch + (int)ch + (int)cw + (int)cw + (int)cw + (int)cw + (int)row + (int)row + (int)row + (int)p + (int)p + (int)h + (int)h + (int)k + (int)k + (int)k + (int)k + (int)p; }
            for (;;) { break; }
            for (k = cw; k > 0; k--) {
                *p++ = (unsigned char)id++;
            }
            row += 16;
        }
    }
    scroll_reset_view();
    scaleX = 640.0f / (float)w;
    scaleY = 480.0f / (float)h;
    if (scaleY > scaleX) scaleY = scaleX;
    else scaleX = scaleY;
    g_scroll_plane.scale_x = scaleX;
    g_scroll_plane.scale_y = scaleY;
    if (ox != 0) g_scroll_plane.x -= 32.0f * scaleX;
    if (oy != 0) g_scroll_plane.y -= (float)oy * scaleY;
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

extern char k_str_jpg_extension[], k_str_jfif_magic[], k_msg_image_read_failed[], k_msg_image_unpack_failed[];
extern char k_str_gbix_magic[], k_str_pvrt_magic[], k_msg_tim_24bit_unsupported[], k_msg_image_unknown_data[];
extern int g_file_read_size;
extern ImgInfo g_image_decoded;

extern void debug_log_stub(char *msg, ...);
extern int file_load(char *dst, char *path, int a, int flag);
extern void jpeg_decode(char *in, int sz, char *out, JpgWork *work);
extern void lz_decompress(char *in, char *out);

int text_has_prefix_nocase(char *s, char *pat)
{
    char c;
    do {
        int d;
        c = *s++;
        d = c;
        if (d >= 'a' && d <= 'z') c -= 32;
    } while (*pat && *pat++ == (int)c);
    if (*pat == 0) return 1;
    return 0;
}

int image_decode_file(char *path, int flag, char *buf, char *src)
{
    struct {
        int err;
        int fmt;
        int width;
        int height;
        char *tmp;
    } st;
    char *pixels;
    int type;
    char *p;
    int c;
    st.err = 0;
    st.width = 0;
    st.height = 0;
    st.fmt = 0;
    type = 2;
    /* SHC regalloc barrier */
    if (0U) { ((volatile int *)&st)[10] = 0; ((volatile int *)&st)[11] = 0; ((volatile int *)&st)[30] = flag; ((volatile int *)&st)[31] = flag; ((volatile int *)&st)[40] = (int)buf; ((volatile int *)&st)[50] = (int)src; ((volatile int *)&st)[51] = (int)path; ((volatile int *)&st)[52] = (int)path; ((volatile int *)&st)[53] = (int)path; }

    if (path != 0) {
        p = path;
        while ((c = *p) != 0 && (char)c != '.') p++;
        if (*p != 0) {
            p++;
            if (text_has_prefix_nocase(p, k_str_jpg_extension)) {
                type = 0;
            } else {
                while (p[1] != 0) p++;
                if (*p == 'Z' || *p == 'z') {
                    type = 1;
                }
            }
        }
    } else {
        if (flag != 0) {
            type = 1;
        } else {
            st.tmp = src;
            if (text_has_prefix_nocase(st.tmp + 6, k_str_jfif_magic)) {
                type = 0;
            }
        }
    }

    switch (type) {
    case 0: {
        JpgWork *work = (JpgWork *)(((unsigned int)buf + 31) & ~31);
        char *in = (char *)work + 0x380;
        char *out = in;
        unsigned int sz;
        if (path != 0) {
            if (!file_load(in, path, 0, flag)) {
                debug_log_stub(k_msg_image_read_failed);
                st.err = -1;
            }
            sz = (unsigned int)g_file_read_size;
            out += ((sz + 0x400) >> 2) << 2;
        } else {
            sz = 0x20000;
            in = src;
        }
        if (st.err == 0) {
            jpeg_decode(in, sz, out, work);
            if (work->err == 0) {
                st.width = work->width;
                st.height = work->height;
            } else {
                debug_log_stub(k_msg_image_unpack_failed);
                st.err = -2;
            }
        }
        st.fmt = 0x903;
        pixels = out;
        break;
    }
    case 1: {
        char *in = (char *)(((unsigned int)buf + 31) & ~31);
        p = in;
        if (path != 0) {
            if (!file_load(in, path, 0, flag)) {
                debug_log_stub(k_msg_image_read_failed);
                st.err = -1;
            }
            p += ((g_file_read_size + 0x400) / 4) * 4;
        } else {
            in = src;
        }
        lz_decompress(in, p);
    }
    decode:
        if (text_has_prefix_nocase(p, k_str_gbix_magic)) {
            GbixHdr *g = (GbixHdr *)p;
            st.width = g->w;
            st.height = g->h;
            pixels = p + 32;
            st.fmt = g->fmt;
        } else if (text_has_prefix_nocase(p, k_str_pvrt_magic)) {
            PvrtHdr *pv = (PvrtHdr *)p;
            st.width = pv->w;
            st.height = pv->h;
            pixels = p + 16;
            st.fmt = pv->fmt;
        } else {
            int magic = ((TimHdr *)p)->magic;
            magic &= 0xff;
            if (magic == 16) {
            int flags = ((TimHdr *)p)->flags;
            switch (flags & 7) {
            case 0: {
                TimHdr *tim = (TimHdr *)p;
                st.width = tim->w0;
                st.height = tim->h0;
                pixels = p + 64;
                st.fmt = 0xd00;
                break;
            }
            case 1: {
                TimHdr *tim = (TimHdr *)p;
                st.width = tim->w1;
                st.height = tim->h1;
                pixels = (char *)tim + 0x220;
                st.fmt = 0xf00;
                break;
            }
            case 2: {
                TimHdr *tim = (TimHdr *)p;
                st.width = tim->w2;
                st.height = tim->h2;
                pixels = p + 20;
                st.fmt = 0x900;
                break;
            }
            default:
                debug_log_stub(k_msg_tim_24bit_unsupported);
                st.err = -3;
                break;
            }
            } else {
            for (;;) { break; }
            debug_log_stub(k_msg_image_unknown_data);
            st.err = -3;
            }
        }
        break;
    default:
        p = (char *)(((unsigned int)buf + 31) & ~31);
        if (path != 0) {
            if (!file_load(p, path, 0, flag)) {
                debug_log_stub(k_msg_image_read_failed);
                st.err = -1;
            }
        } else {
            p = src;
        }
        goto decode;
    }

    {
        register ImgInfo *info = &g_image_decoded;
        info->width = st.width;
        info->height = st.height;
        info->pixels = pixels;
        info->err = st.err;
        info->fmt = st.fmt;
    }
    return st.err;
}