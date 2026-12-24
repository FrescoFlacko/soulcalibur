/* @unit 8c0ee820-8c0ef660 @fill nop:00 -round=zero -speed */
/* Baseline JPEG decoder: markers, Huffman tables, block decoding and YUV422 output. */
#include "game/jpeg.h"

#define BLOCK_SIZE 8 /* pixels on a side */
#define COEFFICIENTS 64 /* in a block */
#define CODE_LENGTH_MAX 16 /* bits of a Huffman code */
#define PI_OVER_16 0.196349f
#define SQRT_HALF 0.707106f
#define MACROBLOCK_SIZE 16

/* JPEG markers: the byte after 0xFF. */
#define JPEG_FRAME 0xC0 /* SOF0: baseline frame header */
#define JPEG_HUFFMAN_TABLES 0xC4 /* DHT */
#define JPEG_SCAN 0xDA /* SOS */
#define JPEG_QUANT_TABLES 0xDB /* DQT */
#define JPEG_LINE_COUNT 0xDC /* DNL */
#define JPEG_RESTART_INTERVAL 0xDD /* DRI */
#define JPEG_APP0 0xE0 /* JFIF header; 15 more kinds of application data follow */
#define JPEG_COMMENT 0xFE /* COM */

extern void debug_log_stub(char *fmt, ...);
extern char g_ranking_upload_html_head[];

typedef struct {
    unsigned char u, y0, v, y1;
} Yuv;

int jpeg_find_marker(register JpegStream *stream)
{
    unsigned char *end = stream->base + stream->size;
    unsigned char byte;

    do {
        do {
            if (stream->cur > end)
                return 0;
        } while (jpeg_read_byte(stream) != 0xFF);
        byte = jpeg_read_byte(stream);
    } while (byte == 0);
    return byte;
}

void jpeg_skip_segment(JpegStream *stream)
{
    int length = jpeg_read_word(stream);

    stream->cur += length - 2;
}

int jpeg_check_start_marker(void)
{
    JpegStream *stream = &g_jpeg_stream;
    unsigned char byte0 = jpeg_read_byte(stream);
    unsigned char byte1 = jpeg_read_byte(stream);

    if (byte0 == 0xFF && byte1 == 0xD8)
        return 1;
    return 0;
}

int jpeg_read_jfif_header(void)
{
    JpegStream *stream = &g_jpeg_stream;
    int length = jpeg_read_word(stream);
    unsigned char byte0 = jpeg_read_byte(stream);
    unsigned char byte1 = jpeg_read_byte(stream);
    unsigned char byte2 = jpeg_read_byte(stream);
    unsigned char byte3 = jpeg_read_byte(stream);

    if (byte0 == 'J' && byte1 == 'F' && byte2 == 'I' && byte3 == 'F') {
        stream->cur += length - 6;
        return 1;
    }
    return 0;
}

int jpeg_read_frame_header(void)
{
    JpegStream *stream = &g_jpeg_stream;
    int i;

    g_jpeg_frame.length = jpeg_read_word(stream);
    g_jpeg_frame.precision = jpeg_read_byte(stream);
    g_jpeg_frame.height = jpeg_read_word(stream);
    g_jpeg_frame.width = jpeg_read_word(stream);
    g_jpeg_frame.ncomponent = jpeg_read_byte(stream);
    for (i = 0; i < g_jpeg_frame.ncomponent; i++) {
        g_jpeg_frame.component[i].id = jpeg_read_byte(stream);
        g_jpeg_frame.component[i].h = jpeg_read_bits(stream, 4);
        g_jpeg_frame.component[i].v = jpeg_read_bits(stream, 4);
        g_jpeg_frame.component[i].quant = jpeg_read_byte(stream);
        if (g_jpeg_max_h_sampling < g_jpeg_frame.component[i].h)
            g_jpeg_max_h_sampling = g_jpeg_frame.component[i].h;
        if (g_jpeg_max_v_sampling < g_jpeg_frame.component[i].v)
            g_jpeg_max_v_sampling = g_jpeg_frame.component[i].v;
    }
    return 1;
}

void jpeg_read_scan_header(JpegStream *stream)
{
    int i;
    int count;

    jpeg_read_word(stream);
    count = jpeg_read_byte(stream);
    for (i = 0; i < count; i++) {
        JpegScan *jpeg_scan = &g_jpeg_scan[i];

        jpeg_scan->id = jpeg_read_byte(stream);
        jpeg_scan->dc = jpeg_read_bits(stream, 4);
        jpeg_scan->ac = jpeg_read_bits(stream, 4);
    }
    jpeg_read_byte(stream);
    jpeg_read_byte(stream);
    jpeg_read_bits(stream, 4);
    jpeg_read_bits(stream, 4);
}

void jpeg_read_quant_tables(JpegStream *stream)
{
    int length = jpeg_read_word(stream);
    int count = (length - 2) / 65;
    int i;
    int j;
    int id;
    float *table;

    for (i = 0; i < count; i++) {
        jpeg_read_bits(stream, 4);
        id = jpeg_read_bits(stream, 4);
        table = g_jpeg_quant_tables[id];
        for (j = 0; j < COEFFICIENTS; j++)
            table[g_jpeg_zigzag_order[j]] = jpeg_read_byte(stream);
    }
}

static int *alloc_table(int count)
{
    g_jpeg_table_pool_used += count;
    return g_jpeg_table_pool + g_jpeg_table_pool_used - count;
}

void jpeg_read_huffman_tables(JpegStream *stream)
{
    unsigned char *end;
    JpegHuffman *huffman;
    int next_code;
    int count[16];
    int *length;
    int *code;
    int table_class;
    int id;
    int size;
    int i;
    int j;
    int *entry;
    int entries;

    entries = jpeg_read_word(stream);
    end = stream->cur + entries - 2;
    while (stream->cur < end) {
        table_class = jpeg_read_bits(stream, 4);
        id = jpeg_read_bits(stream, 4);
        huffman = &g_jpeg_huffman_tables[table_class][id];
        entries = 0;
        for (i = 0; i < CODE_LENGTH_MAX; i++) {
            count[i] = jpeg_read_byte(stream);
            entries += count[i];
        }
        huffman->n = entries;
        huffman->length = alloc_table(entries);
        huffman->code = alloc_table(entries);
        huffman->value = alloc_table(entries);
        entry = huffman->length;
        for (i = 1; i <= CODE_LENGTH_MAX; i++) {
            for (j = 1; j <= count[i - 1]; j++, entry++)
                *entry = i;
        }
        next_code = 0;
        length = huffman->length;
        size = length[0];
        code = huffman->code;
        i = 0;
        while (1) {
            while (length[i] == size) {
                code[i] = next_code;
                next_code++;
                i++;
            }
            if (i >= entries)
                break;
            do {
                next_code <<= 1;
                size++;
            } while (length[i] != size);
        }
        for (j = 0; j < entries; j++)
            huffman->value[j] = jpeg_read_byte(stream);
    }
}

void jpeg_read_restart_interval(JpegStream *stream)
{
    int interval;

    jpeg_read_byte(stream);
    interval = jpeg_read_byte(stream);
    g_jpeg_restart_interval = interval;
    if (0) /* SHC regalloc barrier */
        debug_log_stub(g_ranking_upload_html_head, g_jpeg_restart_interval);
}

int jpeg_read_headers(void)
{
    JpegStream *stream = &g_jpeg_stream;
    int marker;

    for (;;) {
        marker = jpeg_find_marker(stream);
        switch (marker) {
        case JPEG_FRAME:
            jpeg_read_frame_header();
            break;
        case JPEG_HUFFMAN_TABLES:
            jpeg_read_huffman_tables(stream);
            break;
        case JPEG_SCAN:
            jpeg_read_scan_header(stream);
            return 0;
        case JPEG_QUANT_TABLES:
            jpeg_read_quant_tables(stream);
            break;
        case JPEG_LINE_COUNT:
            jpeg_skip_segment(stream);
            break;
        case JPEG_RESTART_INTERVAL:
            jpeg_read_restart_interval(stream);
            break;
        case JPEG_APP0:
            if (!jpeg_read_jfif_header())
                return -2;
            break;
        case JPEG_APP0 + 1:
        case JPEG_APP0 + 2:
        case JPEG_APP0 + 3:
        case JPEG_APP0 + 4:
        case JPEG_APP0 + 5:
        case JPEG_APP0 + 6:
        case JPEG_APP0 + 7:
        case JPEG_APP0 + 8:
        case JPEG_APP0 + 9:
        case JPEG_APP0 + 10:
        case JPEG_APP0 + 11:
        case JPEG_APP0 + 12:
        case JPEG_APP0 + 13:
        case JPEG_APP0 + 14:
        case JPEG_APP0 + 15:
        case JPEG_COMMENT:
            jpeg_skip_segment(stream);
            break;
        }
    }
}

int jpeg_decode_huffman(int table_class, int id)
{
    JpegHuffman *huffman = &g_jpeg_huffman_tables[table_class][g_jpeg_scan[id].dc];
    int i;
    int size;
    int code = 0;
    int *length = huffman->length;
    int *table_code;
    JpegStream *stream;
    int next_bit;

    size = 0;
    i = 0;
    table_code = huffman->code;
    stream = &g_jpeg_stream;
    while (i < huffman->n && size < CODE_LENGTH_MAX) {
        size++;
        code <<= 1;
        next_bit = jpeg_read_bits(stream, 1);
        code |= next_bit;
        while (*length == size) {
            if (*table_code == code)
                return huffman->value[i];
            length++;
            i++;
            table_code++;
        }
    }
    return 0;
}

void jpeg_decode_block(int id)
{
    JpegStream *stream = &g_jpeg_stream;
    float *coef = g_jpeg_coefficients;
    float *quant = g_jpeg_quant_tables[g_jpeg_frame.component[id].quant];
    int v = 0;
    int i, bits, run, j;

    bits = jpeg_decode_huffman(0, id);
    if (bits > 0) {
        v = jpeg_read_bits(stream, bits);
        if (!(v & 1 << (bits - 1)))
            v -= (1 << bits) - 1;
    }
    g_jpeg_dc_predictors[id] += v;
    coef[0] = g_jpeg_dc_predictors[id] * quant[0];
    i = 1;
    do {
        bits = jpeg_decode_huffman(1, id);
        if (bits == 0) {
            while (i < COEFFICIENTS)
                coef[g_jpeg_zigzag_order[i++]] = 0.0f;
            return;
        } else {
            run = bits >> 4;
            bits &= 15;
            v = 0;
            if (bits) {
                v = jpeg_read_bits(stream, bits);
                if (!(v & 1 << (bits - 1)))
                    v -= (1 << bits) - 1;
            }
            while (run-- > 0) {
                coef[g_jpeg_zigzag_order[i]] = 0.0f;
                i++;
            }
            coef[g_jpeg_zigzag_order[i]] = v * quant[g_jpeg_zigzag_order[i]];
        }
        i++;
    } while (i < COEFFICIENTS);
}

void jpeg_decode_macroblock(Yuv *out, int stride)
{
    int i, j, k;
    int offset, row_start;
    unsigned char *in;
    int chroma;
    Yuv *pixel, *below;

    for (i = 0, offset = 0; i < 2; i++, offset = stride * BLOCK_SIZE) {
        pixel = out + offset;
        for (j = 0; j < 2; j++) {
            in = g_jpeg_block_pixels;
            jpeg_decode_block(0);
            jpeg_inverse_dct(g_jpeg_block_pixels, g_jpeg_coefficients, &g_jpeg_cosine_table[0]);
            for (k = 0; k < BLOCK_SIZE; k++) {
                pixel[0].y0 = in[0];
                pixel[0].y1 = in[1];
                pixel[1].y0 = in[2];
                pixel[1].y1 = in[3];
                pixel[2].y0 = in[4];
                pixel[2].y1 = in[5];
                pixel[3].y0 = in[6];
                pixel[3].y1 = in[7];
                in += BLOCK_SIZE;
                pixel += stride;
            }
            pixel = out + offset + 4;
        }
    }
    in = g_jpeg_block_pixels;
    jpeg_decode_block(1);
    jpeg_inverse_dct(g_jpeg_block_pixels, g_jpeg_coefficients, g_jpeg_cosine_table);
    for (i = 0, offset = 0; i < BLOCK_SIZE; i++, offset += stride << 1) {
        row_start = offset;
        for (j = 0; j < BLOCK_SIZE; j++) {
            chroma = *in++;
            pixel = out + row_start + j;
            pixel->u = chroma;
            pixel[stride].u = chroma;
        }
    }
    in = g_jpeg_block_pixels;
    jpeg_decode_block(2);
    jpeg_inverse_dct(g_jpeg_block_pixels, g_jpeg_coefficients, g_jpeg_cosine_table);
    for (i = 0, offset = 0; i < BLOCK_SIZE; i++, offset += stride * 2) {
        row_start = offset;
        for (j = 0; j < BLOCK_SIZE; j++) {
            chroma = *in++;
            pixel = out + row_start + j;
            pixel->v = chroma;
            below = pixel + stride;
            below->v = chroma;
        }
    }
}

void jpeg_setup_image_info(JpegImage *image)
{
    int blocks_wide = (g_jpeg_frame.width >> 3) + ((g_jpeg_frame.width & 7) > 0);
    int blocks_high = (g_jpeg_frame.height >> 3) + ((g_jpeg_frame.height & 7) > 0);
    int units_across;
    int units_down;
    int i;
    for (i = 0; i < 3; i++)
        g_jpeg_dc_predictors[i] = 0;
    units_across = blocks_wide / g_jpeg_max_h_sampling;
    if (blocks_wide % g_jpeg_max_h_sampling)
        units_across++;
    units_down = blocks_high / g_jpeg_max_v_sampling;
    if (blocks_high % g_jpeg_max_v_sampling)
        units_down++;
    image->mcu_width = g_jpeg_max_h_sampling * BLOCK_SIZE;
    image->mcu_height = g_jpeg_max_v_sampling * BLOCK_SIZE;
    image->nx = units_across;
    image->ny = units_down;
}

void jpeg_init_cosine_table(void)
{
    int i, j;

    for (i = 0; i < BLOCK_SIZE; i++) {
        for (j = 0; j < BLOCK_SIZE; j++) {
            g_jpeg_cosine_table[i][j] = cosf((i * 2 + 1) * j * PI_OVER_16);
            if (j == 0)
                g_jpeg_cosine_table[i][j] = cosf((i * 2 + 1) * j * PI_OVER_16) * SQRT_HALF;
        }
    }
}

void jpeg_open(unsigned char *data, int size, JpegImage *image)
{
    JpegStream *stream = &g_jpeg_stream;
    int status;

    jpeg_init_bit_reader(stream, data, size);
    g_jpeg_restart_interval = 0;
    g_jpeg_table_pool_used = 0;
    if (!jpeg_check_start_marker()) {
        image->status = -1;
        return;
    }
    status = jpeg_read_headers();
    if (status) {
        image->status = status;
        return;
    }
    image->status = 0;
    image->width = g_jpeg_frame.width;
    image->height = g_jpeg_frame.height;
    jpeg_setup_image_info(image);
    g_jpeg_image_info = *image;
}

void jpeg_decode_image(Yuv *out)
{
    int units_across = g_jpeg_image_info.nx;
    int units_down = g_jpeg_image_info.ny;
    int i, j;
    int w = g_jpeg_image_info.width / 2;

    for (i = 0; i < units_down; i++) {
        for (j = 0; j < units_across; j++)
            jpeg_decode_macroblock(out + i * w * MACROBLOCK_SIZE + j * BLOCK_SIZE, w);
    }
}

void jpeg_decode_next_macroblock(Yuv *out)
{
    int w = g_jpeg_image_info.width / 2;

    jpeg_decode_macroblock(out, w);
}
