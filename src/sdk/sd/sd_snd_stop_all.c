/* @unit 8c21b23c-8c21b2b4 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;

typedef struct {
    Sint32 id;
    Sint32 data[4];
} SD_HOST_CMD;

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])

extern Sint32 sdgWrkPtr;
extern SD_HOST_CMD sdgCmdSndStopAll;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdSndStopAll(void)
{
    Sint32 ret;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    sdgCmdSndStopAll.id = 0x80;
    SD_ARG(sdgCmdSndStopAll, 0) = 1;
    SD_ARG(sdgCmdSndStopAll, 1) = 1;
    SD_ARG(sdgCmdSndStopAll, 2) = 1;
    SD_ARG(sdgCmdSndStopAll, 3) = 1;
    SD_ARG(sdgCmdSndStopAll, 4) = 0;
    SD_ARG(sdgCmdSndStopAll, 5) = 0;
    ret = sdSetHostCmd(&sdgCmdSndStopAll);
end:
    if (ret != 0)
        sdSysErrTrap(sdSndStopAll, ret);
    return ret;
}
