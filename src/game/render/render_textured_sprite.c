/* @unit 8c063de0-8c0641b4 @fill NOP -round=zero -speed */
/* A textured rectangle with blending; also a colour split and fast memory copies. */
#include "umachine.h"
#include "game/sc_ui_defs.h"

#define STORE_QUEUE 0xE0000000          /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF          /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000           /* the bits kept in the write pointer */

#define QACR0 (*(unsigned int *)0xff000038)
#define QACR1 (*(unsigned int *)0xff00003c)

extern unsigned int *g_vertex_buffer_desc;

typedef struct {
    unsigned int unk_00, unk_04;
    unsigned int tex_ctrl;
    unsigned int width;
    unsigned int height;
    unsigned int unk_14, unk_18;
    unsigned int vram_addr;
    unsigned int unk_20, unk_24, unk_28, unk_2c;
    unsigned int tsp_size;
} TexDesc;

typedef struct {
    unsigned int cmd;
    unsigned int isp;
    unsigned int tsp;
    unsigned int tcw;
    unsigned int base_col;
    unsigned int off_col;
    unsigned int pad0, pad1;
} SqHeader;

typedef struct {
    unsigned int cmd;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    unsigned int pad;
    unsigned int uv0;
    unsigned int uv1;
    unsigned int uv2;
} SqSprite;

#pragma inline_asm(copy32_once)
static void copy32_once(void *source, void *dest)
{
    FSCHG
    FMOV @R4+,DR0
    FMOV @R4+,DR2
    FMOV @R4+,DR4
    FMOV @R4+,DR6
    ADD #32,R5
    FMOV DR6,@-R5
    FMOV DR4,@-R5
    FMOV DR2,@-R5
    FMOV DR0,@-R5
    FSCHG
}

#pragma inline_asm(copy32_loop)
static void copy32_loop(void *source, void *dest, unsigned int blocks)
{
    FSCHG
    MOV #0,R0
L9901:
    ADD #-1,R6
    FMOV @R4+,DR0
    FMOV @R4+,DR2
    FMOV @R4+,DR4
    FMOV @R4+,DR6
    ADD #32,R5
    PREF @R4
    CMP/GT R0,R6
    FMOV DR6,@-R5
    FMOV DR4,@-R5
    FMOV DR2,@-R5
    FMOV DR0,@-R5
    ADD #32,R5
    BT L9901
    NOP
    FSCHG
}

void color_split_over_range(unsigned int color, unsigned int *out_base, unsigned int *out_off)
{
    unsigned char in_color[4];
    unsigned char base_color[4];
    unsigned char off_color[4];
    unsigned char *in;
    register unsigned char *base;
    register unsigned char *over;
    int i;

    *(unsigned int *)in_color = color;
    in = in_color;
    base = base_color;
    over = off_color;
    for (i = 3; i > 0; i--) {
        unsigned int channel = *in++;
        if (channel & 0x80) {
            *base = 0xff;
            *over = (unsigned char)(channel + 0x80);
        } else {
            *base = (unsigned char)(channel << 1);
            *over = 0;
        }
        base++;
        over = over + 1;
    }
    *base = *in;
    *over = 0;
    *out_base = *(unsigned int *)base_color;
    *out_off = *(unsigned int *)off_color;
    if (0) { *out_base = i; *base = 0xff; *over = 0; } /* SHC regalloc barrier */
}

void render_textured_sprite(unsigned int color, unsigned int list, TexDesc *texture, float x, float y, float z)
{
    register unsigned int blend_bits;
    unsigned int *write_place;
    char *packet;

    for (;;) { break; }
    if (list > 4) {
        return;
    }
    if (list == 0) {
        blend_bits = SC_BLEND_OPAQUE;
    } else {
        blend_bits = SC_BLEND_ALPHA;
    }
    write_place = &g_vertex_buffer_desc[list];
    QACR0 = QACR1 = (*write_place) >> 24;
    packet = (char *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
    ((SqHeader *)packet)->cmd = SC_PCW_SPRITE;
    ((SqHeader *)packet)->isp = SC_ISP_DEPTH_GREATER;
    ((SqHeader *)packet)->tsp = blend_bits | texture->tsp_size | 0x00b180c0;
    ((SqHeader *)packet)->tcw = ((texture->vram_addr >> 3) & SC_TCW_ADDRESS) | texture->tex_ctrl;
    ((SqHeader *)packet)->base_col = color;
    ((SqHeader *)packet)->off_col = 0;
    prefetch(packet);
    packet += 32;
    ((SqSprite *)packet)->z0 = ((SqSprite *)packet)->z1 = ((SqSprite *)packet)->z2 = z;
    ((SqSprite *)packet)->cmd = SC_TA_VERTEX_END;
    ((SqSprite *)packet)->x0 = ((SqSprite *)packet)->x3 = x;
    x += (float)texture->width;
    ((SqSprite *)packet)->x1 = ((SqSprite *)packet)->x2 = x;
    ((SqSprite *)packet)->y0 = ((SqSprite *)packet)->y1 = y;
    y += (float)texture->height;
    ((SqSprite *)packet)->y2 = ((SqSprite *)packet)->y3 = y;
    prefetch(packet);
    ((SqSprite *)packet)->uv0 = 0;
    ((SqSprite *)packet)->uv1 = 0x3f800000;
    ((SqSprite *)packet)->uv2 = 0x3f803f80;
    prefetch(packet + SC_CACHE_LINE);
    packet += 64;
    {
        unsigned int queue_bits = QUEUE_AREA;
        *write_place = (queue_bits & *write_place) | ((unsigned int)packet & QUEUE_OFFSET);
    }
}

void mem_copy_blocks32(void *source, void *dest, unsigned int size)
{
    unsigned int blocks;

    prefetch(source);
    if (((unsigned int)source & 7) != 0 || ((unsigned int)dest & 7) != 0) {
        goto copy_longs;
    }
    blocks = size >> 5;
    size = (size >> 2) & 3;
    if (blocks > 0) {
        do {
            copy32_once(source, dest);
            prefetch((char *)source + SC_CACHE_LINE);
            source = (char *)source + 32;
            dest = (char *)dest + 32;
        } while (--blocks > 0);
    }
    if (size == 0) {
        return;
    }
copy_longs:
    {
        unsigned int *from = (unsigned int *)source;
        unsigned int *to = (unsigned int *)dest;
        size >>= 2;
        if (size > 0) {
            do {
                *to++ = *from++;
            } while (--size > 0);
        }
    }
}

/* Copies size bytes and returns the end of the copy. How it copies depends on what both addresses have in common:
 * blocks of 32 bytes through the cache, then words, half words or single bytes. Each kind goes on to the next
 * smaller one for what is left over. */
void *mem_copy_aligned(void *dest, void *source, unsigned int size)
{
    unsigned int blocks;

    prefetch(source);
    if (((unsigned int)source & 7) == 0 && ((unsigned int)dest & 7) == 0) {
        blocks = size >> 5;
        if (blocks != 0) {
            copy32_loop(source, dest, blocks);
            blocks <<= 5;
            source = (char *)source + blocks;
            dest = (char *)dest + blocks;
        }
        size &= 31;
        if ((size & 3) == 0) {
            goto copy_longs;
        }
        if ((size & 1) == 0) {
            goto copy_words;
        } else {
            goto copy_bytes;
        }
    }
    if (((unsigned int)source & 3) == 0 && ((unsigned int)dest & 3) == 0) {
copy_longs:
        {
            unsigned int *from = (unsigned int *)source;
            unsigned int *to = (unsigned int *)dest;
            unsigned int left = size >> 2;
            size &= 3;
            while (left--) {
                *to++ = *from++;
            }
            source = from;
            dest = to;
            if (size != 0) {
                goto copy_bytes;
            }
        }
    } else if (((unsigned int)source & 1) != 0 || ((unsigned int)dest & 1) != 0) {
copy_bytes:
        {
            unsigned char *from = (unsigned char *)source;
            unsigned char *to = (unsigned char *)dest;
            while (size--) {
                *to++ = *from++;
            }
            dest = to;
        }
    } else if (((unsigned int)source & 2) != 0 || ((unsigned int)dest & 2) != 0) {
copy_words:
        {
            unsigned short *from = (unsigned short *)source;
            unsigned short *to = (unsigned short *)dest;
            unsigned int left = size >> 1;
            size &= 1;
            while (left--) {
                *to++ = *from++;
            }
            dest = to;
            if (size != 0) {
                *(unsigned char *)to = *(unsigned char *)from;
            }
        }
    }
    return dest;
}
