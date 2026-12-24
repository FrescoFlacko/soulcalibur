/* @unit 8c0101a0-8c010280 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned char Uint8;
typedef unsigned long Uint32;

#define STACK_BOTTOM ((Uint32 *)0x8c00c000)
#define STACK_TOP ((Uint32 *)0x8c00f400)
#define STACK_FILL 0x41474553

extern char *k_shinobi_version_text;
extern void *k_sbinit_module_table;
extern Uint8 *k_crt0_bss_start, *k_crt0_bss_end, *k_crt0_data_init_dst, *k_crt0_data_init_src;
extern Uint8 *k_crt0_data_init_dst_end, *k_sbinit_bss_end, *k_sbinit_bss_start,
    *k_sbinit_data_ram_end;
extern Uint8 *k_sbinit_data_ram_start, *k_sbinit_data_rom_start;
extern void game_main(void);
extern void ov_lib_register_list(void *table);
extern void ovMdlDeleteTbl(void *table);
void sbinit_library_entry(void);
void sbinit_library_exit(void);
void sbinit_initialize_sections(void);

/* fills the stack with "SEGA", sets up the sections, then runs the game */
void sbinit_program_start(void)
{
    Uint32 *word;

    /* the version text is read and dropped, which keeps it linked in */
    *(volatile char *)k_shinobi_version_text;
    for (word = STACK_BOTTOM; word < STACK_TOP; word++) {
        *word = STACK_FILL;
    }
    sbinit_initialize_sections();
    sbinit_library_entry();
    game_main();
    sbinit_library_exit();
}

void sbinit_library_entry(void)
{
    ov_lib_register_list(k_sbinit_module_table);
}

void sbinit_library_exit(void)
{
    ovMdlDeleteTbl(k_sbinit_module_table);
}

void sbinit_initialize_sections(void)
{
    Uint8 *dst;
    Uint8 *src;

    for (dst = k_crt0_bss_start; dst < k_crt0_bss_end; dst++) {
        *dst = 0;
    }
    for (dst = k_crt0_data_init_dst, src = k_crt0_data_init_src; dst < k_crt0_data_init_dst_end;
         dst++, src++) {
        *dst = *src;
    }
    for (dst = k_sbinit_bss_start; dst < k_sbinit_bss_end; dst++) {
        *dst = 0;
    }
    for (dst = k_sbinit_data_ram_start, src = k_sbinit_data_rom_start; dst < k_sbinit_data_ram_end;
         dst++, src++) {
        *dst = *src;
    }
}
