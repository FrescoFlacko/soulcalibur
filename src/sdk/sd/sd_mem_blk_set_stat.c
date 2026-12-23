/* @unit 8c22a570-8c22a578 @fill 00 @shc 5.1r08 -noextra */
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

Sint32 sdMemBlkSetStat(SD_MEMBLK *blk, Sint32 stat)
{
    blk->stat = stat;
    return 0;
}
