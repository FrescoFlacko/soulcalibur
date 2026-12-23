/* @unit 8c21c1e4-8c21c254 @shc 5.1r08 -noextra */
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
extern SD_HOST_CMD sdgCmdPstmSetFxLev;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdPstmSetFxLev(SD_HANDLE *handle, Sint8 lev)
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
    val = lev + 0x80;
    sdgCmdPstmSetFxLev.id = 0x2a;
    SD_ARG(sdgCmdPstmSetFxLev, 0) = handle->port;
    SD_ARG(sdgCmdPstmSetFxLev, 1) = val;
    ret = sdSetHostCmd(&sdgCmdPstmSetFxLev);
end:
    if (ret != 0)
        sdSysErrTrap(sdPstmSetFxLev, ret);
    return ret;
}
