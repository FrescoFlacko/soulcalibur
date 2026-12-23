/* @unit 8c22a550-8c22a558 @fill 00 @shc 5.1r08 -noextra */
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

Sint32 sdMemBlkSetAdr(SD_MEMBLK *blk, void *src)
{
    blk->src = src;
    return 0;
}
