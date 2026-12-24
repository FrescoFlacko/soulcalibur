/* @unit 8c225c80-8c227120 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -noloop -speed */
/* Kamui texture surfaces: creation, loading, reading back, freeing, storage
   sizes and single level reloads. The structure follows the Sonic Adventure decompilation's
   kmtex_kamui_lib.c, checked against this ROM. */
typedef unsigned int U32;
typedef unsigned char U8;
#define SURFACE_SMALL_VQ 3
#define FLAG_MIPMAP 0x01
#define FLAG_VQ 0x08
#define FLAG_PALETTE 0x20
#define FORMAT_4BPP 0x28000000
#define FORMAT_8BPP 0x30000000
#define CODEBOOK_SIZE 0x800
#define CACHE_LINE 32
typedef struct {
    U32 type;
    int bit_depth;
    U32 pixel_format;
    U32 width;
    U32 height;
    U32 size;
    U32 flags;
    U32 *pixels;
    U32 virtual_and_physical[2];
} KmSurface;
/* indexed by level: a level n side is 1 << n texels */
extern const U32 k_kmtex_small_vq_sizes[]; /* small VQ codebook bytes */
extern const U32 k_kmtex_small_vq_mipmap_sizes[]; /* the same with mipmaps */
extern const U32 k_kmtex_16bpp_mipmap_offsets[]; /* 16-bit level offset */
extern const U32 k_kmtex_16bpp_mipmap_sizes[]; /* 16-bit level bytes */
extern const U32 k_kmtex_mipmap_chain_sizes[]; /* 16-bit mipmap chain bytes */
extern const U32 k_kmtex_vq_index_sizes[]; /* VQ level index bytes */
extern const U32 k_kmtex_vq_mipmap_index_sizes[]; /* VQ index chain end */
extern const U32 k_kmtex_8bpp_mipmap_offsets[]; /* 8-bit level offset */
extern const U32 k_kmtex_8bpp_mipmap_sizes[]; /* 8-bit level bytes */
extern const U32 k_kmtex_4bpp_mipmap_offsets[]; /* 4-bit level offset */
extern const U32 k_kmtex_4bpp_mipmap_sizes[]; /* 4-bit level bytes */
extern void kmiPurgeCache(void *line);
extern int kmiCopyToFrameBuffer(U32 target, U32 *source, U32 bytes);
extern int kmiCopyFromFrameBuffer(U32 *target, U32 source, U32 bytes);
int kmtex_GetTextureLevel(int width, int height);
void kmtex_calc_surface_size(KmSurface *surface);
U32 kmtex_calc_linear_size(KmSurface *surface);
U32 kmtex_calc_vq_size(KmSurface *surface);
U32 kmtex_calc_palette_size(KmSurface *surface);
U32 kmtex_calc_small_vq_size(KmSurface *surface);
/* the kinds of a texture type (bits 8 to 15) */
#define KIND_BMP 0x0e00
#define KIND_BMP_MM 0x0f00
#define KIND_TWIDDLED 0x0100
#define KIND_TWIDDLED_MM 0x0200
#define KIND_VQ 0x0300
#define KIND_VQ_MM 0x0400
#define KIND_PALETTE4 0x0500
#define KIND_PALETTE4_MM 0x0600
#define KIND_PALETTE8 0x0700
#define KIND_PALETTE8_MM 0x0800
#define KIND_RECTANGLE 0x0900
#define KIND_STRIDE 0x0b00
#define KIND_TWIDDLED_RECTANGLE 0x0d00
#define KIND_SMALL_VQ 0x1000
#define KIND_SMALL_VQ_MM 0x1100
#define FLAG_TWIDDLED 0x04
#define FLAG_STRIDE 0x10
#define ERROR_MEMORY 3
#define ERROR_TYPE 4
#define ERROR_ADDRESS 7
#define ERROR_HARDWARE 8
#define ERROR_BLOCK 12
#define TEXTURE_CONTROL 0x0e4
#define TA_YUV_BASE 0x148
#define TA_YUV_CONTROL 0x14c
#define DMA_QUEUE_FULL 256
#define MIPMAP16_START 4
#define IS_SMALL_VQ(s) (((s)->type & 0xffff) == SURFACE_SMALL_VQ)
#define IS_TWIDDLED_CHAIN(s)                                                                  \
    (((s)->flags & FLAG_TWIDDLED) && ((s)->flags & FLAG_MIPMAP) && !((s)->flags & FLAG_VQ) && \
     !((s)->flags & FLAG_PALETTE))
typedef struct {
    unsigned char version_to_tsp_size[0x9c];
    int palette_mode;
} KmHardware;
extern KmHardware *volatile kmiHardwareResource;
extern U32 kmiReadRegister(int offset);
extern void kmiWriteRegister(int offset, U32 value);
extern int kmiTXalloc(U32 size, KmSurface *surface); /* allocate */
extern int kmiABSalloc(U32 size, KmSurface *surface); /* allocate at an address */
extern int kmiVQalloc(KmSurface *surface); /* allocate small VQ */
extern int kmiFBfree(int address); /* free */
extern int kmiVQFBfree(KmSurface *surface); /* free small VQ */
extern int kmiFBgetfreemem(int *bank0, int *bank1, int *vq, int *largest);
extern void kmiFBSortQueue(void);
extern int kmiFBGarbageCollect(void);
extern int kmiDMAtoTARequest(U32 target, U32 *source, U32 size, int mode, U32 **handle);
extern void kmiWaitForFinishDMA(U32 handle);
extern void kmiDefaultInterruptHandler(int reason);
extern int kmiCopyFromPVRMemory(U32 *target, U32 *source, U32 bytes);
int kmtex_CheckTextureFormat(KmSurface *surface, int width, int height, int type);
int kmtex_load_mipmap_chain(U32 target, U32 *texture, int width);
int kmtex_get_mipmap_chain(U32 *texture, U32 source, int width);
int kmtex_load_small_vq(U32 target, U8 *texture, int width, U32 flags);
int kmtex_get_small_vq(U8 *texture, U32 source, int width, U32 flags);
int kmtex_reload_mipmap_4bpp(KmSurface *surface, U8 *texture, int width);
int kmtex_reload_mipmap_8bpp(KmSurface *surface, U8 *texture, int width);
int kmtex_reload_mipmap_16bpp(KmSurface *surface, U8 *texture, int width);
int kmtex_reload_mipmap_vq(KmSurface *surface, U8 *texture, int width);

int kmSetStrideWidth(int width)
{
    int stride = (width & (31 << 5)) >> 5;
    U32 value;

    value = (kmiReadRegister(TEXTURE_CONTROL) & ~31) | stride;
    kmiWriteRegister(TEXTURE_CONTROL, value);
    return 0;
}

int kmCreateTextureSurface(KmSurface *surface, int width, int height, int type)
{
    int status;

    status = kmtex_CheckTextureFormat(surface, width, height, type);
    if (status != 0) {
        return status;
    }
    if (IS_SMALL_VQ(surface)) {
        status = kmiVQalloc(surface);
    } else {
        status = kmiTXalloc(surface->size, surface);
    }
    if (status == ERROR_MEMORY) {
        kmiDefaultInterruptHandler(3);
    }
    return status;
}

/* two surfaces of one description */
int kmCreateCombinedTextureSurface(KmSurface *first, KmSurface *second, int width, int height,
                                   int type)
{
    int status;

    status = kmtex_CheckTextureFormat(first, width, height, type);
    if (status != 0) {
        return status;
    }
    second->type = first->type;
    second->bit_depth = first->bit_depth;
    second->pixel_format = first->pixel_format;
    second->width = first->width;
    second->height = first->height;
    second->size = first->size;
    second->flags = first->flags;
    if (IS_SMALL_VQ(first)) {
        status = kmiVQalloc(first);
        if (status == ERROR_MEMORY) {
            kmiDefaultInterruptHandler(3);
        } else {
            status = kmiVQalloc(second);
            if (status == ERROR_MEMORY) {
                kmiVQFBfree(first);
                kmiDefaultInterruptHandler(3);
            }
        }
    } else {
        status = kmiTXalloc(first->size, first);
        if (status == ERROR_MEMORY) {
            kmiDefaultInterruptHandler(3);
        } else {
            status = kmiTXalloc(second->size, second);
            if (status == ERROR_MEMORY) {
                kmiFBfree((int)first->pixels);
                kmiDefaultInterruptHandler(3);
            }
        }
    }
    return status;
}

/* several surfaces in one block: the block is allocated to find its place,
   freed, and claimed again a surface at a time */
int kmCreateContiguousTextureSurface(KmSurface *surface, int count, int width, int height, int type)
{
    int status = 0;
    int size;
    U32 *next;
    int i;
    int j;

    status = kmtex_CheckTextureFormat(surface, width, height, type);
    if (status != 0) {
        return status;
    }
    if (IS_SMALL_VQ(surface)) {
        return ERROR_TYPE;
    }
    if (count > 1) {
        for (i = 1; i < count; i = i + 1) {
            surface[i].type = surface->type;
            surface[i].bit_depth = surface->bit_depth;
            surface[i].pixel_format = surface->pixel_format;
            surface[i].width = surface->width;
            surface[i].height = surface->height;
            surface[i].size = surface->size;
            surface[i].flags = surface->flags;
        }
    }
    size = surface->size * count;
    status = kmiTXalloc(size, surface);
    if (status == ERROR_MEMORY) {
        kmiDefaultInterruptHandler(3);
    } else {
        next = surface->pixels;
        kmiFBfree((int)surface->pixels);
        for (i = 0; i < count; i++) {
            surface[i].pixels = next;
            status = kmiABSalloc(surface[i].size, &surface[i]);
            next += surface[i].size / 4;
            if (status == ERROR_MEMORY) {
                /* the surfaces before the failed one are not freed */
                surface += i;
                for (j = 0; j < i; j++) {
                    kmiFBfree((int)surface->pixels);
                }
                kmiDefaultInterruptHandler(3);
                return status;
            }
        }
    }
    return status;
}

int kmLoadTexture(KmSurface *surface, U32 *texture, int make_mipmaps, int dither)
{
    if (make_mipmaps == 1 || dither == 1) {
        return ERROR_TYPE;
    }
    if (IS_SMALL_VQ(surface)) {
        kmtex_load_small_vq((U32)surface->pixels, (U8 *)texture, surface->width, surface->flags);
    } else if (IS_TWIDDLED_CHAIN(surface)) {
        kmtex_load_mipmap_chain((U32)surface->pixels, texture, surface->width);
    } else {
        kmiCopyToFrameBuffer((U32)surface->pixels, texture, surface->size);
    }
    return 0;
}

/* one block of a texture, block_size in units of 32 bytes */
int kmLoadTextureBlock(KmSurface *surface, U32 *texture, U32 block, U32 block_size)
{
    U32 start;
    U32 rest;

    if (IS_SMALL_VQ(surface)) {
        return ERROR_TYPE;
    } else if (IS_TWIDDLED_CHAIN(surface)) {
        start = MIPMAP16_START;
    } else {
        start = 0;
    }
    block_size *= 32;
    start += block * block_size;
    rest = surface->size - start;
    if (start >= surface->size) {
        return ERROR_BLOCK;
    }
    if (rest > block_size) {
        rest = block_size;
    }
    start += (U32)surface->pixels;
    kmiCopyToFrameBuffer(start, texture, rest);
    return 0;
}

int kmLoadTexturePart(KmSurface *surface, U32 *texture, U32 offset, U32 size)
{
    U32 position;
    U32 skip;
    U32 start;
    U32 rest;

    position = offset & ~3;
    size &= ~3;
    if (size == 0) {
        return 0;
    }
    if (IS_SMALL_VQ(surface)) {
        return ERROR_TYPE;
    } else if (IS_TWIDDLED_CHAIN(surface)) {
        skip = MIPMAP16_START;
    } else {
        skip = 0;
    }
    start = position + skip;
    rest = surface->size - start;
    if (start >= surface->size) {
        return ERROR_ADDRESS;
    }
    if (rest > size) {
        rest = size;
    }
    start += (U32)surface->pixels;
    kmiCopyToFrameBuffer(start, texture, rest);
    return 0;
}

/* a rectangle of a 16-bit untwiddled texture */
int kmLoadRectangleTexturePart(KmSurface *surface, U32 *texture, U32 width, U32 height, U32 to_x,
                               U32 to_y, U32 from_x, U32 from_y, U32 from_width)
{
    U32 target;
    U32 row;
    U32 pitch;
    U32 source_pitch;
    U32 texels;
    U32 *source;
    U32 y;

    if ((surface->flags & FLAG_TWIDDLED) || (surface->flags & FLAG_MIPMAP) ||
        (surface->flags & FLAG_VQ) || (surface->flags & FLAG_PALETTE)) {
        return ERROR_TYPE;
    }
    texels = surface->width;
    pitch = texels;
    pitch <<= 1;
    row = width * 2;
    target = (to_y * pitch) + (to_x * 2);
    target += (U32)surface->pixels;
    if (from_width == 0) {
        source = texture;
        source_pitch = row;
    } else {
        source_pitch = from_width * 2;
        source = texture + (((from_y * source_pitch) + (from_x * 2)) / 4);
    }
    for (y = 0; y < height; y++) {
        kmiCopyToFrameBuffer(target, source, row);
        target += pitch;
        source += source_pitch / 4;
    }
    return 0;
}

/* a texture through the tile accelerator's YUV converter; width and height
   count the textures */
int kmLoadYUVTexture(KmSurface *surface, U32 *texture, int width, int height, int format, int wait)
{
    int is_422;
    int several;
    U32 last_column;
    U32 last_row;
    U32 blocks;
    U32 size;
    U32 control;
    U32 dma;
    U32 *handle;
    int result;

    if ((U32)texture & (CACHE_LINE - 1)) {
        return ERROR_ADDRESS;
    }
    if ((surface->flags & FLAG_MIPMAP) || (surface->flags & FLAG_TWIDDLED) ||
        (surface->flags & FLAG_VQ) || (surface->flags & FLAG_PALETTE) ||
        !(surface->pixel_format & 0x18000000)) {
        return ERROR_TYPE;
    }
    switch (format) {
    case 6:
        is_422 = 0;
        break;
    case 3:
        is_422 = 1;
        break;
    default:
        return ERROR_TYPE;
    }
    if (width < 1 || width > 64) {
        return ERROR_TYPE;
    }
    if (height < 1 || height > 64) {
        return ERROR_TYPE;
    }
    if (width * height >= 2) {
        several = 1;
        last_column = width - 1;
        last_row = height - 1;
    } else {
        several = 0;
        last_column = (surface->width / 16) - 1;
        last_row = (surface->height / 16) - 1;
    }
    blocks = (last_column + 1) * (last_row + 1);
    if (!is_422) {
        if (!several) {
            size = blocks * 384;
        } else {
            size = width * height * 384;
        }
    } else {
        if (!several) {
            size = blocks * 512;
        } else {
            size = width * height * 512;
        }
    }
    control = (is_422 & 1) << 24 | (several & 1) << 16 | (last_row & 63) << 8 | (last_column & 63);
    kmiWriteRegister(TA_YUV_CONTROL, control);
    kmiWriteRegister(TA_YUV_BASE, (U32)surface->pixels & 0x00fffff8);
    result = DMA_QUEUE_FULL;
    while (result == DMA_QUEUE_FULL) {
        result = kmiDMAtoTARequest(0x10800000, texture, size, 24, &handle);
        dma = *handle;
    }
    if (result != 0) {
        return ERROR_HARDWARE;
    }
    if (wait == 1) {
        kmiWaitForFinishDMA(dma);
    }
    return 0;
}

int kmLoadVQCodebook(KmSurface *surface, U32 *texture)
{
    int status = 0;
    U32 size;
    int level;

    if (IS_SMALL_VQ(surface)) {
        level = kmtex_GetTextureLevel(surface->width, surface->width);
        if (surface->flags & FLAG_MIPMAP) {
            size = k_kmtex_small_vq_mipmap_sizes[level];
        } else {
            size = k_kmtex_small_vq_sizes[level];
        }
        kmiCopyToFrameBuffer((U32)surface->pixels, texture, size);
    } else if (surface->flags & FLAG_VQ) {
        kmiCopyToFrameBuffer((U32)surface->pixels, texture, CODEBOOK_SIZE);
    } else {
        status = ERROR_TYPE;
    }
    return status;
}

int kmFreeTexture(KmSurface *surface)
{
    int status;

    if (IS_SMALL_VQ(surface)) {
        status = kmiVQFBfree(surface);
    } else {
        status = kmiFBfree((int)surface->pixels);
    }
    return status;
}

int kmGetFreeTextureMem(U32 *total, U32 *largest_block)
{
    int bank0;
    int bank1;
    int vq;
    int largest;
    int status;

    status = kmiFBgetfreemem(&bank0, &bank1, &vq, &largest);
    *total = bank0 + bank1 + vq;
    *largest_block = largest;
    return status;
}

int kmReLoadMipmap(KmSurface *surface, void *texture, int width)
{
    int status;

    if (surface->pixel_format == FORMAT_4BPP && (surface->flags & FLAG_MIPMAP)) {
        status = kmtex_reload_mipmap_4bpp(surface, texture, width);
    } else if (surface->pixel_format == FORMAT_8BPP && (surface->flags & FLAG_MIPMAP)) {
        status = kmtex_reload_mipmap_8bpp(surface, texture, width);
    } else if (IS_SMALL_VQ(surface)) {
        status = kmtex_reload_mipmap_vq(surface, texture, width);
    } else if (surface->flags & FLAG_VQ) {
        status = kmtex_reload_mipmap_vq(surface, texture, width);
    } else if ((surface->flags & FLAG_TWIDDLED) && (surface->flags & FLAG_MIPMAP)) {
        status = kmtex_reload_mipmap_16bpp(surface, texture, width);
    } else {
        status = ERROR_TYPE;
    }
    return status;
}

int kmGetTexture(U32 *texture, KmSurface *surface)
{
    if ((surface->type & 3) == 1) {
        kmiCopyFromPVRMemory(texture, surface->pixels, surface->size);
    } else if (IS_SMALL_VQ(surface)) {
        kmtex_get_small_vq((U8 *)texture, (U32)surface->pixels, surface->width, surface->flags);
    } else if (IS_TWIDDLED_CHAIN(surface)) {
        kmtex_get_mipmap_chain(texture, (U32)surface->pixels, surface->width);
    } else {
        kmiCopyFromFrameBuffer(texture, (U32)surface->pixels, surface->size);
    }
    return 0;
}

int kmGarbageCollectTexture(void)
{
    int status;

    kmiFBSortQueue();
    status = kmiFBGarbageCollect();
    return status;
}

/* fills in a surface from its size and texture type */
int kmtex_CheckTextureFormat(KmSurface *surface, int width, int height, int type)
{
    int status = 0;
    int kind = type & 0xff00;
    int format = type & 0xff;

    if (kind == KIND_SMALL_VQ || kind == KIND_SMALL_VQ_MM) {
        surface->type = SURFACE_SMALL_VQ;
    } else {
        surface->type = 2;
    }
    if (kind == KIND_PALETTE4 || kind == KIND_PALETTE4_MM) {
        if (kmiHardwareResource->palette_mode == 3) {
            surface->bit_depth = 3;
        } else {
            surface->bit_depth = 1;
        }
        surface->pixel_format = FORMAT_4BPP;
    } else if (kind == KIND_PALETTE8 || kind == KIND_PALETTE8_MM) {
        if (kmiHardwareResource->palette_mode == 3) {
            surface->bit_depth = 3;
        } else {
            surface->bit_depth = 1;
        }
        surface->pixel_format = FORMAT_8BPP;
    } else {
        surface->bit_depth = 1;
        switch (format) {
        case 0:
            surface->pixel_format = 0;
            break;
        case 1:
            surface->pixel_format = 0x08000000;
            break;
        case 2:
            surface->pixel_format = 0x10000000;
            break;
        case 3:
            surface->pixel_format = 0x18000000;
            break;
        case 4:
            surface->pixel_format = 0x20000000;
            break;
        default:
            status = ERROR_TYPE;
            break;
        }
    }
    surface->width = width;
    surface->height = height;
    switch (width) {
    case 8:
    case 16:
    case 32:
    case 64:
    case 128:
    case 256:
    case 512:
    case 1024:
        break;
    default:
        status = ERROR_TYPE;
        break;
    }
    switch (height) {
    case 8:
    case 16:
    case 32:
    case 64:
    case 128:
    case 256:
    case 512:
    case 1024:
        break;
    default:
        status = ERROR_TYPE;
        break;
    }
    /* the other kinds must be square */
    if (kind != KIND_RECTANGLE && kind != KIND_STRIDE && kind != KIND_TWIDDLED_RECTANGLE &&
        kind != KIND_PALETTE4 && kind != KIND_PALETTE8 && width != height) {
        status = ERROR_TYPE;
    }
    surface->flags = 0;
    if (kind == KIND_BMP_MM || kind == KIND_TWIDDLED_MM || kind == KIND_VQ_MM ||
        kind == KIND_SMALL_VQ_MM || kind == KIND_PALETTE4_MM || kind == KIND_PALETTE8_MM) {
        surface->flags |= FLAG_MIPMAP;
    }
    if (kind == KIND_BMP || kind == KIND_BMP_MM || kind == KIND_TWIDDLED ||
        kind == KIND_TWIDDLED_MM || kind == KIND_TWIDDLED_RECTANGLE) {
        surface->flags |= FLAG_TWIDDLED;
    }
    if (kind == KIND_VQ || kind == KIND_VQ_MM || kind == KIND_SMALL_VQ ||
        kind == KIND_SMALL_VQ_MM) {
        surface->flags |= FLAG_VQ;
        surface->flags |= FLAG_TWIDDLED;
    }
    if (kind == KIND_STRIDE) {
        surface->flags |= FLAG_STRIDE;
    }
    if (kind == KIND_PALETTE4 || kind == KIND_PALETTE4_MM || kind == KIND_PALETTE8 ||
        kind == KIND_PALETTE8_MM) {
        surface->flags |= FLAG_PALETTE;
        surface->flags |= FLAG_TWIDDLED;
    }
    kmtex_calc_surface_size(surface);
    return status;
}

/* the mipmap level of the shorter side */
int kmtex_GetTextureLevel(int width, int height)
{
    if (width >= height) {
        width = height;
    }
    switch (width) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 4:
        return 2;
    case 8:
        return 3;
    case 16:
        return 4;
    case 32:
        return 5;
    case 64:
        return 6;
    case 128:
        return 7;
    case 256:
        return 8;
    case 512:
        return 9;
    case 1024:
        return 10;
    default:
        return 3;
    }
}

void kmtex_calc_surface_size(KmSurface *surface)
{
    U32 size;

    if ((surface->type & 0xffff) == SURFACE_SMALL_VQ) {
        size = kmtex_calc_small_vq_size(surface);
    } else if (surface->flags & FLAG_VQ) {
        size = kmtex_calc_vq_size(surface);
    } else if (surface->flags & FLAG_PALETTE) {
        size = kmtex_calc_palette_size(surface);
    } else {
        size = kmtex_calc_linear_size(surface);
    }
    surface->size = size;
}

/* bytes of a 16-bit or 32-bit texture */
U32 kmtex_calc_linear_size(KmSurface *surface)
{
    U32 u = surface->width;
    U32 v = surface->height;
    U32 n;
    U32 size = u * v;

    if (surface->flags & FLAG_MIPMAP) {
        u >>= 1;
        v >>= 1;
        n = u < v ? u : v;
        while (n > 1) {
            size += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        if (u == v) {
            size += 4;
        } else {
            size += u * v;
        }
    }
    if (surface->bit_depth == 1) {
        size <<= 1;
    } else {
        size <<= 2;
    }
    return size;
}

/* bytes of a VQ texture with a full codebook */
U32 kmtex_calc_vq_size(KmSurface *surface)
{
    U32 u = surface->width >> 1;
    U32 v = surface->height >> 1;
    U32 n;
    U32 size = u * v;

    if (surface->flags & FLAG_MIPMAP) {
        u >>= 1;
        v >>= 1;
        n = u < v ? u : v;
        while (n > 1) {
            size += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        if (u == v) {
            size += 2;
        } else {
            size += u * v;
        }
        size += 10;
    } else if (surface->width == 8 && surface->height == 8) {
        size += 16;
    }
    size += CODEBOOK_SIZE;
    return size;
}

/* bytes of a palettized texture */
U32 kmtex_calc_palette_size(KmSurface *surface)
{
    U32 u = surface->width;
    U32 v = surface->height;
    U32 n;
    U32 size = u * v;

    if (surface->flags & FLAG_MIPMAP) {
        u >>= 1;
        v >>= 1;
        n = u < v ? u : v;
        while (n > 1) {
            size += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        if (u == v) {
            size += 1;
        } else {
            size += u * v;
        }
        if (surface->pixel_format == FORMAT_4BPP) {
            size += 43;
        } else {
            size += 11;
        }
    }
    if (surface->pixel_format == FORMAT_4BPP) {
        if (size == 1) {
            size = 1;
        } else {
            size >>= 1;
        }
    }
    return size;
}

/* bytes of a small VQ texture */
U32 kmtex_calc_small_vq_size(KmSurface *surface)
{
    U32 u;
    U32 v;
    U32 n;
    U32 size;
    int level;

    u = surface->width >> 1;
    v = surface->height >> 1;
    size = u * v;
    level = kmtex_GetTextureLevel(surface->width, surface->height);

    if (surface->flags & FLAG_MIPMAP) {
        u >>= 1;
        v >>= 1;
        n = u < v ? u : v;
        while (n > 1) {
            size += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        if (u == v) {
            size += 2;
        } else {
            size += u * v;
        }
        size += 10;
        size += k_kmtex_small_vq_mipmap_sizes[level];
    } else {
        size += k_kmtex_small_vq_sizes[level];
    }
    return size;
}

/* load a 16-bit mipmap chain; its first word is unused */
int kmtex_load_mipmap_chain(U32 offset, U32 *texture, int width)
{
    U32 *source = texture;
    U32 target = offset + 4;
    int level = kmtex_GetTextureLevel(width, width);

    return kmiCopyToFrameBuffer(target, source, k_kmtex_mipmap_chain_sizes[level] + 4);
}

/* read a 16-bit mipmap chain back */
int kmtex_get_mipmap_chain(U32 *texture, U32 offset, int width)
{
    U32 source = offset + 4;
    U32 *target = texture;
    int level = kmtex_GetTextureLevel(width, width);

    return kmiCopyFromFrameBuffer(target, source, k_kmtex_mipmap_chain_sizes[level]);
}

/* load a small VQ texture: codebook, then the indices after a full codebook */
int kmtex_load_small_vq(U32 offset, U8 *texture, int width, U32 flags)
{
    U32 target = offset;
    U32 codebook;
    U32 indices;
    int level = kmtex_GetTextureLevel(width, width);

    if (flags & FLAG_MIPMAP) {
        codebook = k_kmtex_small_vq_mipmap_sizes[level];
        indices = k_kmtex_vq_mipmap_index_sizes[level] + 10;
    } else {
        codebook = k_kmtex_small_vq_sizes[level];
        indices = k_kmtex_vq_index_sizes[level];
    }
    kmiCopyToFrameBuffer(target, (U32 *)texture, codebook);
    texture += codebook;
    target = target + CODEBOOK_SIZE;
    return kmiCopyToFrameBuffer(target, (U32 *)texture, indices);
}

/* read a small VQ texture back */
int kmtex_get_small_vq(U8 *texture, U32 offset, int width, U32 flags)
{
    U8 *target = texture;
    U32 codebook;
    U32 indices;
    int level = kmtex_GetTextureLevel(width, width);

    if (flags & FLAG_MIPMAP) {
        codebook = k_kmtex_small_vq_mipmap_sizes[level];
        indices = k_kmtex_vq_mipmap_index_sizes[level] + 10;
    } else {
        codebook = k_kmtex_small_vq_sizes[level];
        indices = k_kmtex_vq_index_sizes[level];
    }
    kmiCopyFromFrameBuffer((U32 *)target, offset, codebook);
    offset += CODEBOOK_SIZE;
    target = target + codebook;
    return kmiCopyFromFrameBuffer((U32 *)target, offset, indices);
}

/* reload one 4-bit level; blocks shared with other levels are merged */
int kmtex_reload_mipmap_4bpp(KmSurface *surface, U8 *texture, int width)
{
    U32 level;
    U32 from;
    U32 to;
    U8 merge[16];
    U8 *in;
    int i;

    level = kmtex_GetTextureLevel(width, width);
    if (width <= 4) {
        to = (U32)&merge[0];
        from = (U32)surface->pixels;
        kmiCopyFromFrameBuffer((U32 *)to, from, sizeof merge);
        in = texture;
        if (width == 1) {
            merge[1] = *in++;
        } else if (width == 2) {
            for (i = 0; i < 2; i++) {
                merge[2 + i] = *in++;
            }
        } else {
            for (i = 0; i < 8; i++) {
                merge[4 + i] = *in++;
            }
        }
        from = (U32)&merge[0];
        to = (U32)surface->pixels;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (U32 *)from, sizeof merge);
    } else {
        to = (U32)&merge[0];
        from = (U32)surface->pixels;
        from += k_kmtex_4bpp_mipmap_offsets[level] - 12;
        kmiCopyFromFrameBuffer((U32 *)to, from, sizeof merge);
        in = texture;
        for (i = 0; i < 4; i++) {
            merge[12 + i] = *in++;
        }
        from = (U32)&merge[0];
        to = (U32)surface->pixels;
        to += k_kmtex_4bpp_mipmap_offsets[level] - 12;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (U32 *)from, sizeof merge);
        if (k_kmtex_4bpp_mipmap_sizes[level] - 16 > 0) {
            to = (U32)surface->pixels;
            to += k_kmtex_4bpp_mipmap_offsets[level] + 4;
            from = (U32)texture + 4;
            kmiCopyToFrameBuffer(to, (U32 *)from, k_kmtex_4bpp_mipmap_sizes[level] - 16);
        }
        to = (U32)&merge[0];
        from = (U32)surface->pixels;
        from += k_kmtex_4bpp_mipmap_offsets[level + 1] - 12;
        kmiCopyFromFrameBuffer((U32 *)to, from, sizeof merge);
        in = texture + k_kmtex_4bpp_mipmap_sizes[level] - 12;
        for (i = 0; i < 12; i++) {
            merge[i] = *in++;
        }
        from = (U32)&merge[0];
        to = (U32)surface->pixels;
        to += k_kmtex_4bpp_mipmap_offsets[level + 1] - 12;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (U32 *)from, sizeof merge);
    }
    return 0;
}

/* reload one 8-bit level; the smallest share a block and are merged */
int kmtex_reload_mipmap_8bpp(KmSurface *surface, U8 *texture, int width)
{
    int level;
    U32 length;
    U32 from;
    U32 to;
    U8 merge[8];
    U8 *in;
    int i;

    level = kmtex_GetTextureLevel(width, width);
    if (width <= 2) {
        to = (U32)&merge[0];
        from = (U32)surface->pixels;
        kmiCopyFromFrameBuffer((U32 *)to, from, sizeof merge);
        if (width == 1) {
            in = texture;
            merge[3] = *in++;
        } else {
            in = texture;
            for (i = 0; i < 4; i++) {
                merge[4 + i] = *in++;
            }
        }
        from = (U32)&merge[0];
        to = (U32)surface->pixels;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (U32 *)from, sizeof merge);
    } else {
        length = k_kmtex_8bpp_mipmap_sizes[level];
        from = (U32)texture;
        to = (U32)surface->pixels + k_kmtex_8bpp_mipmap_offsets[level];
        kmiCopyToFrameBuffer(to, (U32 *)from, length);
    }
    return 0;
}

/* reload one 16-bit twiddled level; the smallest share a block and are merged */
int kmtex_reload_mipmap_16bpp(KmSurface *surface, U8 *texture, int width)
{
    int level;
    U32 length;
    U32 from;
    U32 to;
    U8 merge[16];
    U8 *in;
    int i;

    level = kmtex_GetTextureLevel(width, width);
    if (width <= 2) {
        to = (U32)&merge[0];
        from = (U32)surface->pixels;
        kmiCopyFromFrameBuffer((U32 *)to, from, sizeof merge);
        if (width == 1) {
            in = texture;
            for (i = 0; i < 2; i++) {
                merge[6 + i] = *in++;
            }
        } else {
            in = texture;
            for (i = 0; i < 8; i++) {
                merge[8 + i] = *in++;
            }
        }
        from = (U32)&merge[0];
        to = (U32)surface->pixels;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (U32 *)from, sizeof merge);
    } else {
        length = k_kmtex_16bpp_mipmap_sizes[level];
        from = (U32)texture;
        to = (U32)surface->pixels + k_kmtex_16bpp_mipmap_offsets[level];
        kmiCopyToFrameBuffer(to, (U32 *)from, length);
    }
    return 0;
}

int kmtex_reload_mipmap_vq(KmSurface *surface, U8 *texture, int width)
{
    int level;
    U32 from;
    U32 to;
    U8 merge[16];
    U8 *in;
    int i;

    level = kmtex_GetTextureLevel(width, width);
    if (width != 1) {
        if (width <= 4) {
            to = (U32)&merge[0];
            from = (U32)surface->pixels;
            from += CODEBOOK_SIZE;
            kmiCopyFromFrameBuffer((U32 *)to, from, sizeof merge);
            in = texture;
            if (width == 2) {
                merge[1] = *in++;
            } else {
                for (i = 0; i < 4; i++) {
                    merge[2 + i] = *in++;
                }
            }
            from = (U32)&merge[0];
            to = (U32)surface->pixels;
            to += CODEBOOK_SIZE;
            kmiPurgeCache((void *)from);
            kmiPurgeCache((void *)(from + CACHE_LINE));
            kmiCopyToFrameBuffer(to, (U32 *)from, sizeof merge);
        } else {
            to = (U32)&merge[0];
            from = (U32)surface->pixels;
            from += CODEBOOK_SIZE + k_kmtex_vq_mipmap_index_sizes[level - 1] - 6;
            kmiCopyFromFrameBuffer((U32 *)to, from, sizeof merge);
            in = texture;
            for (i = 0; i < 10; i++) {
                merge[6 + i] = *in++;
            }
            from = (U32)&merge[0];
            to = (U32)surface->pixels;
            to += CODEBOOK_SIZE + k_kmtex_vq_mipmap_index_sizes[level - 1] - 6;
            kmiPurgeCache((void *)from);
            kmiPurgeCache((void *)(from + CACHE_LINE));
            kmiCopyToFrameBuffer(to, (U32 *)from, sizeof merge);
            if (k_kmtex_vq_index_sizes[level] - 16 > 0) {
                to = (U32)surface->pixels;
                to += CODEBOOK_SIZE + k_kmtex_vq_mipmap_index_sizes[level - 1] + 10;
                from = (U32)texture + 10;
                kmiCopyToFrameBuffer(to, (U32 *)from, k_kmtex_vq_index_sizes[level] - 16);
            }
            to = (U32)&merge[0];
            from = (U32)surface->pixels;
            from += CODEBOOK_SIZE + k_kmtex_vq_mipmap_index_sizes[level] - 6;
            kmiCopyFromFrameBuffer((U32 *)to, from, sizeof merge);
            in = texture + k_kmtex_vq_index_sizes[level] - 6;
            for (i = 0; i < 6; i++) {
                merge[i] = *in++;
            }
            from = (U32)&merge[0];
            to = (U32)surface->pixels;
            to += CODEBOOK_SIZE + k_kmtex_vq_mipmap_index_sizes[level] - 6;
            kmiPurgeCache((void *)from);
            kmiPurgeCache((void *)(from + CACHE_LINE));
            kmiCopyToFrameBuffer(to, (U32 *)from, sizeof merge);
        }
    }
    return 0;
}

/* an 8-bit value as 3 bits; nothing in the file calls it */
int kmtex_quantize_3bit(U8 value)
{
    int band;

    if (value < 128) {
        band = 3;
    } else {
        band = 4;
    }
    if (value < 112) {
        band = (value + 16) >> 5;
    }
    if (value > 143) {
        band = (value - 15) >> 5;
    }
    return band;
}
