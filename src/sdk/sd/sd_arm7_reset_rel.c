/* @unit 8c22a29c-8c22a31c @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;

typedef struct {
    Uint32 all;
} SD_REG;
extern SD_REG g_sd_arm7_reset_reg;
extern Sint32 syG2Read(), syG2Write();

Sint32 sdARM7ResetRel(void)
{
    Sint32 mask;
    Sint32 i;

    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    syG2Read(0xa0702c00, &g_sd_arm7_reset_reg, 4, 1, 1, 1);
    g_sd_arm7_reset_reg.all &= ~1;
    syG2Write(&g_sd_arm7_reset_reg, 0xa0702c00, 4, 1, 1, 1);
    _builtin_set_imask(mask);
    i = 0x100;
    while (--i != 0)
        ;
    return 0;
}
