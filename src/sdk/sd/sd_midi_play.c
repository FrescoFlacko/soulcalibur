/* @unit 8c21b760-8c21b7f4 @shc 5.1r08 -noextra */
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
extern SD_HOST_CMD sdgCmdMidiPlay;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdMidiPlay(SD_HANDLE *handle, Sint8 bank, Sint8 data, Sint8 pri)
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
    if (pri < 0 || pri > 31) {
        ret = 0x3000001;
        goto end;
    }
    sdgCmdMidiPlay.id = 1;
    SD_ARG(sdgCmdMidiPlay, 0) = handle->port;
    SD_ARG(sdgCmdMidiPlay, 1) = bank;
    SD_ARG(sdgCmdMidiPlay, 2) = data;
    SD_ARG(sdgCmdMidiPlay, 3) = pri << 3;
    ret = sdSetHostCmd(&sdgCmdMidiPlay);
end:
    if (ret != 0)
        sdSysErrTrap(sdMidiPlay, ret);
    return ret;
}
