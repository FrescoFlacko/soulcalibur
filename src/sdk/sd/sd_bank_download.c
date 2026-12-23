/* @unit 8c21b2b4-8c21b320 @shc 5.1r08 -noextra */
typedef signed char Sint8;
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
extern Sint32 sdSndMemGetBankStat(), sdMemBlkTransfer();

Sint32 sdBankDownload(SD_MEMBLK *blk, Sint32 kind, Sint8 no)
{
    Sint32 ret;
    Sint32 adr;
    Sint32 size;

    ret = sdSndMemGetBankStat(kind, no, &adr, &size);
    if (ret != 0)
        goto end;
    if (adr == 0 || size <= 0) {
        ret = 0x7fffffff;
        goto end;
    }
    ret = sdMemBlkTransfer(blk, adr);
    if (ret != 0)
        goto end;
end:
    if (ret != 0)
        sdSysErrTrap(sdBankDownload, ret);
    return ret;
}
