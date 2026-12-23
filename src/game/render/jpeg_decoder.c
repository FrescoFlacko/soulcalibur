/* @unit 8c0ee820-8c0ef660 @fill nop:00 -round=zero -speed */
/* Baseline JPEG decoder: markers, Huffman tables, block decoding and YUV422 output. */
#include "game/jpeg.h"

extern void debug_log_stub(char *fmt, ...);
extern char g_ranking_upload_html_head[];

typedef struct {
    unsigned char u, y0, v, y1;
} Yuv;

int jpeg_find_marker(register JpegStream *s)
{
    unsigned char *end = s->base + s->size;
    unsigned char c;

    do {
        do {
            if (s->cur > end)
                return 0;
        } while (jpeg_read_byte(s) != 0xFF);
        c = jpeg_read_byte(s);
    } while (c == 0);
    return c;
}

void jpeg_skip_segment(JpegStream *s)
{
    int n = jpeg_read_word(s);

    s->cur += n - 2;
}

int jpeg_check_start_marker(void)
{
    JpegStream *s = &g_jpeg_stream;
    unsigned char a = jpeg_read_byte(s);
    unsigned char b = jpeg_read_byte(s);

    if (a == 0xFF && b == 0xD8)
        return 1;
    return 0;
}

int jpeg_read_jfif_header(void)
{
    JpegStream *s = &g_jpeg_stream;
    int n = jpeg_read_word(s);
    unsigned char a = jpeg_read_byte(s);
    unsigned char b = jpeg_read_byte(s);
    unsigned char c = jpeg_read_byte(s);
    unsigned char d = jpeg_read_byte(s);

    if (a == 'J' && b == 'F' && c == 'I' && d == 'F') {
        s->cur += n - 6;
        return 1;
    }
    return 0;
}

int jpeg_read_frame_header(void)
{
    JpegStream *s = &g_jpeg_stream;
    int i;

    g_jpeg_frame.length = jpeg_read_word(s);
    g_jpeg_frame.precision = jpeg_read_byte(s);
    g_jpeg_frame.height = jpeg_read_word(s);
    g_jpeg_frame.width = jpeg_read_word(s);
    g_jpeg_frame.ncomponent = jpeg_read_byte(s);
    for (i = 0; i < g_jpeg_frame.ncomponent; i++) {
        g_jpeg_frame.component[i].id = jpeg_read_byte(s);
        g_jpeg_frame.component[i].h = jpeg_read_bits(s, 4);
        g_jpeg_frame.component[i].v = jpeg_read_bits(s, 4);
        g_jpeg_frame.component[i].quant = jpeg_read_byte(s);
        if (g_jpeg_max_h_sampling < g_jpeg_frame.component[i].h)
            g_jpeg_max_h_sampling = g_jpeg_frame.component[i].h;
        if (g_jpeg_max_v_sampling < g_jpeg_frame.component[i].v)
            g_jpeg_max_v_sampling = g_jpeg_frame.component[i].v;
    }
    return 1;
}

void jpeg_read_scan_header(JpegStream *s)
{
    int i;
    int n;

    jpeg_read_word(s);
    n = jpeg_read_byte(s);
    for (i = 0; i < n; i++) {
        JpegScan *p = &g_jpeg_scan[i];

        p->id = jpeg_read_byte(s);
        p->dc = jpeg_read_bits(s, 4);
        p->ac = jpeg_read_bits(s, 4);
    }
    jpeg_read_byte(s);
    jpeg_read_byte(s);
    jpeg_read_bits(s, 4);
    jpeg_read_bits(s, 4);
}

void jpeg_read_quant_tables(JpegStream *s)
{
    int len = jpeg_read_word(s);
    int n = (len - 2) / 65;
    int i;
    int j;
    int id;
    float *t;

    for (i = 0; i < n; i++) {
        jpeg_read_bits(s, 4);
        id = jpeg_read_bits(s, 4);
        t = g_jpeg_quant_tables[id];
        for (j = 0; j < 64; j++)
            t[g_jpeg_zigzag_order[j]] = jpeg_read_byte(s);
    }
}

static int *alloc_table(int n)
{
    g_jpeg_table_pool_used += n;
    return g_jpeg_table_pool + g_jpeg_table_pool_used - n;
}

void jpeg_read_huffman_tables(JpegStream *s)
{
    unsigned char *end;
    JpegHuffman *h;
    int c;
    int count[16];
    int *length;
    int *code;
    int ac;
    int id;
    int size;
    int i;
    int j;
    int *p;
    int n;

    n = jpeg_read_word(s);
    end = s->cur + n - 2;
    while (s->cur < end) {
        ac = jpeg_read_bits(s, 4);
        id = jpeg_read_bits(s, 4);
        h = &g_jpeg_huffman_tables[ac][id];
        n = 0;
        for (i = 0; i < 16; i++) {
            count[i] = jpeg_read_byte(s);
            n += count[i];
        }
        h->n = n;
        h->length = alloc_table(n);
        h->code = alloc_table(n);
        h->value = alloc_table(n);
        p = h->length;
        for (i = 1; i <= 16; i++) {
            for (j = 1; j <= count[i - 1]; j++, p++)
                *p = i;
        }
        c = 0;
        length = h->length;
        size = length[0];
        code = h->code;
        i = 0;
        while (1) {
            while (length[i] == size) {
                code[i] = c;
                c++;
                i++;
            }
            if (i >= n)
                break;
            do {
                c <<= 1;
                size++;
            } while (length[i] != size);
        }
        for (j = 0; j < n; j++)
            h->value[j] = jpeg_read_byte(s);
    }
}

void jpeg_read_restart_interval(JpegStream *s)
{
    int n;

    jpeg_read_byte(s);
    n = jpeg_read_byte(s);
    g_jpeg_restart_interval = n;
    if (0) /* SHC regalloc barrier */
        debug_log_stub(g_ranking_upload_html_head, g_jpeg_restart_interval);
}

int jpeg_read_headers(void)
{
    JpegStream *s = &g_jpeg_stream;
    int c;

    for (;;) {
        c = jpeg_find_marker(s);
        switch (c) {
        case 0xC0:
            jpeg_read_frame_header();
            break;
        case 0xC4:
            jpeg_read_huffman_tables(s);
            break;
        case 0xDA:
            jpeg_read_scan_header(s);
            return 0;
        case 0xDB:
            jpeg_read_quant_tables(s);
            break;
        case 0xDC:
            jpeg_skip_segment(s);
            break;
        case 0xDD:
            jpeg_read_restart_interval(s);
            break;
        case 0xE0:
            if (!jpeg_read_jfif_header())
                return -2;
            break;
        case 0xE1:
        case 0xE2:
        case 0xE3:
        case 0xE4:
        case 0xE5:
        case 0xE6:
        case 0xE7:
        case 0xE8:
        case 0xE9:
        case 0xEA:
        case 0xEB:
        case 0xEC:
        case 0xED:
        case 0xEE:
        case 0xEF:
        case 0xFE:
            jpeg_skip_segment(s);
            break;
        }
    }
}

int jpeg_decode_huffman(int ac, int id)
{
    JpegHuffman *h = &g_jpeg_huffman_tables[ac][g_jpeg_scan[id].dc];
    int i;
    int size;
    int code = 0;
    int *length = h->length;
    int *p;
    JpegStream *s;
    int b;

    size = 0;
    i = 0;
    p = h->code;
    s = &g_jpeg_stream;
    while (i < h->n && size < 16) {
        size++;
        code <<= 1;
        b = jpeg_read_bits(s, 1);
        code |= b;
        while (*length == size) {
            if (*p == code)
                return h->value[i];
            length++;
            i++;
            p++;
        }
    }
    return 0;
}

void jpeg_decode_block(int id)
{
    JpegStream *s = &g_jpeg_stream;
    float *coef = g_jpeg_coefficients;
    float *quant = g_jpeg_quant_tables[g_jpeg_frame.component[id].quant];
    int v = 0;
    int i, n, run, j;

    n = jpeg_decode_huffman(0, id);
    if (n > 0) {
        v = jpeg_read_bits(s, n);
        if (!(v & 1 << (n - 1)))
            v -= (1 << n) - 1;
    }
    g_jpeg_dc_predictors[id] += v;
    coef[0] = g_jpeg_dc_predictors[id] * quant[0];
    i = 1;
    do {
        n = jpeg_decode_huffman(1, id);
        if (n == 0) {
            while (i < 64)
                coef[g_jpeg_zigzag_order[i++]] = 0.0f;
            return;
        } else {
            run = n >> 4;
            n &= 15;
            v = 0;
            if (n) {
                v = jpeg_read_bits(s, n);
                if (!(v & 1 << (n - 1)))
                    v -= (1 << n) - 1;
            }
            while (run-- > 0) {
                coef[g_jpeg_zigzag_order[i]] = 0.0f;
                i++;
            }
            coef[g_jpeg_zigzag_order[i]] = v * quant[g_jpeg_zigzag_order[i]];
        }
        i++;
    } while (i < 64);
}

void jpeg_decode_macroblock(Yuv *out, int stride)
{
    int i, j, k;
    int ofs, n;
    unsigned char *in;
    int c;
    Yuv *p, *q;

    for (i = 0, ofs = 0; i < 2; i++, ofs = stride * 8) {
        p = out + ofs;
        for (j = 0; j < 2; j++) {
            in = g_jpeg_block_pixels;
            jpeg_decode_block(0);
            jpeg_inverse_dct(g_jpeg_block_pixels, g_jpeg_coefficients, &g_jpeg_cosine_table[0]);
            for (k = 0; k < 8; k++) {
                p[0].y0 = in[0];
                p[0].y1 = in[1];
                p[1].y0 = in[2];
                p[1].y1 = in[3];
                p[2].y0 = in[4];
                p[2].y1 = in[5];
                p[3].y0 = in[6];
                p[3].y1 = in[7];
                in += 8;
                p += stride;
            }
            p = out + ofs + 4;
        }
    }
    in = g_jpeg_block_pixels;
    jpeg_decode_block(1);
    jpeg_inverse_dct(g_jpeg_block_pixels, g_jpeg_coefficients, g_jpeg_cosine_table);
    for (i = 0, ofs = 0; i < 8; i++, ofs += stride << 1) {
        n = ofs;
        for (j = 0; j < 8; j++) {
            c = *in++;
            p = out + n + j;
            p->u = c;
            p[stride].u = c;
        }
    }
    in = g_jpeg_block_pixels;
    jpeg_decode_block(2);
    jpeg_inverse_dct(g_jpeg_block_pixels, g_jpeg_coefficients, g_jpeg_cosine_table);
    for (i = 0, ofs = 0; i < 8; i++, ofs += stride * 2) {
        n = ofs;
        for (j = 0; j < 8; j++) {
            c = *in++;
            p = out + n + j;
            p->v = c;
            q = p + stride;
            q->v = c;
        }
    }
}

void jpeg_setup_image_info(JpegImage *p)
{
    int w = (g_jpeg_frame.width >> 3) + ((g_jpeg_frame.width & 7) > 0);
    int h = (g_jpeg_frame.height >> 3) + ((g_jpeg_frame.height & 7) > 0);
    int nx;
    int ny;
    int i;
    for (i = 0; i < 3; i++)
        g_jpeg_dc_predictors[i] = 0;
    nx = w / g_jpeg_max_h_sampling;
    if (w % g_jpeg_max_h_sampling)
        nx++;
    ny = h / g_jpeg_max_v_sampling;
    if (h % g_jpeg_max_v_sampling)
        ny++;
    p->mcu_width = g_jpeg_max_h_sampling * 8;
    p->mcu_height = g_jpeg_max_v_sampling * 8;
    p->nx = nx;
    p->ny = ny;
}

void jpeg_init_cosine_table(void)
{
    int i, j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            g_jpeg_cosine_table[i][j] = cosf((i * 2 + 1) * j * 0.196349f);
            if (j == 0)
                g_jpeg_cosine_table[i][j] = cosf((i * 2 + 1) * j * 0.196349f) * 0.707106f;
        }
    }
}

void jpeg_open(unsigned char *data, int size, JpegImage *p)
{
    JpegStream *s = &g_jpeg_stream;
    int r;

    jpeg_init_bit_reader(s, data, size);
    g_jpeg_restart_interval = 0;
    g_jpeg_table_pool_used = 0;
    if (!jpeg_check_start_marker()) {
        p->status = -1;
        return;
    }
    r = jpeg_read_headers();
    if (r) {
        p->status = r;
        return;
    }
    p->status = 0;
    p->width = g_jpeg_frame.width;
    p->height = g_jpeg_frame.height;
    jpeg_setup_image_info(p);
    g_jpeg_image_info = *p;
}

void jpeg_decode_image(Yuv *out)
{
    int nx = g_jpeg_image_info.nx;
    int ny = g_jpeg_image_info.ny;
    int i, j;
    int w = g_jpeg_image_info.width / 2;

    for (i = 0; i < ny; i++) {
        for (j = 0; j < nx; j++)
            jpeg_decode_macroblock(out + i * w * 16 + j * 8, w);
    }
}

void jpeg_decode_next_macroblock(Yuv *out)
{
    int w = g_jpeg_image_info.width / 2;

    jpeg_decode_macroblock(out, w);
}
