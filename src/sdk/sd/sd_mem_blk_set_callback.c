/* @unit 8c22a558-8c22a570 @shc 5.1r08 -noextra */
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

Sint32 sdMemBlkSetCallback(SD_MEMBLK *blk, void (*func)(), void *arg)
{
    Sint32 ret = 0;

    if (blk == 0) {
        ret = 0x7000103;
        goto end;
    }
    blk->func = func;
    blk->arg = arg;
end:
    return ret;
}
