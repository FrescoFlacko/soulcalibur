/* @unit 8c21b158-8c21b1b4 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;

typedef struct {
    Sint32 id;
    Sint32 data[4];
} SD_HOST_CMD;

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])

extern Sint32 sdgWrkPtr;
extern SD_HOST_CMD sdgCmdSndSetMasterVol;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdSndSetMasterVol(Sint8 vol)
{
    Sint32 ret;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    sdgCmdSndSetMasterVol.id = 0x81;
    SD_ARG(sdgCmdSndSetMasterVol, 0) = vol << 4;
    ret = sdSetHostCmd(&sdgCmdSndSetMasterVol);
end:
    if (ret != 0)
        sdSysErrTrap(sdSndSetMasterVol, ret);
    return ret;
}
