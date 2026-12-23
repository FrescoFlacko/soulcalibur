/* @unit 8c21cce4-8c21cd10 @shc 5.1r08 -noextra */
typedef int Sint32;

extern void sdSysErrTrap();
extern Sint32 sdSysWrkInit();

Sint32 sdLibInit(void)
{
    Sint32 ret;

    ret = sdSysWrkInit(0);
end:
    if (ret != 0)
        sdSysErrTrap(sdLibInit, ret);
    return ret;
}
