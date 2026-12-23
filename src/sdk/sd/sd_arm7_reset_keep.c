/* @unit 8c22a220-8c22a29c @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;

typedef struct {
    Uint32 all;
} SD_REG;
extern SD_REG sdgArm7ResetReg;
extern Sint32 syG2Read(), syG2Write();

Sint32 sdARM7ResetKeep(void)
{
    Sint32 mask;
    Sint32 i;

    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    syG2Read(0xa0702c00, &sdgArm7ResetReg, 4, 1, 1, 1);
    sdgArm7ResetReg.all |= 1;
    syG2Write(&sdgArm7ResetReg, 0xa0702c00, 4, 1, 1, 1);
    _builtin_set_imask(mask);
    i = 0x100;
    while (--i != 0)
        ;
    return 0;
}
