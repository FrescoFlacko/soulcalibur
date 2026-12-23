/* @unit 8c21b6b4-8c21b6fc @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;

typedef struct {
    Sint8 kind;
    Sint8 port;
} SD_HANDLE;

extern Sint32 sdgWrkPtr;
extern Sint32 sdModuleOpenPort(SD_HANDLE *, Sint32);
extern void sdSysErrTrap();

Sint32 sdMidiOpenPort(SD_HANDLE *handle)
{
    Sint32 ret = 0;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (handle != 0)
        ret = sdModuleOpenPort(handle, 1);
end:
    if (ret != 0)
        sdSysErrTrap(sdMidiOpenPort, ret);
    return ret;
}
