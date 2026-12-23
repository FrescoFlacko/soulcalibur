/* @unit 8c22a50c-8c22a550 @shc 5.1r08 -noextra */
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

Sint32 sdMemBlkGetStat(SD_MEMBLK *blk, Sint32 *stat)
{
    Sint32 ret = 0;

    if (blk == 0) {
        ret = 0x7000103;
        goto end;
    }
    if (stat == 0) {
        ret = 0x7000203;
        goto end;
    }
    *stat = blk->stat;
end:
    if (ret != 0)
        sdSysErrTrap(sdMemBlkGetStat, ret);
    return ret;
}
