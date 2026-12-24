/* @unit 8c0ee500-8c0ee620 @fill nop:00 -round=zero -speed */
/* Reads bits, bytes and words from JPEG data. */
#include "game/raw_access.h"

typedef struct {
    char *start;
    unsigned char *p;
    int bit;
    int size;
    int started;
} BitReader;

extern unsigned char g_jpeg_bit_masks[]; /* 1 << n */

void jpeg_init_bit_reader(BitReader *reader, char *data, int size)
{
    reader->start = data;
    reader->p = (unsigned char *)data;
    reader->bit = 7;
    reader->size = size;
    reader->started = 1;
}

int jpeg_read_bits(BitReader *reader, int count)
{
    unsigned int v = 0;
    int bit = reader->bit;
    unsigned char byte;

    while (count != 0) {
        if (bit < 0) {
            bit = 7;
            reader->p++;
            if (reader->started == 0) {
                reader->p++;
                reader->started = 1;
            }
            byte = *reader->p;
            if (byte == 0xFF) {
                byte = reader->p[1];
                if (byte != 0) {
                    reader->bit = bit;
                    return -byte;
                }
                reader->started = 0;
            }
        }
        v <<= 1;
        v |= ((*reader->p & g_jpeg_bit_masks[bit]) ? 1 : 0);
        bit--;
        count--;
    }
    reader->bit = bit;
    return v;
}

int jpeg_read_byte(BitReader *reader)
{
    char byte;

    if (reader->bit != 7) {
        reader->p++;
        reader->bit = 7;
    }
    byte = *(char *)reader->p;
    reader->p++;
    reader->started = 1;
    return byte;
}

int jpeg_read_word(BitReader *reader)
{
    int v;

    if (reader->bit != 7) {
        reader->p++;
        reader->bit = 7;
    }
    v = *reader->p;
    reader->p++;
    v = v << 8 | *reader->p;
    reader->p++;
    return v;
}
