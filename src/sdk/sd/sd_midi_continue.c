/* @unit 8c21b564-8c21b5c8 @shc 5.1r08 -noextra */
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
extern SD_HOST_CMD sdgCmdMidiContinue;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdMidiContinue(SD_HANDLE *handle)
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
    sdgCmdMidiContinue.id = 4;
    SD_ARG(sdgCmdMidiContinue, 0) = handle->port;
    ret = sdSetHostCmd(&sdgCmdMidiContinue);
end:
    if (ret != 0)
        sdSysErrTrap(sdMidiContinue, ret);
    return ret;
}
