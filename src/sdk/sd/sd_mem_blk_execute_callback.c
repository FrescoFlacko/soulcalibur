/* @unit 8c22a4bc-8c22a50c @shc 5.1r08 -noextra */
typedef int Sint32;

typedef struct {
    Sint32 used;
    Sint32 stat;
    void *src;
    Sint32 size;
    void (*func)();
    void *arg;
    Sint32 done;
    Sint32 pad1c;
} SD_MEMBLK;

extern void sdSysErrTrap();

Sint32 sdMemBlkExecuteCallback(SD_MEMBLK *blk)
{
    Sint32 ret = 0;
    SD_MEMBLK *p = blk;

    if (blk == 0) {
        ret = 0x7000103;
        goto end;
    }
    if (p->func != 0) {
        if ((Sint32)p->func == -1)
            p->done = 1;
        else
            p->func(p->arg);
    }
end:
    if (ret != 0)
        sdSysErrTrap(sdMemBlkExecuteCallback, ret);
    return ret;
}
