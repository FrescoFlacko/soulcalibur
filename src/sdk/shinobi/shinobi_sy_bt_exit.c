/* @unit 8c21fb28-8c21fb4c @fill 00 @shc 5.1r08 -noextra */
/* Shinobi: leave for the boot ROM's menu, and its disc check (sg_sybt.c).
   The structure follows the Sonic Adventure decompilation, checked against this ROM. */
/* the boot ROM's system call vector and its function numbers */
#define BOOT_SYSTEM (*(int (**)(int func))0x8c0000e0)
#define BOOT_EXIT 1
#define BOOT_CHECK_DISC 2
extern void shinobi_cache_purge_all(void);

/* sys_exit_to_bios */
void syBtExit(void)
{
    BOOT_SYSTEM(BOOT_EXIT);
}

int syBtCheckDisc(void)
{
    shinobi_cache_purge_all();
    return BOOT_SYSTEM(BOOT_CHECK_DISC);
}
