/* @unit 8c21c930-8c21c980 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;

typedef struct {
    Sint8 kind;
    Sint8 port;
} SD_HANDLE;

extern Sint32 sdgWrkPtr;
extern Sint32 sdModuleOpenPort(SD_HANDLE *, Sint32);
extern void sdSysErrTrap();

Sint32 sdShotOpenPort(SD_HANDLE *handle)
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
    ret = sdModuleOpenPort(handle, 2);
end:
    if (ret != 0)
        sdSysErrTrap(sdShotOpenPort, ret);
    return ret;
}
