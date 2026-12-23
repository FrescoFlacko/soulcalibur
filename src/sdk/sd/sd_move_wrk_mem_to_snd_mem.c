/* @unit 8c2441fc-8c244280 @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;

extern void sdSysErrTrap();
extern Sint32 sdgG2LibResult;
extern Sint32 syG2Write();

Sint32 sdMoveWrkMemToSndMem(Sint32 src, Sint32 dst, Sint32 size, void (*func)(), void *arg)
{
    Sint32 ret = 0;

    if (((Uint32)src & 3) != 0 || (size & 3) != 0) {
        ret = 0x7fffffff;
        goto end;
    }
    sdgG2LibResult = syG2Write(src, dst + 0xa0800000, 4, size / 4, 1, 1);
    if (func != 0 && (Sint32)func != -1)
        func(arg);
end:
    if (ret != 0)
        sdSysErrTrap(sdMoveWrkMemToSndMem, ret);
    return ret;
}
