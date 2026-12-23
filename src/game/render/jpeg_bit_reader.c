/* @unit 8c0ee500-8c0ee620 @fill nop:00 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    char *start;
    unsigned char *p;
    int bit;
    int size;
    int started;
} BitReader;

extern unsigned char g_jpeg_bit_masks[];       /* 1 << n */

void jpeg_init_bit_reader(BitReader *r, char *p, int size)
{
    r->start = p;
    r->p = (unsigned char *)p;
    r->bit = 7;
    r->size = size;
    r->started = 1;
}

int jpeg_read_bits(BitReader *r, int n)
{
    unsigned int v = 0;
    int bit = r->bit;
    unsigned char c;

    while (n != 0) {
        if (bit < 0) {
            bit = 7;
            r->p++;
            if (r->started == 0) {
                r->p++;
                r->started = 1;
            }
            c = *r->p;
            if (c == 0xFF) {
                c = r->p[1];
                if (c != 0) {
                    r->bit = bit;
                    return -c;
                }
                r->started = 0;
            }
        }
        v <<= 1;
        v |= ((*r->p & g_jpeg_bit_masks[bit]) ? 1 : 0);
        bit--;
        n--;
    }
    r->bit = bit;
    return v;
}

int jpeg_read_byte(BitReader *r)
{
    char c;

    if (r->bit != 7) {
        r->p++;
        r->bit = 7;
    }
    c = *(char *)r->p;
    r->p++;
    r->started = 1;
    return c;
}

int jpeg_read_word(BitReader *r)
{
    int v;

    if (r->bit != 7) {
        r->p++;
        r->bit = 7;
    }
    v = *r->p;
    r->p++;
    v = v << 8 | *r->p;
    r->p++;
    return v;
}
