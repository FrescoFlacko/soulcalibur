/* @unit 8c21cb2c-8c21cb98 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;

typedef struct {
    Sint32 id;
    Sint32 data[4];
} SD_HOST_CMD;

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])

typedef struct {
    Sint8 kind;
    Sint8 port;
} SD_HANDLE;

extern SD_HOST_CMD sdgCmdShotSetVol;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdShotSetVol(SD_HANDLE *handle, Sint8 vol, Sint32 time)
{
    Sint32 ret;
    Sint32 val;

    if (handle == 0) {
        ret = 0x7000103;
        goto end;
    }
    val = vol + 0x80;
    sdgCmdShotSetVol.id = 0x15;
    SD_ARG(sdgCmdShotSetVol, 0) = handle->port;
    SD_ARG(sdgCmdShotSetVol, 1) = val;
    SD_ARG(sdgCmdShotSetVol, 2) = time;
    SD_ARG(sdgCmdShotSetVol, 3) = time >> 8;
    ret = sdSetHostCmd(&sdgCmdShotSetVol);
end:
    if (ret != 0)
        sdSysErrTrap(sdShotSetVol, ret);
    return ret;
}
