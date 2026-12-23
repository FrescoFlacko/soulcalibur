/* @unit 8c21c16c-8c21c1e4 @shc 5.1r08 -noextra */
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
extern SD_HOST_CMD sdgCmdPstmSetFxCh;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);
extern void sdSysErrTrap();

Sint32 sdPstmSetFxCh(SD_HANDLE *handle, Sint8 ch, Sint8 lev)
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
    sdgCmdPstmSetFxCh.id = 0x29;
    SD_ARG(sdgCmdPstmSetFxCh, 0) = handle->port;
    SD_ARG(sdgCmdPstmSetFxCh, 1) = ch;
    SD_ARG(sdgCmdPstmSetFxCh, 2) = val;
    ret = sdSetHostCmd(&sdgCmdPstmSetFxCh);
end:
    if (ret != 0)
        sdSysErrTrap(sdPstmSetFxCh, ret);
    return ret;
}
