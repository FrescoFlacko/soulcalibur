/* @unit 8c21ba8c-8c21bb0c @shc 5.1r08 -noextra */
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
extern SD_HOST_CMD sdgCmdMidiSetVol;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdMidiSetVol(SD_HANDLE *handle, Sint8 vol, Sint32 time)
{
    Sint32 ret;
    Sint32 val;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (handle == 0) {
        ret = 0x7000103;
        goto end;
    }
    val = vol + 0x80;
    sdgCmdMidiSetVol.id = 5;
    SD_ARG(sdgCmdMidiSetVol, 0) = handle->port;
    SD_ARG(sdgCmdMidiSetVol, 1) = val;
    SD_ARG(sdgCmdMidiSetVol, 2) = time;
    SD_ARG(sdgCmdMidiSetVol, 3) = time >> 8;
    ret = sdSetHostCmd(&sdgCmdMidiSetVol);
end:
    if (ret != 0)
        sdSysErrTrap(sdMidiSetVol, ret);
    return ret;
}
