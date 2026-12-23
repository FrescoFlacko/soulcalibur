/* @unit 8c2455ac-8c2455ec @shc 5.1r08 -noextra */
extern char *sdgWrkPtr;
extern void sdSysErrTrap();

int sdMemBlkQueGetPushNum(int *num)
{
    int ret = 0;

    if (sdgWrkPtr == 0) {
        ret = 0x0d000001;
        goto end;
    }
    *num = *(int *)(sdgWrkPtr + 0x1a4);
end:
    if (ret != 0)
        sdSysErrTrap(sdMemBlkQueGetPushNum, ret);
    return ret;
}
