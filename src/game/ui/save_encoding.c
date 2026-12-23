/* @unit 8c0b6c00-8c0b6f20 -round=zero -speed */

typedef struct {
    int count;
    int flags;
    int unk_08;
    float y;
    int unk_10[2];
    int *entries;
} Page;

typedef struct { int unk_00, width, height, data; } Image;

typedef struct {
    int unk_00[5];
    int unit;
    int size;
    int unk_1C[11];
    int unk_48[2];
} StageState;

extern char g_save_scramble_key[];
extern Page g_option_pages[];
extern Image g_save_layout[];
extern StageState g_option_menu;
extern void save_calc_file_blocks(void);

/* XOR a string with a rolling key. */
unsigned char *save_scramble_string(unsigned char *out, unsigned char *in, unsigned short key)
{
    register unsigned int c;
    int r;

    while ((c = *in++) != 0) {
        c ^= key;
        r = key;
        r = (r >> 5) | (r << 11);
        key = r * 5 + 1;
        *out++ = c;
    }
    *out = 0;
    return out;
}

/* Decode a save block: check the sum, then the name, then unpack. -1 on error. */
int save_decode_block(register unsigned char *out, unsigned char *in, int size)
{
    unsigned short sum;
    unsigned int check;
    int r3;
    register unsigned short key;
    unsigned char *p;
    unsigned int c3;
    register unsigned short start;
    register unsigned int c4;
    register int i;
    register unsigned short key3;
    register int r2;
    register unsigned int c2;
    register int r;
    unsigned char *name;
    register unsigned int d;
    register unsigned int c;
    register int r0;
    register int i2;
    register unsigned short key2;

    i = size;
    start = in[size] + (in[size + 1] << 8);
    r0 = start;
    key = ((r0 >> 3) | (r0 << 13)) ^ 0xeb7d;
    p = in;
    sum = 0xa2f1;
    for (; i > 0; i--) {
        c = *p++;
        c ^= key;
        r = (key >> 1) | (key << 15);
        key = r * 5 + 1;
        c &= 0xff;
        sum += c * 7;
    }
    c4 = *p++;
    c4 |= *p++ << 8;
    check = (unsigned short)((c4 >> 3) | (c4 << 13));
    check ^= 0xeb7d;
    if (check != sum)
        return -1;
    name = (unsigned char *)g_save_scramble_key;
    key2 = start;
    do {
        c2 = *p++;
        d = *name++;
        c2 ^= key2;
        c2 &= 0xff;
        r2 = (key2 >> 5) | (key2 << 11);
        key2 = r2 * 5 + 1;
        if (c2 != d)
            return -1;
    } while (*name);
    key3 = check;
    for (i2 = size; i2 > 0; i2--) {
        c3 = *in++;
        c3 ^= key3;
        c3 &= 0xff;
        r3 = (key3 >> 1) | (key3 << 15);
        key3 = r3 * 5 + 1;
        *out++ = c3;
    }
    return 0;
}

/* Sum (2 bytes) and name (8 bytes) follow the data.  Inlined by -speed. */
static int packed_size(register int size)
{
    return size + 10;
}

/* Encode a save block; returns its packed size. */
int save_encode_block(unsigned char *out, register unsigned char *in, int size)
{
    register int i;
    register int i2;
    register unsigned short sum = 0xa2f1;
    register int r;
    register unsigned int c;
    unsigned char *dst;
    register int r2;
    register unsigned char *p;
    register int k2;
    register unsigned char *q;
    register unsigned short key;
    register unsigned int c2;
    register unsigned short k3;
    register unsigned char *p2;

    p = in;
    for (i = size; i > 0; i--) {
        c = *p++;
        sum += c * 7;
    }
    q = out;
    p2 = in;
    key = sum;
    i2 = size;
    for (; i2 > 0; i2--) {
        c2 = *p2++;
        c2 ^= key;
        r = (key >> 1) | (key << 15);
        key = r * 5 + 1;
        *q++ = c2;
    }
    sum ^= 0xeb7d;
    r2 = sum;
    k2 = (r2 << 3) | (r2 >> 13);
    *q = k2;
    q++;
    *q = (unsigned short)k2 >> 8;
    q++;
    dst = q;
    k3 = k2;
    save_scramble_string(dst, (unsigned char *)g_save_scramble_key, k3);
    return packed_size(size);
}

/* Count the menu entries of each page and add up the save image size. */
void option_init_pages(void)
{
    register int i;
    register Image *image;
    register Page *page;
    register int n;
    register int h;
    register int *e;
    register StageState *s;

    page = g_option_pages;
    i = 7;
    do {
        e = page->entries;
        n = 0;
        while (*e) {
            n++;
            e++;
        }
        page->count = n;
        if (page->flags & 2) {
            if (page->flags & 4)
                h = 24;
            else
                h = 16;
            page->y = (300 - n * h) / n + h;
        }
        page++;
    } while (--i);
    image = g_save_layout;
    s = &g_option_menu;
    n = 0;
    for (; image->data; image++)
        n += image->width * image->height;
    s->unit = 0;
    s->size = n + 10;
    s->unk_48[0] = 0;
    save_calc_file_blocks();
}
