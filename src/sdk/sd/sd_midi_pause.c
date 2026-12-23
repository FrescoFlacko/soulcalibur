/* @unit 8c21b6fc-8c21b760 @shc 5.1r08 -noextra */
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

extern Sint32 sdgWrkPtr;
extern SD_HOST_CMD sdgCmdMidiPause;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdMidiPause(SD_HANDLE *handle)
{
    Sint32 ret;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (handle == 0) {
        ret = 0x7000103;
        goto end;
    }
    sdgCmdMidiPause.id = 3;
    SD_ARG(sdgCmdMidiPause, 0) = handle->port;
    ret = sdSetHostCmd(&sdgCmdMidiPause);
end:
    if (ret != 0)
        sdSysErrTrap(sdMidiPause, ret);
    return ret;
}
