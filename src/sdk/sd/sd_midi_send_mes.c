/* @unit 8c21b7f4-8c21b870 @shc 5.1r08 -noextra */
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
extern SD_HOST_CMD sdgCmdMidiSendMes;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdMidiSendMes(SD_HANDLE *handle, Sint8 *mes)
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
    sdgCmdMidiSendMes.id = 0x86;
    SD_ARG(sdgCmdMidiSendMes, 2) = mes[0];
    SD_ARG(sdgCmdMidiSendMes, 3) = mes[1];
    SD_ARG(sdgCmdMidiSendMes, 4) = mes[2];
    SD_ARG(sdgCmdMidiSendMes, 5) = mes[3];
    ret = sdSetHostCmd(&sdgCmdMidiSendMes);
end:
    if (ret != 0)
        sdSysErrTrap(sdMidiSendMes, ret);
    return ret;
}
