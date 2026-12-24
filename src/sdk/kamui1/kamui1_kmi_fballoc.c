/* @unit 8c2383e0-8c23a780 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -noloop -speed */
/* Kamui video memory: frame buffer, texture and VQ page allocation from two
   banks, release, free memory queries and compaction. The structure follows the Sonic
   Adventure decompilation's fballoc_kamui_lib.c, checked against this ROM. */
typedef unsigned int U32;
typedef unsigned short U16;
#define KM_SUCCESS 0
#define KM_NO_MEMORY 3
#define KM_INVALID_ADDRESS 7
#define PAGE 0x800
#define LEVEL_32X32 0x2b0
#define KMI_CAP_BALANCE_BANKS 4
#define SURFACE_MIPMAP 1
#define SURFACE_VQ 8
#define SURFACE_PALETTE 0x20
#define PAGE_USED 2
#define PAGE_KIND 0xf000
#define KIND_64 0x7000
#define KIND_64_MIPMAPS 0x8000
#define KIND_32 0x5000
#define KIND_32_MIPMAPS 0x6000
#define KIND_16 0x3000
#define KIND_16_MIPMAPS 0x4000
#define KIND_8 0x1000
#define KIND_8_MIPMAPS 0x2000
#define PAGE_TAKEN 1
#define VQ_PAGES 1024
#define CODEBOOK_SIZE 0x800
#define FLAG_MIPMAP 1
#define BLOCKS 4096
#define SLOTS 16
#define ALIGN 32
#define CHUNK 0x800
#define CACHE_LINE 32
#define BLOCK_TAKEN 0x0001
#define BLOCK_PAIRED 0x0002
#define BLOCK_LIVE 0x0004
#define BLOCK_FRAME 0x0008
#define BLOCK_TA 0x2000
#define BLOCK_TEXTURE0 0x0020
#define BLOCK_TEXTURE1 0x0040
#define BLOCK_PLACED0 0x0080
#define BLOCK_PLACED1 0x0100
#define BLOCK_VQ0 0x0200
#define BLOCK_VQ1 0x0400
#define BLOCK_VQ_PLACED0 0x0800
#define BLOCK_VQ_PLACED1 0x1000
typedef struct {
    U32 type;
    int bit_depth;
    U32 pixel_format;
    U32 width;
    U32 height;
    U32 size;
    U32 flags;
    U32 *pixels;
    U32 *virtual_address;
    U32 *physical_address;
} KmSurface;
/* one block shared by up to 16 small VQ textures */
typedef struct FbPage {
    U16 flags;
    struct FbPage *next;
    int offset;
    KmSurface *slot[SLOTS];
} FbPage;
/* a run of video memory, free or allocated */
typedef struct FbBlock {
    U16 flags;
    struct FbBlock *prev;
    struct FbBlock *next;
    int offset;
    int size;
    union {
        KmSurface *surface;
        FbPage *page;
        U32 **ta;
    } owner;
} FbBlock;
typedef struct {
    FbBlock *used;
    FbBlock *used_tail;
    FbBlock *free;
    FbBlock *free_tail;
    U32 free_size;
} FbBank;
typedef struct {
    FbBlock *prev;
    FbBlock *next;
} FbLinks;
extern FbBlock kmi_fb_blocks[BLOCKS];
/* how a VQ page of one kind is laid out */
typedef struct {
    int kind;
    U32 codebook;
    U32 index;
    U32 size;
    U32 slots;
} VqShape;
extern FbBank kmi_fb_banks[2];
extern FbPage kmi_vq_page_pool[];
extern U32 KM_TEXTURE_BANK_SIZE;
extern U32 g_kmi_fb_bank0_size;
extern int g_kmi_fb_bank1_base;
extern FbPage *g_kmi_vq_page_list;
extern int g_kmi_fb_last_alloc_offset;
extern int g_kmi_fb_last_alloc_size;
extern volatile U32 kmiDeviceCapabilities;
extern void kmiPurgeCache(void *line);
extern int kmiCopyToFrameBuffer(U32 target, U32 *source, U32 bytes);
extern int kmiCopyFromFrameBuffer(U32 *target, U32 source, U32 bytes);
extern int kmytex_GetSmallVQprofile(VqShape *shape, KmSurface *surface);
extern FbPage *kmytex_VQAllocEntry(void);
extern void kmytex_VQFreeEntry(FbPage *page);
extern void kmi_vq_page_link(FbPage **head, FbPage *page);
extern void kmi_vq_page_unlink(FbPage **head, FbPage *page);
extern U32 kmyConvertAddress64to32(U32 offset);
extern U32 kmyConvertAddress32to64(U32 offset);
int kmiFBalloc(int size, KmSurface *surface);
int kmiFBallocEx(int size, KmSurface *first, KmSurface *second);
int kmiTAallocEx(int size, U32 **first, U32 **second);
int kmiTXalloc(int size, KmSurface *surface);
int kmiCBalloc(int size, KmSurface *first, KmSurface *second);
int kmiABSalloc(int size, KmSurface *surface);
int kmiMIPalloc(int size, KmSurface *surface);
int kmiVQalloc(KmSurface *surface);
int kmiFBfree(int offset);
int kmiFBfreeEx(U32 *first, U32 *second);
int kmiVQFBfree(KmSurface *surface);
int kmiFBgetfreemem(int *bank0, int *bank1, int *vq, int *largest);
int kmiFBgetfreememEx(int *largest0, int *largest1);
int kmiFBSortQueue(void);
int kmiFBGarbageCollect(void);
int kmi_fb_place_mipmap(FbBlock *block, U32 size, KmSurface *surface);
int kmi_fb_find_dual_bank_offset(int size, KmSurface *surface);
int kmi_fb_check_range_free(short bank, int offset, int size);
int kmi_fb_alloc_at(short bank, int offset, int size, KmSurface *surface, int paired, int live);
int kmi_fb_alloc_block(short bank, int size, void *owner, short kind);
int kmi_fb_alloc_texture(short bank, int size, KmSurface *surface);
int kmi_fb_alloc_vq_page(short bank, int size, FbPage *page);
FbBlock *kmi_fb_find_released_pair(short bank, int size, KmSurface *surface);
FbBlock *kmi_fb_find_used_block(int offset, short *bank);
int kmi_fb_free_block(short bank, FbBlock *block);
void kmi_fb_sort_by_address(FbBlock **head, FbBlock **tail);
int kmi_fb_compact_bank(FbBlock **free, FbBlock **free_tail, FbBlock **used, FbBlock **used_tail);
int kmi_fb_alloc_vq_page_at(short bank, int offset, int size, FbPage *page, int paired, int live);
FbBlock *kmytex_FBAllocEntry(void);
void kmytex_FBFreeEntry(FbBlock *block);
void kmytex_FBEnQueueTop(FbBlock **head, FbBlock **tail, FbBlock *block);
void kmytex_FBEnQueueEntry(FbBlock **tail, FbBlock *block, FbBlock *prev);
void kmytex_FBDeQueueEntry(FbBlock **head, FbBlock **tail, FbBlock *block);

/* one frame buffer; two of the same size share an interleaved block */
int kmiFBalloc(int size, KmSurface *surface)
{
    int status;
    int rest;
    U32 offset;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    if (g_kmi_fb_last_alloc_size != size) {
        if (kmiDeviceCapabilities & KMI_CAP_BALANCE_BANKS) {
            if (kmi_fb_banks[0].free_size < kmi_fb_banks[1].free_size) {
                status = kmi_fb_alloc_block(1, size * 2, surface, BLOCK_FRAME);
            } else {
                status = kmi_fb_alloc_block(0, size * 2, surface, BLOCK_FRAME);
            }
        } else {
            status = kmi_fb_alloc_block(0, size * 2, surface, BLOCK_FRAME);
        }
        if (status == KM_SUCCESS) {
            g_kmi_fb_last_alloc_size = size;
            g_kmi_fb_last_alloc_offset = (int)surface->pixels;
            offset = (U32)surface->pixels;
            surface->size = size;
            surface->pixels = (U32 *)kmyConvertAddress64to32(offset);
        }
        return status;
    } else {
        surface->size = size;
        surface->pixels = (U32 *)kmyConvertAddress64to32(g_kmi_fb_last_alloc_offset + 4);
        g_kmi_fb_last_alloc_size = 0;
        g_kmi_fb_last_alloc_offset = 0;
        return KM_SUCCESS;
    }
}

/* two frame buffers interleaved in one block */
int kmiFBallocEx(int size, KmSurface *first, KmSurface *second)
{
    int status;
    int rest;
    U32 offset;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    if (kmiDeviceCapabilities & KMI_CAP_BALANCE_BANKS) {
        if (kmi_fb_banks[0].free_size <= kmi_fb_banks[1].free_size) {
            status = kmi_fb_alloc_block(1, size * 2, first, BLOCK_FRAME);
        } else {
            status = kmi_fb_alloc_block(0, size * 2, first, BLOCK_FRAME);
        }
    } else {
        status = kmi_fb_alloc_block(0, size * 2, first, BLOCK_FRAME);
    }
    if (status == KM_SUCCESS) {
        offset = (U32)first->pixels;
        first->size = size;
        first->pixels = (U32 *)kmyConvertAddress64to32(offset);
        second->size = size;
        second->pixels = (U32 *)kmyConvertAddress64to32(offset + 4);
    }
    return status;
}

/* two tile accelerator buffers interleaved in one block */
int kmiTAallocEx(int size, U32 **first, U32 **second)
{
    int status;
    int rest;
    U32 offset;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    status = kmi_fb_alloc_block(0, size * 2, (void *)first, BLOCK_TA);
    if (status == KM_SUCCESS) {
        offset = (U32)*first;
        *first = (U32 *)kmyConvertAddress64to32(offset);
        *second = (U32 *)kmyConvertAddress64to32(offset + 4);
    }
    return status;
}

/* a texture, from the bank with the larger free block */
int kmiTXalloc(int size, KmSurface *surface)
{
    int status;
    int bank0;
    int bank1;

    if (kmiDeviceCapabilities & KMI_CAP_BALANCE_BANKS) {
        kmiFBgetfreememEx(&bank0, &bank1);
        if (bank0 < bank1) {
            status = kmi_fb_alloc_texture(1, size, surface);
        } else {
            status = kmi_fb_alloc_texture(0, size, surface);
        }
    } else {
        status = kmi_fb_alloc_texture(1, size, surface);
    }
    return status;
}

/* two textures at the same offset of each bank */
int kmiCBalloc(int size, KmSurface *first, KmSurface *second)
{
    int status;
    int offset;

    offset = kmi_fb_find_dual_bank_offset(size, first);
    if (offset == -1) {
        return KM_NO_MEMORY;
    }
    status = kmi_fb_alloc_at(0, offset, size, first, 1, 1);
    if (status != KM_SUCCESS) {
        return status;
    }
    status = kmi_fb_alloc_at(1, g_kmi_fb_bank0_size + offset, size, second, 1, 1);
    if (status != KM_SUCCESS) {
        kmiFBfree((int)first->pixels);
    }
    return status;
}

/* a texture at a chosen offset */
int kmiABSalloc(int size, KmSurface *surface)
{
    int status;
    int offset = (int)surface->pixels;

    if (offset < g_kmi_fb_bank1_base) {
        status = kmi_fb_alloc_at(0, offset, size, surface, 0, 1);
    } else {
        status = kmi_fb_alloc_at(1, offset, size, surface, 0, 1);
    }
    return status;
}

/* a mipmapped texture: an idle half of a pair, or a new pair */
int kmiMIPalloc(int size, KmSurface *surface)
{
    FbBlock *block;

    KmSurface twin;
    int rest;
    int offset;
    int status;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    block = kmi_fb_find_released_pair(0, size, surface);
    if (block == 0) {
        block = kmi_fb_find_released_pair(1, size, surface);
    }
    if (block != 0) {
        surface->pixels = (U32 *)block->offset;
        block->owner.surface = surface;
        block->flags |= BLOCK_LIVE;
        return KM_SUCCESS;
    }
    offset = kmi_fb_find_dual_bank_offset(size, surface);
    if (offset == -1) {
        return KM_NO_MEMORY;
    }
    status = kmi_fb_alloc_at(0, offset, size, surface, 1, 1);
    if (status != KM_SUCCESS) {
        return status;
    }

    goto idle_half;
idle_half:
    status = kmi_fb_alloc_at(1, g_kmi_fb_bank0_size + offset, size, &twin, 1, 0);
    return status;
}

/* a small VQ texture, in a shared page */
int kmiVQalloc(KmSurface *surface)
{
    VqShape shape;
    FbPage *page;
    FbPage *found;
    U32 i;
    U32 slot;
    int bank0;
    int bank1;
    int size;
    int status;

    kmytex_GetSmallVQprofile(&shape, surface);
    found = 0;
    page = g_kmi_vq_page_list;
    if (page != 0) {
        do {
            if ((page->flags & PAGE_KIND) == shape.kind) {
                for (i = 0; i < shape.slots; i++) {
                    if (page->slot[i] == 0) {
                        found = page;
                        slot = i;
                        i = shape.slots;
                        page = 0;
                    }
                }
            }
            if (found == 0) {
                page = page->next;
            }
        } while (page != 0);
    }
    if (found == 0) {
        found = kmytex_VQAllocEntry();
        if (found == 0) {
            return KM_NO_MEMORY;
        }
        for (i = 0; i < SLOTS; i++) {
            found->slot[i] = 0;
        }
        slot = 0;
        kmi_vq_page_link(&g_kmi_vq_page_list, found);
        found->flags |= shape.kind;
        size = shape.size;
        if (kmiDeviceCapabilities & KMI_CAP_BALANCE_BANKS) {
            kmiFBgetfreememEx(&bank0, &bank1);
            if (bank0 < bank1) {
                status = kmi_fb_alloc_vq_page(1, size, found);
            } else {
                status = kmi_fb_alloc_vq_page(0, size, found);
            }
        } else {
            status = kmi_fb_alloc_vq_page(1, size, found);
        }
        if (status != KM_SUCCESS) {
            kmytex_VQFreeEntry(found);
            return KM_NO_MEMORY;
        }
    }
    surface->pixels = (U32 *)found->offset + (slot * (shape.codebook / 4));
    found->slot[slot] = surface;
    found->flags |= PAGE_USED;
    return KM_SUCCESS;
}

/* free a block, or leave its half of a pair idle */
int kmiFBfree(int offset)
{
    FbBlock *block;
    FbBlock *twin;
    short bank;
    short twin_bank;
    int twin_offset;
    int status;

    block = kmi_fb_find_used_block(offset, &bank);
    if (block == 0) {
        return KM_INVALID_ADDRESS;
    }
    if (block->flags & BLOCK_PAIRED) {
        if (bank == 0) {
            twin_offset = g_kmi_fb_bank0_size;
            twin_offset += offset;
        } else {
            twin_offset = offset - g_kmi_fb_bank0_size;
        }
        twin = kmi_fb_find_used_block(twin_offset, &twin_bank);
        if (twin == 0) {
            kmi_fb_free_block(bank, block);
            return KM_SUCCESS;
        }
        if (twin->flags & BLOCK_LIVE) {
            block->flags &= ~BLOCK_LIVE;
            status = KM_SUCCESS;
        } else {
            kmi_fb_free_block(bank, block);
            status = kmi_fb_free_block(twin_bank, twin);
        }
    } else {
        status = kmi_fb_free_block(bank, block);
    }
    return status;
}

/* free two interleaved buffers */
int kmiFBfreeEx(U32 *first, U32 *second)
{
    int status;

    first = (U32 *)kmyConvertAddress32to64((U32)first);
    status = kmiFBfree((int)first);
    if (status != KM_SUCCESS) {
        first = (U32 *)kmyConvertAddress32to64((U32)second);
        status = kmiFBfree((int)first);
    }
    return status;
}

/* free a small VQ texture, and its page when empty */
int kmiVQFBfree(KmSurface *surface)
{
    VqShape shape;
    FbPage *page;
    FbPage *found;
    U32 i;
    U32 slot;
    int used;
    U32 address;
    int status;

    kmytex_GetSmallVQprofile(&shape, surface);
    found = 0;
    page = g_kmi_vq_page_list;
    if (page != 0) {
        do {
            if ((page->flags & PAGE_KIND) == shape.kind) {
                for (i = 0; i < shape.slots; i++) {
                    if (page->slot[i] != 0) {
                        address = (U32)((U32 *)page->offset + (i * (shape.codebook / 4)));
                        if (address == (U32)surface->pixels) {
                            found = page;
                            slot = i;
                            i = shape.slots;
                            page = 0;
                        }
                    }
                }
            }
            if (found == 0) {
                page = page->next;
            }
        } while (page != 0);
    }
    if (found != 0) {
        found->slot[slot] = 0;
        used = 0;
        for (i = 0; i < shape.slots; i++) {
            if (found->slot[i] != 0) {
                used = 1;
            }
        }
        if (!used) {
            status = kmiFBfree(found->offset);
            if (status != KM_SUCCESS) {
                return status;
            }
            kmi_vq_page_unlink(&g_kmi_vq_page_list, found);
            kmytex_VQFreeEntry(found);
        }
        return KM_SUCCESS;
    }
    return KM_INVALID_ADDRESS;
}

/* free bytes per bank and in VQ pages, and the largest block */
int kmiFBgetfreemem(int *bank0, int *bank1, int *vq, int *largest)
{
    FbBlock *block;
    FbPage *page;
    int free0;
    int free1;
    int idle0;
    int idle1;
    int largest0;
    int largest1;
    int vq_free;
    int bytes;
    int slots;
    int i;

    free0 = free1 = idle0 = idle1 = 0;
    largest0 = largest1 = 0;
    vq_free = 0;
    block = kmi_fb_banks[0].free;
    while (block != 0) {
        if (block->size > largest0) {
            largest0 = block->size;
        }
        free0 += block->size;
        block = block->next;
    }
    block = kmi_fb_banks[0].used;
    while (block != 0) {
        if (!(block->flags & BLOCK_LIVE)) {
            if (block->size > largest0) {
                largest0 = block->size;
            }
            idle0 += block->size;
        }
        block = block->next;
    }
    block = kmi_fb_banks[1].free;
    while (block != 0) {
        if (block->size > largest1) {
            largest1 = block->size;
        }
        free1 += block->size;
        block = block->next;
    }
    block = kmi_fb_banks[1].used;
    while (block != 0) {
        if (!(block->flags & BLOCK_LIVE)) {
            if (block->size > largest1) {
                largest1 = block->size;
            }
            idle1 += block->size;
        }
        block = block->next;
    }
    page = g_kmi_vq_page_list;
    while (page != 0) {
        switch (page->flags & PAGE_KIND) {
        case KIND_8:
            bytes = 0x90;
            slots = 16;
            break;
        case KIND_8_MIPMAPS:
            bytes = 0xa0;
            slots = 16;
            break;
        case KIND_16:
            bytes = 0xc0;
            slots = 16;
            break;
        case KIND_16_MIPMAPS:
            bytes = 0xe0;
            slots = 16;
            break;
        case KIND_32:
            bytes = 0x200;
            slots = 8;
            break;
        case KIND_32_MIPMAPS:
            bytes = 0x360;
            slots = 4;
            break;
        case KIND_64:
            bytes = 0x800;
            slots = 2;
            break;
        case KIND_64_MIPMAPS:
            bytes = 0xd60;
            slots = 1;
            break;
        default:
            bytes = 0;
            slots = 0;
            break;
        }
        for (i = 0; i < slots; i++) {
            if (page->slot[i] == 0) {
                vq_free += bytes;
            }
        }
        page = page->next;
    }
    *bank0 = free0 + idle0;
    *bank1 = free1 + idle1;
    *vq = vq_free;
    *largest = largest0 < largest1 ? largest1 : largest0;
    return KM_SUCCESS;
}

int kmiFBgetfreememEx(int *largest0, int *largest1)
{
    FbBlock *block;
    int size0;
    int size1;

    size0 = size1 = 0;
    block = kmi_fb_banks[0].free;
    if (block) {
        do {
            if (block->size > size0) {
                size0 = block->size;
            }
            block = block->next;
        } while (block);
    }
    block = kmi_fb_banks[0].used;
    if (block) {
        do {
            if (!(block->flags & 4)) {
                if (block->size > size0) {
                    size0 = block->size;
                }
            }
            block = block->next;
        } while (block);
    }
    block = kmi_fb_banks[1].free;
    if (block) {
        do {
            if (block->size > size1) {
                size1 = block->size;
            }
            block = block->next;
        } while (block);
    }
    block = kmi_fb_banks[1].used;
    if (block) {
        do {
            if (!(block->flags & 4)) {
                if (block->size > size1) {
                    size1 = block->size;
                }
            }
            block = block->next;
        } while (block);
    }
    *largest0 = size0;
    *largest1 = size1;
    return 0;
}

int kmiFBSortQueue(void)
{
    FbBlock **head;
    FbBlock **tail;

    tail = &kmi_fb_banks[0].used_tail;
    head = &kmi_fb_banks[0].used;
    kmi_fb_sort_by_address(head, tail);
    tail = &kmi_fb_banks[1].used_tail;
    head = &kmi_fb_banks[1].used;
    kmi_fb_sort_by_address(head, tail);
    tail = &kmi_fb_banks[0].free_tail;
    head = &kmi_fb_banks[0].free;
    kmi_fb_sort_by_address(head, tail);
    tail = &kmi_fb_banks[1].free_tail;
    head = &kmi_fb_banks[1].free;
    kmi_fb_sort_by_address(head, tail);
    return 0;
}

int kmiFBGarbageCollect(void)
{
    int moved;

    moved = kmi_fb_compact_bank(&kmi_fb_banks[0].free, &kmi_fb_banks[0].free_tail,
                                &kmi_fb_banks[0].used, &kmi_fb_banks[0].used_tail);
    if (moved == 0) {
        moved = kmi_fb_compact_bank(&kmi_fb_banks[1].free, &kmi_fb_banks[1].free_tail,
                                    &kmi_fb_banks[1].used, &kmi_fb_banks[1].used_tail);
    }
    return moved;
}

/* the page a mipmap search ended on */
enum {
    SEARCH_NONE,
    SEARCH_STEPS,
    SEARCH_MIPMAP
};
enum {
    VQ_NOWHERE,
    VQ_AT_START,
    VQ_AT_PAGE
};

/* where a mipmap fits in a block, with its 32x32 level on a page boundary; -1 for nowhere */
int kmi_fb_place_mipmap(FbBlock *block, U32 size, KmSurface *surface)
{
    U32 page;
    U32 end;
    int offset;

    page = (block->offset + PAGE) & ~(PAGE - 1);
    end = block->offset + block->size;
    if (size <= LEVEL_32X32) {
        if (page >= end || page - block->offset >= size) {
            offset = block->offset;
        } else if (end - page >= size) {
            offset = page;
        } else {
            offset = -1;
        }
    } else {
        if (page - block->offset >= LEVEL_32X32) {
            if (page - block->offset + size - LEVEL_32X32 <= end) {
                offset = page - LEVEL_32X32;
            } else {
                offset = -1;
            }
        } else {
            page += PAGE;
            if (page - block->offset + size - LEVEL_32X32 <= end) {
                offset = page - LEVEL_32X32;
            } else {
                offset = -1;
            }
        }
    }
    return offset;
}

/* an offset free in both banks, or -1 */
int kmi_fb_find_dual_bank_offset(int size, KmSurface *surface)
{
    FbBlock *block;
    int rest;
    int last;
    int offset;
    int fallback;
    int placed;
    int mode;
    int status;

    fallback = 0;
    mode = SEARCH_NONE;
    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    block = kmi_fb_banks[0].free;
    if (block != 0) {
        do {
            if (block->size >= size) {
                last = block->offset + block->size - size;
                if ((surface->flags & SURFACE_MIPMAP) != 0 && (surface->flags & SURFACE_VQ) == 0 &&
                    (surface->flags & SURFACE_PALETTE) == 0) {
                    placed = kmi_fb_place_mipmap(block, size, surface);
                    if (placed >= 0) {
                        for (offset = placed; offset <= last; offset += PAGE) {
                            status = kmi_fb_check_range_free(1, g_kmi_fb_bank0_size + offset, size);
                            if (status == KM_SUCCESS) {
                                return offset;
                            }
                        }
                    }
                    mode = SEARCH_MIPMAP;

                    if (fallback == 0) {
                        for (offset = block->offset; offset <= last; offset += ALIGN) {
                            status = kmi_fb_check_range_free(1, g_kmi_fb_bank0_size + offset, size);
                            if (status == KM_SUCCESS) {
                                fallback = offset;
                                offset = last;
                            }
                        }
                    }
                } else {
                    mode = SEARCH_STEPS;
                    for (offset = block->offset; offset <= last; offset += ALIGN) {
                        status = kmi_fb_check_range_free(1, g_kmi_fb_bank0_size + offset, size);
                        if (status == KM_SUCCESS) {
                            return offset;
                        }
                    }
                }
            }
            block = block->next;
        } while (block != 0);
    }
    if (mode == SEARCH_MIPMAP && fallback != 0) {
        return fallback;
    }
    return -1;
}

/* whether one free block holds the range */
int kmi_fb_check_range_free(short bank, int offset, int size)
{
    FbBlock *block;
    FbBlock *found;
    int end;

    end = offset + size;

    if (size % ALIGN != 0) {
        size += ALIGN - (size % ALIGN);
    }
    found = 0;
    block = kmi_fb_banks[bank].free;
    if (block != 0) {
        do {
            if (block->offset <= offset && block->offset + block->size > offset &&
                block->offset <= end && block->offset + block->size >= end) {
                found = block;
                block = 0;
            } else {
                block = block->next;
            }
        } while (block != 0);
    }
    if (found == 0) {
        return KM_NO_MEMORY;
    }
    return KM_SUCCESS;
}

/* allocate a texture at a chosen offset, cutting the free block around it */
int kmi_fb_alloc_at(short bank, int offset, int size, KmSurface *surface, int paired, int live)
{
    FbBlock *block;
    FbBlock *found;
    FbBlock *taken;
    FbBlock *after;
    int end;
    int rest;

    int left;
    int whole;
    int before;

    end = offset + size;
    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    found = 0;
    block = kmi_fb_banks[bank].free;
    if (block != 0) {
        do {
            if (block->offset <= offset && block->offset + block->size > offset &&
                block->offset <= end && block->offset + block->size >= end) {
                found = block;
                block = 0;
            } else {
                block = block->next;
            }
        } while (block != 0);
    }
    if (found == 0) {
        return KM_NO_MEMORY;
    }
    if (found->size == size) {
        kmytex_FBDeQueueEntry(&kmi_fb_banks[bank].free, &kmi_fb_banks[bank].free_tail, found);
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, found);
        surface->pixels = (U32 *)found->offset;
        found->owner.surface = surface;
        found->flags = BLOCK_TAKEN;
        if (bank == 0) {
            found->flags |= BLOCK_PLACED0;
        } else {
            found->flags |= BLOCK_PLACED1;
        }
        if (paired) {
            found->flags |= BLOCK_PAIRED;
        }
        if (live) {
            found->flags |= BLOCK_LIVE;
        }
        kmi_fb_banks[bank].free_size -= found->size;
    } else if (found->offset == offset) {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset += size;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        surface->pixels = (U32 *)taken->offset;
        taken->owner.surface = surface;
        if (bank == 0) {
            taken->flags |= BLOCK_PLACED0;
        } else {
            taken->flags |= BLOCK_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        kmi_fb_banks[bank].free_size -= taken->size;
    } else if (found->offset + found->size == end) {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        left = found->size - size;
        found->size = left;
        taken->offset = offset;
        taken->size = size;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        surface->pixels = (U32 *)taken->offset;
        taken->owner.surface = surface;
        if (bank == 0) {
            taken->flags |= BLOCK_PLACED0;
        } else {
            taken->flags |= BLOCK_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        kmi_fb_banks[bank].free_size -= taken->size;
    } else {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        after = kmytex_FBAllocEntry();
        if (after == 0) {
            kmytex_FBFreeEntry(taken);
            return KM_NO_MEMORY;
        }
        whole = found->size;
        before = offset - found->offset;
        found->size = before;
        taken->offset = offset;
        taken->size = size;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        after->offset = offset + size;
        after->size = whole - size - before;
        kmytex_FBEnQueueEntry(&kmi_fb_banks[bank].free_tail, after, kmi_fb_banks[bank].free_tail);
        surface->pixels = (U32 *)taken->offset;
        taken->owner.surface = surface;
        if (bank == 0) {
            taken->flags |= BLOCK_PLACED0;
        } else {
            taken->flags |= BLOCK_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        kmi_fb_banks[bank].free_size -= taken->size;
    }
    return KM_SUCCESS;
}

/* allocate frame or tile accelerator buffers from the first free block that fits */
int kmi_fb_alloc_block(short bank, int size, void *owner, short kind)
{
    FbBlock *block;
    FbBlock *found;
    FbBlock *taken;
    int rest;

    int left;
    KmSurface *surface;
    U32 **ta;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    found = 0;
    block = kmi_fb_banks[bank].free;
    if (block != 0) {
        do {
            if (block->size >= size) {
                found = block;
                block = 0;
            } else {
                block = block->next;
            }
        } while (block != 0);
    }
    if (found == 0) {
        return KM_NO_MEMORY;
    }
    if (found->size == size) {
        kmytex_FBDeQueueEntry(&kmi_fb_banks[bank].free, &kmi_fb_banks[bank].free_tail, found);
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, found);
        found->flags = BLOCK_TAKEN;
        switch (kind) {
        case BLOCK_FRAME:
            surface = owner;
            surface->pixels = (U32 *)found->offset;
            found->owner.surface = surface;
            found->flags |= BLOCK_FRAME;
            break;
        case BLOCK_TA:
            ta = (U32 **)owner;
            *ta = (U32 *)found->offset;
            found->owner.ta = ta;
            found->flags |= BLOCK_TA;
            break;
        default:
            return KM_NO_MEMORY;
        }
        found->flags |= BLOCK_LIVE;
        kmi_fb_banks[bank].free_size -= found->size;
    } else {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;

        found->offset = size + found->offset;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        switch (kind) {
        case BLOCK_FRAME:
            surface = owner;
            surface->pixels = (U32 *)taken->offset;
            taken->owner.surface = surface;
            taken->flags |= BLOCK_FRAME;
            break;
        case BLOCK_TA:
            ta = (U32 **)owner;
            *ta = (U32 *)taken->offset;
            taken->owner.ta = ta;
            taken->flags |= BLOCK_TA;
            break;
        default:
            return KM_NO_MEMORY;
        }
        taken->flags |= BLOCK_LIVE;
        kmi_fb_banks[bank].free_size -= taken->size;
    }
    return KM_SUCCESS;
}

/* allocate a texture from the first free block that fits */
int kmi_fb_alloc_texture(short bank, int size, KmSurface *surface)
{
    FbBlock *block;
    FbBlock *found;
    FbBlock *taken;
    int rest;

    int left;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    found = 0;
    block = kmi_fb_banks[bank].free;
    if (block != 0) {
        do {
            if (block->size >= size) {
                found = block;
                block = 0;
            } else {
                block = block->next;
            }
        } while (block != 0);
    }
    if (found == 0) {
        return KM_NO_MEMORY;
    }
    if (found->size == size) {
        kmytex_FBDeQueueEntry(&kmi_fb_banks[bank].free, &kmi_fb_banks[bank].free_tail, found);
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, found);
        surface->pixels = (U32 *)found->offset;
        found->owner.surface = surface;
        found->flags = BLOCK_TAKEN;
        if (bank == 0) {
            found->flags |= BLOCK_TEXTURE0;
        } else {
            found->flags |= BLOCK_TEXTURE1;
        }
        found->flags |= BLOCK_LIVE;
        kmi_fb_banks[bank].free_size -= found->size;
    } else {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset += size;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        surface->pixels = (U32 *)taken->offset;
        taken->owner.surface = surface;
        if (bank == 0) {
            taken->flags |= BLOCK_TEXTURE0;
        } else {
            taken->flags |= BLOCK_TEXTURE1;
        }
        taken->flags |= BLOCK_LIVE;
        kmi_fb_banks[bank].free_size -= taken->size;
    }
    return KM_SUCCESS;
}

/* allocate a VQ page, inside one 2 KB page where possible */
int kmi_fb_alloc_vq_page(short bank, int size, FbPage *page)
{
    FbBlock *block;
    FbBlock *found;
    FbBlock *fallback;
    FbBlock *taken;
    int rest;
    int mode;
    int start;
    int end;

    int left;

    mode = VQ_NOWHERE;
    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    fallback = 0;
    found = 0;
    block = kmi_fb_banks[bank].free;
    if (block != 0) {
        do {
            if (block->size >= size) {
                if (fallback == 0) {
                    fallback = block;
                }
                if (block->offset % PAGE != 0) {
                    start = (block->offset + PAGE) & ~(PAGE - 1);
                    end = block->offset + block->size;
                    if (start >= end) {
                        mode = VQ_AT_START;
                        found = block;
                        block = 0;
                    } else if (start - block->offset >= size) {
                        mode = VQ_AT_START;
                        found = block;
                        block = 0;
                    } else if (end - start >= size) {
                        mode = VQ_AT_PAGE;
                        found = block;
                        block = 0;
                    } else {
                        block = block->next;
                    }
                } else {
                    start = block->offset;
                    mode = VQ_AT_START;
                    found = block;
                    block = 0;
                }
            } else {
                block = block->next;
            }
        } while (block != 0);
    }
    if (mode == VQ_NOWHERE && fallback != 0) {
        mode = VQ_AT_START;
        found = fallback;
    }
    if (found == 0) {
        return KM_NO_MEMORY;
    }
    if (mode == VQ_AT_PAGE) {
        return kmi_fb_alloc_vq_page_at(bank, start, size, page, 0, 1);
    }
    if (found->size == size) {
        kmytex_FBDeQueueEntry(&kmi_fb_banks[bank].free, &kmi_fb_banks[bank].free_tail, found);
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, found);
        page->offset = found->offset;
        found->owner.page = page;
        found->flags = BLOCK_TAKEN;
        if (bank == 0) {
            found->flags |= BLOCK_VQ0;
        } else {
            found->flags |= BLOCK_VQ1;
        }
        found->flags |= BLOCK_LIVE;
        kmi_fb_banks[bank].free_size -= found->size;
    } else {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset += size;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        page->offset = taken->offset;
        taken->owner.page = page;
        if (bank == 0) {
            taken->flags |= BLOCK_VQ0;
        } else {
            taken->flags |= BLOCK_VQ1;
        }
        taken->flags |= BLOCK_LIVE;
        kmi_fb_banks[bank].free_size -= taken->size;
    }
    return KM_SUCCESS;
}

/* the smallest idle half of a pair that fits and whose twin has the same flags */
FbBlock *kmi_fb_find_released_pair(short bank, int size, KmSurface *surface)
{
    FbBlock *block;
    FbBlock *best;
    FbBlock *twin;
    int smallest;
    int twin_offset;
    short twin_bank;

    smallest = KM_TEXTURE_BANK_SIZE;
    best = 0;
    block = kmi_fb_banks[bank].used;
    if (block != 0) {
        do {
            if (!(block->flags & BLOCK_LIVE) && (block->flags & BLOCK_PAIRED) &&
                (block->flags & (BLOCK_PLACED0 | BLOCK_PLACED1)) && block->size >= size &&
                block->size < smallest) {
                if (bank == 0) {
                    twin_offset = block->offset + g_kmi_fb_bank0_size;
                } else {
                    twin_offset = block->offset - g_kmi_fb_bank0_size;
                }
                twin = kmi_fb_find_used_block(twin_offset, &twin_bank);
                if (twin != 0 && twin->owner.surface->flags == surface->flags) {
                    smallest = block->size;
                    best = block;
                }
            }
            block = block->next;
        } while (block != 0);
    }
    return best;
}

/* the allocated block that starts at offset; *bank gets its bank */
FbBlock *kmi_fb_find_used_block(int offset, short *bank)
{
    FbBlock *block;
    FbBlock *found;

    if (offset < g_kmi_fb_bank1_base) {
        *bank = 0;
    } else {
        *bank = 1;
    }
    found = 0;
    block = kmi_fb_banks[*bank].used;
    if (block != 0) {
        do {
            if (block->offset == offset) {
                found = block;
                block = 0;
            } else {
                block = block->next;
            }
        } while (block != 0);
    }
    return found;
}

/* move a block to its bank's free list, merging it with the blocks it touches */
int kmi_fb_free_block(short bank, FbBlock *block)
{
    FbBlock *cursor;
    FbBlock *touching;

    block->flags &= ~BLOCK_LIVE;
    kmytex_FBDeQueueEntry(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, block);
    kmi_fb_banks[bank].free_size += block->size;
    touching = 0;
    cursor = kmi_fb_banks[bank].free;
    if (cursor != 0) {
        do {
            if (cursor->offset == block->offset + block->size ||
                block->offset == cursor->offset + cursor->size) {
                touching = cursor;
                cursor = 0;
            } else {
                cursor = cursor->next;
            }
        } while (cursor != 0);
    }
    if (touching != 0) {
        do {
            if (touching->offset == block->offset + block->size) {
                touching->offset = block->offset;
                touching->size += block->size;
            } else {
                touching->size += block->size;
            }
            kmytex_FBFreeEntry(block);
            kmytex_FBDeQueueEntry(&kmi_fb_banks[bank].free, &kmi_fb_banks[bank].free_tail,
                                  touching);
            block = touching;
            touching = 0;
            cursor = kmi_fb_banks[bank].free;
            if (cursor != 0) {
                do {
                    if (cursor->offset == block->offset + block->size ||
                        block->offset == cursor->offset + cursor->size) {
                        touching = cursor;
                        cursor = 0;
                    } else {
                        cursor = cursor->next;
                    }
                } while (cursor != 0);
            }
        } while (touching != 0);
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].free, &kmi_fb_banks[bank].free_tail, block);
    } else {
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].free, &kmi_fb_banks[bank].free_tail, block);
    }
    return 0;
}

/* take a record from the pool */
FbBlock *kmytex_FBAllocEntry(void)
{
    int i;

    for (i = 0; i < BLOCKS; i++) {
        if ((kmi_fb_blocks[i].flags & BLOCK_TAKEN) == 0) {
            kmi_fb_blocks[i].flags = BLOCK_TAKEN;
            return &kmi_fb_blocks[i];
        }
    }
    return 0;
}

/* return a record to the pool */
void kmytex_FBFreeEntry(FbBlock *block)
{
    int i;

    for (i = 0; i < BLOCKS; i++) {
        if (&kmi_fb_blocks[i] == block) {
            kmi_fb_blocks[i].flags &= ~BLOCK_TAKEN;
        }
    }
}

/* put a block at the head of a list */
void kmytex_FBEnQueueTop(FbBlock **head, FbBlock **tail, FbBlock *block)
{
    FbBlock *first;

    if (*head == 0) {
        block->prev = 0;
        block->next = 0;
        *head = block;
        *tail = block;
    } else {
        first = *head;
        block->prev = first->prev;
        block->next = *head;
        first->prev = block;
        *head = block;
    }
}

/* insert a block after prev */
void kmytex_FBEnQueueEntry(FbBlock **tail, FbBlock *block, FbBlock *prev)
{
    FbBlock *next;

    if (prev->next == 0) {
        *tail = block;
        block->prev = prev;
        block->next = 0;
    } else {
        next = prev->next;
        next->prev = block;
        block->prev = prev;
        block->next = prev->next;
    }
    prev->next = block;
}

/* unlink a block */
void kmytex_FBDeQueueEntry(FbBlock **head, FbBlock **tail, FbBlock *block)
{
    volatile FbLinks links;
    FbBlock *prev = block->prev;

    links.prev = prev;
    links.next = block->next;
    if (prev == 0) {
        *head = block->next;
    } else {
        links.prev->next = block->next;
    }
    if (block->next == 0) {
        *tail = block->prev;
    } else {
        links.next->prev = block->prev;
    }
}

/* move video memory down through a stack buffer */
void kmi_fb_move_block_data(U32 dst, U32 src, U32 size)
{
    U32 buffer[CHUNK / 4];
    U32 line;
    int i;

    if (size > CHUNK) {
        do {
            kmiCopyFromFrameBuffer(&buffer[0], src, CHUNK);
            line = (U32)&buffer[0];
            for (i = 0; i < CHUNK / CACHE_LINE; i++) {
                kmiPurgeCache((void *)line);
                line += CACHE_LINE;
            }
            kmiCopyToFrameBuffer(dst, &buffer[0], CHUNK);
            src += CHUNK;
            dst += CHUNK;
            size -= CHUNK;
        } while (size > CHUNK);
    }
    kmiCopyFromFrameBuffer(&buffer[0], src, size);
    line = (U32)&buffer[0];
    for (i = 0; i < CHUNK / CACHE_LINE; i++) {
        kmiPurgeCache((void *)line);
        line += CACHE_LINE;
    }
    kmiCopyToFrameBuffer(dst, &buffer[0], size);
}

/* sort a list by offset, moving the largest left to the end of each pass */
void kmi_fb_sort_by_address(FbBlock **head, FbBlock **tail)
{
    FbBlock *cursor;
    FbBlock *largest;
    int count = 0;
    int left;
    int i;
    int j;

    if (*head == 0) {
        return;
    }
    largest = cursor = *head;
    do {
        if (cursor->offset > largest->offset) {
            largest = cursor;
        }
        cursor = cursor->next;
        count++;
    } while (cursor != 0);
    if (count > 1) {
        if (*tail != largest) {
            kmytex_FBDeQueueEntry(head, tail, largest);
            kmytex_FBEnQueueEntry(tail, largest, *tail);
        }
        count -= 2;
        left = count;
        for (i = 0; i < count; i++) {
            largest = cursor = *head;
            for (j = 0; j < left; j++) {
                cursor = cursor->next;
                if (cursor->offset > largest->offset) {
                    largest = cursor;
                }
            }
            if (cursor != largest) {
                kmytex_FBDeQueueEntry(head, tail, largest);
                kmytex_FBEnQueueEntry(tail, largest, cursor);
            }
            --left;
        }
    }
}

/* slide unpaired textures and VQ pages down into the free block below them */
int kmi_fb_compact_bank(FbBlock **free, FbBlock **free_tail, FbBlock **used, FbBlock **used_tail)
{
    FbBlock *gap;
    FbBlock *block;
    FbBlock *next;
    FbBlock *head;
    FbBlock *prev;
    U32 kind;
    U32 moved;
    int i;

    gap = *free;
    block = *used;
    if (gap == 0) {
        return 0;
    }
    if (block == 0) {
        return 0;
    }
    do {
        kind = 0;
        if ((block->flags & BLOCK_TEXTURE0) != 0 || (block->flags & BLOCK_TEXTURE1) != 0 ||
            ((block->flags & BLOCK_PAIRED) == 0 && (block->flags & BLOCK_PLACED0) != 0) ||
            ((block->flags & BLOCK_PAIRED) == 0 && (block->flags & BLOCK_PLACED1) != 0)) {
            kind = 1;
        }
        if ((block->flags & BLOCK_VQ0) != 0 || (block->flags & BLOCK_VQ1) != 0 ||
            ((block->flags & BLOCK_PAIRED) == 0 && (block->flags & BLOCK_VQ_PLACED0) != 0) ||
            ((block->flags & BLOCK_PAIRED) == 0 && (block->flags & BLOCK_VQ_PLACED1) != 0)) {
            kind = 2;
        }
        if (kind != 0) {
            if (gap->offset + gap->size == block->offset) {
                if (gap->offset % ALIGN != 0) {
                    head = kmytex_FBAllocEntry();
                    if (head == 0) {
                        return KM_NO_MEMORY;
                    }
                    head->offset = gap->offset;
                    gap->offset = (gap->offset + (ALIGN - 1)) & ~(ALIGN - 1);
                    head->size = gap->offset - head->offset;
                    gap->size = gap->size - head->size;
                    prev = gap->prev;
                    if (prev == 0) {
                        kmytex_FBEnQueueTop(free, free_tail, head);
                    } else {
                        kmytex_FBEnQueueEntry(free_tail, head, prev);
                    }
                }
                kmi_fb_move_block_data(gap->offset, block->offset, block->size);
                moved = block->offset - gap->offset;
                block->offset = gap->offset;
                gap->offset = gap->offset + block->size;
                if (kind == 1) {
                    block->owner.surface->pixels = (U32 *)block->offset;
                } else {
                    block->owner.page->offset = block->offset;
                    for (i = 0; i < SLOTS; i++) {
                        if (block->owner.page->slot[i] != 0) {
                            block->owner.page->slot[i]->pixels -= moved / 4;
                        }
                    }
                }
                next = gap->next;
                if (next != 0) {
                    if (gap->offset + gap->size == next->offset) {
                        gap->size = gap->size + next->size;
                        kmytex_FBDeQueueEntry(free, free_tail, next);
                        kmytex_FBFreeEntry(next);
                    }
                }
            }
            while (block != 0 && gap->offset > block->offset) {
                block = block->next;
            }
            if (block == 0) {
                return 0;
            }
        } else {
            while (gap != 0 && gap->offset < block->offset) {
                gap = gap->next;
            }
            if (gap == 0) {
                return 0;
            }
            while (block != 0 && gap->offset > block->offset) {
                block = block->next;
            }
            if (block == 0) {
                return 0;
            }
        }
    } while (gap != 0);
    return 0;
}

/* allocate a VQ page at a chosen offset, cutting the free block around it */
int kmi_fb_alloc_vq_page_at(short bank, int offset, int size, FbPage *page, int paired, int live)
{
    FbBlock *block;
    FbBlock *found;
    FbBlock *taken;
    FbBlock *after;
    int end;
    int rest;
    int left;
    int whole;
    int before;

    end = offset + size;
    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    found = 0;
    block = kmi_fb_banks[bank].free;
    if (block != 0) {
        do {
            if (block->offset <= offset && block->offset + block->size > offset &&
                block->offset <= end && block->offset + block->size >= end) {
                found = block;
                block = 0;
            } else {
                block = block->next;
            }
        } while (block != 0);
    }
    if (found == 0) {
        return KM_NO_MEMORY;
    }
    if (found->size == size) {
        kmytex_FBDeQueueEntry(&kmi_fb_banks[bank].free, &kmi_fb_banks[bank].free_tail, found);
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, found);
        page->offset = found->offset;
        found->owner.page = page;
        found->flags = BLOCK_TAKEN;
        if (bank == 0) {
            found->flags |= BLOCK_VQ_PLACED0;
        } else {
            found->flags |= BLOCK_VQ_PLACED1;
        }
        if (paired) {
            found->flags |= BLOCK_PAIRED;
        }
        if (live) {
            found->flags |= BLOCK_LIVE;
        }
        kmi_fb_banks[bank].free_size -= found->size;
    } else if (found->offset == offset) {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset += size;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        page->offset = taken->offset;
        taken->owner.page = page;
        if (bank == 0) {
            taken->flags |= BLOCK_VQ_PLACED0;
        } else {
            taken->flags |= BLOCK_VQ_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        kmi_fb_banks[bank].free_size -= taken->size;
    } else if (found->offset + found->size == end) {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        left = found->size - size;
        found->size = left;
        taken->offset = offset;
        taken->size = size;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        page->offset = taken->offset;
        taken->owner.page = page;
        if (bank == 0) {
            taken->flags |= BLOCK_VQ_PLACED0;
        } else {
            taken->flags |= BLOCK_VQ_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        kmi_fb_banks[bank].free_size -= taken->size;
    } else {
        taken = kmytex_FBAllocEntry();
        if (taken == 0) {
            return KM_NO_MEMORY;
        }
        after = kmytex_FBAllocEntry();
        if (after == 0) {
            kmytex_FBFreeEntry(taken);
            return KM_NO_MEMORY;
        }
        whole = found->size;
        before = offset - found->offset;
        found->size = before;
        taken->offset = offset;
        taken->size = size;
        kmytex_FBEnQueueTop(&kmi_fb_banks[bank].used, &kmi_fb_banks[bank].used_tail, taken);
        after->offset = offset + size;
        after->size = whole - size - before;
        kmytex_FBEnQueueEntry(&kmi_fb_banks[bank].free_tail, after, kmi_fb_banks[bank].free_tail);
        page->offset = taken->offset;
        taken->owner.page = page;
        if (bank == 0) {
            taken->flags |= BLOCK_VQ_PLACED0;
        } else {
            taken->flags |= BLOCK_VQ_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        kmi_fb_banks[bank].free_size -= taken->size;
    }
    return 0;
}

int kmytex_GetSmallVQprofile(VqShape *profile, KmSurface *surface)
{
    switch (surface->width) {
    case 8:
        if (FLAG_MIPMAP & surface->flags) {
            profile->kind = 0x2000;
            profile->codebook = 128;
            profile->index = 32;
            profile->size = 4000;
        } else {
            profile->kind = 0x1000;
            profile->codebook = 128;
            profile->index = 32;
            profile->size = 3984;
        }
        break;
    case 16:
        if (FLAG_MIPMAP & surface->flags) {
            profile->kind = 0x4000;
            profile->codebook = 128;
            profile->index = 96;
            profile->size = 4064;
        } else {
            profile->kind = 0x3000;
            profile->codebook = 128;
            profile->index = 64;
            profile->size = 4032;
        }
        break;
    case 32:
        if (FLAG_MIPMAP & surface->flags) {
            profile->kind = 0x6000;
            profile->codebook = 512;
            profile->index = 352;
            profile->size = 3936;
        } else {
            profile->kind = 0x5000;
            profile->codebook = 256;
            profile->index = 256;
            profile->size = 4096;
        }
        break;
    case 64:
        if (FLAG_MIPMAP & surface->flags) {
            profile->kind = 0x8000;
            profile->codebook = 2048;
            profile->index = 1376;
            profile->size = 3424;
        } else {
            profile->kind = 0x7000;
            profile->codebook = 1024;
            profile->index = 1024;
            profile->size = 4096;
        }
        goto ready;
    default:
        return 0;
    ready:
        break;
    }
    profile->slots = CODEBOOK_SIZE / profile->codebook;
    return 1;
}

FbPage *kmytex_VQAllocEntry(void)
{
    int i;

    for (i = 0; i < VQ_PAGES; i++) {
        if (!(kmi_vq_page_pool[i].flags & PAGE_TAKEN)) {
            kmi_vq_page_pool[i].flags = PAGE_TAKEN;
            return &kmi_vq_page_pool[i];
        }
    }
    return 0;
}

void kmytex_VQFreeEntry(FbPage *page)
{
    int i;

    for (i = 0; i < VQ_PAGES; i++) {
        if (&kmi_vq_page_pool[i] == page) {
            kmi_vq_page_pool[i].flags &= ~PAGE_TAKEN;
        }
    }
}

void kmi_vq_page_link(FbPage **head, FbPage *page)
{
    if (*head == 0) {
        page->next = 0;
    } else {
        if (0U) { /* SHC regalloc barrier */
            page->flags = 1;
        }
        page->next = *head;
    }
    *head = page;
}

/* Unlink page from the list at *head, which must hold it. */
void kmi_vq_page_unlink(FbPage **head, FbPage *page)
{
    FbPage *cursor = *head;
    FbPage *prev = 0;

    while (cursor != 0) {
        if (cursor->next == page) {
            prev = cursor;
            cursor = 0;
        } else {
            cursor = cursor->next;
        }
    }
    if (*head == page) {
        *head = page->next;
    } else {
        prev->next = page->next;
    }
}

/* The smallest idle half of a VQ page pair in bank that holds size bytes and whose
   twin's page has page's kind. */
FbBlock *kmi_fb_find_released_vq_pair(short bank, int size, FbPage *page)
{
    FbBlock *block;
    FbBlock *best;
    FbBlock *twin;
    int smallest;
    int twin_offset;
    short twin_bank;

    smallest = KM_TEXTURE_BANK_SIZE;
    best = 0;
    block = kmi_fb_banks[bank].used;
    if (block != 0) {
        do {
            if (!(block->flags & BLOCK_LIVE) && (block->flags & BLOCK_PAIRED) &&
                (block->flags & (BLOCK_VQ_PLACED0 | BLOCK_VQ_PLACED1)) && block->size >= size &&
                block->size < smallest) {
                if (bank == 0) {
                    twin_offset = block->offset + g_kmi_fb_bank0_size;
                } else {
                    twin_offset = block->offset - g_kmi_fb_bank0_size;
                }
                twin = kmi_fb_find_used_block(twin_offset, &twin_bank);
                if (twin != 0) {
                    if ((twin->owner.page->flags & PAGE_KIND) == (page->flags & PAGE_KIND)) {
                        smallest = block->size;
                        best = block;
                    }
                }
            }
            block = block->next;
        } while (block != 0);
    }
    return best;
}

int kmi_fb_find_common_free_offset(int size)
{
    FbBlock *block;
    int offset;
    int last;
    int error;
    int rest;

    rest = size % 32;
    if (rest) {
        size += 32 - rest;
    }
    block = kmi_fb_banks[0].free;
    if (block) {
        do {
            if (block->size >= size) {
                last = block->offset + block->size - size;
                for (offset = block->offset; offset <= last; offset += 32) {
                    error = kmi_fb_check_range_free(1, g_kmi_fb_bank0_size + offset, size);
                    if (error == 0) {
                        return offset;
                    }
                }
            }
            block = block->next;
        } while (block);
    }
    return -1;
}

/* 64-bit bus address to 32-bit bus address */
U32 kmyConvertAddress64to32(U32 address)
{
    U32 converted;

    converted = (address & ~7) >> 1;
    converted += address & 3;
    if (address & 4) {
        converted += 0x400000;
    }
    if (address >= 0x800000) {
        converted += 0x400000;
    }
    return converted;
}

/* 32-bit bus address to 64-bit bus address */
U32 kmyConvertAddress32to64(U32 address)
{
    U32 high = 0;
    U32 converted;

    if (address < 0x800000) {
        if (address >= 0x400000) {
            high = 4;
            address -= 0x400000;
        }
        converted = ((address & ~3) << 1) + (address & 3) + high;
    } else {
        if (address >= 0xc00000) {
            high = 4;
            address -= 0x400000;
        }
        converted = ((address & ~3) << 1) + (address & 3) + high + 0xff800000;
    }
    return converted;
}
