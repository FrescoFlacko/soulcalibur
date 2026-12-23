/* @unit 8c2442d0-8c24430c @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;

typedef struct {
    Sint8 kind;
    Sint8 port;
    Sint8 delay;
    Sint8 pad03;
    Sint32 used;
} SD_HANDLE;

extern void sdSysErrTrap();

Sint32 sdModuleCheckPort(SD_HANDLE *handle)
{
    Sint32 ret = 0;

    if (handle == 0) {
        ret = 0x7000103;
        goto end;
    }
    if (handle->used != 1)
        ret = 0x7000102;
end:
    if (ret != 0)
        sdSysErrTrap(sdModuleCheckPort, ret);
    return ret;
}
