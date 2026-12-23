/* @unit 8c21b9fc-8c21ba8c @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef short Sint16;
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
extern SD_HOST_CMD sdgCmdMidiSetPitch;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdMidiSetPitch(SD_HANDLE *handle, Sint16 pitch, Sint32 time)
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
    val = pitch + 0x8000;
    sdgCmdMidiSetPitch.id = 8;
    SD_ARG(sdgCmdMidiSetPitch, 0) = handle->port;
    SD_ARG(sdgCmdMidiSetPitch, 2) = val;
    SD_ARG(sdgCmdMidiSetPitch, 3) = val >> 8;
    SD_ARG(sdgCmdMidiSetPitch, 4) = time;
    SD_ARG(sdgCmdMidiSetPitch, 5) = time >> 8;
    ret = sdSetHostCmd(&sdgCmdMidiSetPitch);
end:
    if (ret != 0)
        sdSysErrTrap(sdMidiSetPitch, ret);
    return ret;
}
