/* @unit 8c063de0-8c0641b4 @fill NOP -round=zero -speed */
#include "umachine.h"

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
static void copy32_once(void *src, void *dst)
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
static void copy32_loop(void *src, void *dst, unsigned int blocks)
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
    unsigned char in_col[4];
    unsigned char base_col[4];
    unsigned char off_col[4];
    unsigned char *pi;
    register unsigned char *pb;
    register unsigned char *po;
    int i;

    *(unsigned int *)in_col = color;
    pi = in_col;
    pb = base_col;
    po = off_col;
    for (i = 3; i > 0; i--) {
        unsigned int c = *pi++;
        if (c & 0x80) {
            *pb = 0xff;
            *po = (unsigned char)(c + 0x80);
        } else {
            *pb = (unsigned char)(c << 1);
            *po = 0;
        }
        pb++;
        po = po + 1;
    }
    *pb = *pi;
    *po = 0;
    *out_base = *(unsigned int *)base_col;
    *out_off = *(unsigned int *)off_col;
    if (0) { *out_base = i; *pb = 0xff; *po = 0; } /* SHC regalloc barrier */
}

void render_textured_sprite(unsigned int color, unsigned int list, TexDesc *tex, float x, float y, float z)
{
    register unsigned int tsp;
    unsigned int *sq;
    char *p;

    for (;;) { break; }
    if (list > 4) {
        return;
    }
    if (list == 0) {
        tsp = 0x20000000;
    } else {
        tsp = 0x94000000;
    }
    sq = &g_vertex_buffer_desc[list];
    QACR0 = QACR1 = (*sq) >> 24;
    p = (char *)((*sq & 0x03ffffff) | 0xe0000000);
    ((SqHeader *)p)->cmd = 0xa0800009;
    ((SqHeader *)p)->isp = 0x88000000;
    ((SqHeader *)p)->tsp = tsp | tex->tsp_size | 0x00b180c0;
    ((SqHeader *)p)->tcw = ((tex->vram_addr >> 3) & 0x001fffff) | tex->tex_ctrl;
    ((SqHeader *)p)->base_col = color;
    ((SqHeader *)p)->off_col = 0;
    prefetch(p);
    p += 32;
    ((SqSprite *)p)->z0 = ((SqSprite *)p)->z1 = ((SqSprite *)p)->z2 = z;
    ((SqSprite *)p)->cmd = 0xf0000000;
    ((SqSprite *)p)->x0 = ((SqSprite *)p)->x3 = x;
    x += (float)tex->width;
    ((SqSprite *)p)->x1 = ((SqSprite *)p)->x2 = x;
    ((SqSprite *)p)->y0 = ((SqSprite *)p)->y1 = y;
    y += (float)tex->height;
    ((SqSprite *)p)->y2 = ((SqSprite *)p)->y3 = y;
    prefetch(p);
    ((SqSprite *)p)->uv0 = 0;
    ((SqSprite *)p)->uv1 = 0x3f800000;
    ((SqSprite *)p)->uv2 = 0x3f803f80;
    prefetch(p + 32);
    p += 64;
    {
        unsigned int m = 0xfc000000;
        *sq = (m & *sq) | ((unsigned int)p & 0x03ffffff);
    }
}

void mem_copy_blocks32(void *src, void *dst, unsigned int size)
{
    unsigned int blocks;

    prefetch(src);
    if (((unsigned int)src & 7) != 0 || ((unsigned int)dst & 7) != 0) {
        goto copy_longs;
    }
    blocks = size >> 5;
    size = (size >> 2) & 3;
    if (blocks > 0) {
        do {
            copy32_once(src, dst);
            prefetch((char *)src + 32);
            src = (char *)src + 32;
            dst = (char *)dst + 32;
        } while (--blocks > 0);
    }
    if (size == 0) {
        return;
    }
copy_longs:
    {
        unsigned int *s = (unsigned int *)src;
        unsigned int *d = (unsigned int *)dst;
        size >>= 2;
        if (size > 0) {
            do {
                *d++ = *s++;
            } while (--size > 0);
        }
    }
}

void *mem_copy_aligned(void *dst, void *src, unsigned int size)
{
    unsigned int blocks;

    prefetch(src);
    if (((unsigned int)src & 7) == 0 && ((unsigned int)dst & 7) == 0) {
        blocks = size >> 5;
        if (blocks != 0) {
            copy32_loop(src, dst, blocks);
            blocks <<= 5;
            src = (char *)src + blocks;
            dst = (char *)dst + blocks;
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
    if (((unsigned int)src & 3) == 0 && ((unsigned int)dst & 3) == 0) {
copy_longs:
        {
            unsigned int *s = (unsigned int *)src;
            unsigned int *d = (unsigned int *)dst;
            unsigned int n = size >> 2;
            size &= 3;
            while (n--) {
                *d++ = *s++;
            }
            src = s;
            dst = d;
            if (size != 0) {
                goto copy_bytes;
            }
        }
    } else if (((unsigned int)src & 1) != 0 || ((unsigned int)dst & 1) != 0) {
copy_bytes:
        {
            unsigned char *s = (unsigned char *)src;
            unsigned char *d = (unsigned char *)dst;
            while (size--) {
                *d++ = *s++;
            }
            dst = d;
        }
    } else if (((unsigned int)src & 2) != 0 || ((unsigned int)dst & 2) != 0) {
copy_words:
        {
            unsigned short *s = (unsigned short *)src;
            unsigned short *d = (unsigned short *)dst;
            unsigned int n = size >> 1;
            size &= 1;
            while (n--) {
                *d++ = *s++;
            }
            dst = d;
            if (size != 0) {
                *(unsigned char *)d = *(unsigned char *)s;
            }
        }
    }
    return dst;
}
