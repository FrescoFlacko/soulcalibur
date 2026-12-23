/* @unit 8c21b1b4-8c21b23c @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef unsigned char Uint8;
typedef int Sint32;

typedef struct {
    Sint32 id;
    Sint32 data[4];
} SD_HOST_CMD;

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])

extern Sint32 sdgWrkPtr;
extern SD_HOST_CMD sdgCmdSndSetSpace;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdSndSetSpace(Sint32 space)
{
    Sint32 ret;
    Uint8 *arg;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    sdgCmdSndSetSpace.id = 0x8a;
    arg = (Uint8 *)&SD_ARG(sdgCmdSndSetSpace, 0);
    switch (space) {
    case 0x4f4e4f4d:
        *arg = 0xff;
        break;
    case 0x4f525453:
        *arg = 0;
        break;
    default:
        ret = 0x3000001;
        goto end;
    }
    ret = sdSetHostCmd(&sdgCmdSndSetSpace);
end:
    if (ret != 0)
        sdSysErrTrap(sdSndSetSpace, ret);
    return ret;
}
