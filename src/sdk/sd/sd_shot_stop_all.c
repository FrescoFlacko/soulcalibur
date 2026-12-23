/* @unit 8c21cb98-8c21cbe4 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;

typedef struct {
    Sint32 id;
    Sint32 data[4];
} SD_HOST_CMD;

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])

extern Sint32 sdgWrkPtr;
extern SD_HOST_CMD sdgCmdShotStopAll;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdShotStopAll(void)
{
    Sint32 ret;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    sdgCmdShotStopAll.id = 0x1f;
    ret = sdSetHostCmd(&sdgCmdShotStopAll);
end:
    if (ret != 0)
        sdSysErrTrap(sdShotStopAll, ret);
    return ret;
}
