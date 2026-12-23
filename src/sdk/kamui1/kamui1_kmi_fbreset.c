/* @unit 8c238140-8c2383e0 @fill 00:0900:0900 @poolalign 32 @shc 5.1r08 -noloop -speed */
/* Kamui video memory allocator: reset and start-up. The structure follows the
   Sonic Adventure decompilation's fballoc_kamui_lib.c, checked against this ROM. */
typedef unsigned int U32;
#define BLOCKS 4096
#define TEXTURE_CONTROL 0x0e4
#define NOT_ENOUGH_MEMORY 3
/* a run of video memory in one bank, free or allocated */
typedef struct Block {
    unsigned short flags;
    struct Block *prev;
    struct Block *next;
    int offset;
    int size;
    void *owner;
} Block;
/* a bank's allocated and free blocks, each list with its tail */
typedef struct {
    Block *used;
    Block *used_tail;
    Block *free;
    Block *free_tail;
    U32 free_size;
} Bank;
/* a block that small VQ textures share */
typedef struct VqPage {
    unsigned short flags;
    struct VqPage *next;
} VqPage;
extern int KM_TEXTURE_ONE_BANK;          /* 1: all of texture memory is bank 0 */
extern U32 KM_TEXTURE_BANK_SIZE;          /* bank size */
extern U32 g_kmi_fb_bank0_base;          /* bank 0 base, size */
extern U32 g_kmi_fb_bank0_size;
extern U32 g_kmi_fb_bank1_base;          /* bank 1 base, size */
extern U32 g_kmi_fb_bank1_size;
extern Bank kmi_fb_banks[2];
extern VqPage *g_kmi_vq_page_list;
extern Block kmi_fb_blocks[BLOCKS];
extern volatile U32 kmiDeviceTextureMemorySize; /* texture memory size */
typedef struct { char text[12]; } Text;
extern const Text k_kmi_fb_section_hardware; /* "HARDWARE" */
extern const Text k_kmi_fb_key_texture_16mb; /* "EnableTexture16MB" */
extern int kmytex_FBFreeEntry;
extern int kmytex_FBAllocEntry;
extern int kmytex_VQFreeEntry;
/* the rest of the original file is over 4 KB away: SHC loads such a callee's
   address at each call, as these casts do */
#define block_drop ((void (*)(Block *))&kmytex_FBFreeEntry)
#define block_take ((Block * (*)(void)) & kmytex_FBAllocEntry)
#define vq_drop ((void (*)(VqPage *))&kmytex_VQFreeEntry)
extern int kmiGetProfileInt(const char *section, const char *key, int missing);
extern void kmiWriteRegister(int offset, U32 value);

/* return every block and VQ page to its pool and empty the lists */
U32 kmiFBreset(void)
{
    Block *block;
    Block *next;
    VqPage *page;
    VqPage *next_page;
    int i;

    for (block = kmi_fb_banks[0].free; block; block = next) {
        next = block->next;
        block_drop(block);
    }
    for (block = kmi_fb_banks[0].used; block; block = next) {
        next = block->next;
        block_drop(block);
    }
    for (block = kmi_fb_banks[1].free; block; block = next) {
        next = block->next;
        block_drop(block);
    }
    for (block = kmi_fb_banks[1].used; block; block = next) {
        next = block->next;
        block_drop(block);
    }
    for (i = 0; i < BLOCKS; i++) {
        kmi_fb_blocks[i].flags = 0;
    }
    kmi_fb_banks[0].used = 0;
    kmi_fb_banks[0].used_tail = 0;
    kmi_fb_banks[0].free = 0;
    kmi_fb_banks[0].free_tail = 0;
    kmi_fb_banks[0].free_size = 0;
    kmi_fb_banks[1].used = 0;
    kmi_fb_banks[1].used_tail = 0;
    kmi_fb_banks[1].free = 0;
    kmi_fb_banks[1].free_tail = 0;
    kmi_fb_banks[1].free_size = 0;
    for (page = g_kmi_vq_page_list; page; page = next_page) {
        next_page = page->next;
        vq_drop(page);
    }
    g_kmi_vq_page_list = 0;
    return 0;
}

/* lay out the banks for the memory fitted and give each one free block */
U32 kmiFBinit(void)
{
    Block *block;

    if (KM_TEXTURE_ONE_BANK == 1) {
        if (kmiGetProfileInt(k_kmi_fb_section_hardware.text, k_kmi_fb_key_texture_16mb.text, 0) == 1) {
            kmiDeviceTextureMemorySize = 0x1000000;
            KM_TEXTURE_BANK_SIZE = 0x1000000;
            g_kmi_fb_bank0_base = 0;
            g_kmi_fb_bank0_size = 0x1000000;
            g_kmi_fb_bank1_base = 0x1000000;
            g_kmi_fb_bank1_size = 0;
            kmiWriteRegister(TEXTURE_CONTROL, 0);
        } else {
            kmiDeviceTextureMemorySize = 0x800000;
            KM_TEXTURE_BANK_SIZE = 0x800000;
            g_kmi_fb_bank0_base = 0;
            g_kmi_fb_bank0_size = 0x800000;
            g_kmi_fb_bank1_base = 0x800000;
            g_kmi_fb_bank1_size = 0;
            kmiWriteRegister(TEXTURE_CONTROL, 0);
        }
        kmiFBreset();
        kmi_fb_banks[0].free_size = g_kmi_fb_bank0_size;
        kmi_fb_banks[1].free_size = g_kmi_fb_bank1_size;
        block = block_take();
        if (block == 0) {
            return NOT_ENOUGH_MEMORY;
        }
        block->offset = g_kmi_fb_bank0_base;
        block->size = g_kmi_fb_bank0_size;
        block->next = kmi_fb_banks[0].free;
        kmi_fb_banks[0].free = block;
        block->prev = kmi_fb_banks[0].free_tail;
        kmi_fb_banks[0].free_tail = block;
        return 0;
    }
    if (kmiGetProfileInt(k_kmi_fb_section_hardware.text, k_kmi_fb_key_texture_16mb.text, 0) == 1) {
        kmiDeviceTextureMemorySize = 0x1000000;
        KM_TEXTURE_BANK_SIZE = 0x800000;
        g_kmi_fb_bank0_base = 0;
        g_kmi_fb_bank0_size = 0x800000;
        g_kmi_fb_bank1_base = 0x800000;
        g_kmi_fb_bank1_size = 0x800000;
        kmiWriteRegister(TEXTURE_CONTROL, 0);
    } else {
        kmiDeviceTextureMemorySize = 0x800000;
        KM_TEXTURE_BANK_SIZE = 0x400000;
        g_kmi_fb_bank0_base = 0;
        g_kmi_fb_bank0_size = 0x400000;
        g_kmi_fb_bank1_base = 0x400000;
        g_kmi_fb_bank1_size = 0x400000;
        kmiWriteRegister(TEXTURE_CONTROL, 0);
    }
    kmiFBreset();
    kmi_fb_banks[0].free_size = g_kmi_fb_bank0_size;
    kmi_fb_banks[1].free_size = g_kmi_fb_bank1_size;
    block = block_take();
    if (block == 0) {
        return NOT_ENOUGH_MEMORY;
    }
    block->offset = g_kmi_fb_bank0_base;
    block->size = g_kmi_fb_bank0_size;
    block->next = kmi_fb_banks[0].free;
    kmi_fb_banks[0].free = block;
    block->prev = kmi_fb_banks[0].free_tail;
    kmi_fb_banks[0].free_tail = block;
    block = block_take();
    if (block == 0) {
        return NOT_ENOUGH_MEMORY;
    }
    block->offset = g_kmi_fb_bank1_base;
    block->size = g_kmi_fb_bank1_size;
    block->next = kmi_fb_banks[1].free;
    kmi_fb_banks[1].free = block;
    block->prev = kmi_fb_banks[1].free_tail;
    kmi_fb_banks[1].free_tail = block;
    return 0;
}
