/* JPEG decoder at 8c0ee500-8c0ef620. */
#ifndef BAND6_JPEG_H
#define BAND6_JPEG_H

typedef struct {
    unsigned char *base;
    unsigned char *cur;
    int bit;                        /* next bit of *cur, 7 at a byte boundary */
    int size;
    int unstuffed;                  /* 0 while *cur is the 0 stuffed after an FF */
} JpegStream;

typedef struct {
    int id;
    int h, v;
    int quant;
} JpegComponent;

typedef struct {
    int length;
    int precision;
    int height;
    int width;
    int ncomponent;
    JpegComponent component[4];
} JpegFrame;

typedef struct {
    int id;
    int dc, ac;
} JpegScan;

typedef struct {
    int n;
    int *length;
    int *code;
    int *value;
} JpegHuffman;

typedef struct {
    int status;
    int width;
    int height;
    int mcu_width;
    int mcu_height;
    int nx, ny;
} JpegImage;

extern unsigned char g_jpeg_bit_masks[];       /* bit masks */
extern signed char g_jpeg_zigzag_order[64];       /* zigzag order */
extern JpegStream g_jpeg_stream;
extern JpegImage g_jpeg_image_info;
extern JpegFrame g_jpeg_frame;
extern JpegScan g_jpeg_scan[];
extern float g_jpeg_quant_tables[][64];           /* quantisers */
extern int g_jpeg_restart_interval;
extern int g_jpeg_max_h_sampling;                   /* largest h */
extern int g_jpeg_max_v_sampling;                   /* largest v */
extern JpegHuffman g_jpeg_huffman_tables[2][2];
extern int g_jpeg_table_pool[];                 /* the tables' storage */
extern int g_jpeg_table_pool_used;                   /* how much of it is used */
extern float g_jpeg_coefficients[64];
extern unsigned char g_jpeg_block_pixels[64];
extern int g_jpeg_dc_predictors[3];                /* last DC of each component */
extern float g_jpeg_cosine_table[8][8];

extern void jpeg_init_bit_reader(JpegStream *s, unsigned char *data, int size);
extern int jpeg_read_bits(JpegStream *s, int n);
extern unsigned char jpeg_read_byte(JpegStream *s);
extern unsigned short jpeg_read_word(JpegStream *s);
extern void jpeg_inverse_dct(unsigned char *out, float *in, float (*basis)[8]);
extern float cosf(float x);

#endif
