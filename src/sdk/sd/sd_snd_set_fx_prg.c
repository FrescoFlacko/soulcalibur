/* @unit 8c21b0cc-8c21b158 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;

typedef struct {
    Sint32 id;
    Sint32 data[4];
} SD_HOST_CMD;

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])

extern Sint32 sdgWrkPtr;
extern SD_HOST_CMD sdgCmdSndSetFxPrg;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdSndSetFxPrg(Sint8 prg, Sint8 bank)
{
    Sint32 ret;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (prg < 0 || bank < 0) {
        ret = 0x3000001;
        goto end;
    }
    sdgCmdSndSetFxPrg.id = 0x84;
    SD_ARG(sdgCmdSndSetFxPrg, 0) = prg;
    ret = sdSetHostCmd(&sdgCmdSndSetFxPrg);
    if (ret != 0)
        goto end;
    sdgCmdSndSetFxPrg.id = 0x82;
    SD_ARG(sdgCmdSndSetFxPrg, 0) = bank;
    ret = sdSetHostCmd(&sdgCmdSndSetFxPrg);
end:
    if (ret != 0)
        sdSysErrTrap(sdSndSetFxPrg, ret);
    return ret;
}
