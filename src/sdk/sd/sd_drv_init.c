/* @unit 8c21cbe4-8c21cce4 @shc 5.1r08 -noextra */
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
typedef struct {
    Sint32 id;
    Sint8 ver;
    Sint8 rev;
    Sint8 pad06[2];
    Sint32 size;
    Sint32 pad0c[5];
} SD_DRV_FILE;

extern SD_MEMBLK *volatile g_sd_drv_mem_blk;
extern Sint32 sdgExistSndDrv;
extern Sint32 sdARM7ResetKeep(), sdARM7ResetRel(), sdSndMemClear(), sdMemBlkCreate(),
    sdMemBlkDestroy(), sdMemBlkSetPrm(), sdMemBlkTransfer(), sdDrvGetInfo(),
    sdMemBlkExecuteCallback();

Sint32 sdDrvInit(SD_MEMBLK *drv)
{
    Sint32 ret = 0;
    Sint32 i;
    SD_DRV_FILE *file;

    if (drv == 0) {
        ret = 0x7000103;
        goto end;
    }
    file = drv->src;
    if (file->id != 0x56524453) {
        ret = 0x9000001;
        goto end;
    }
    if (file->ver != 1 || file->rev > 1) {
        ret = 0xb000002;
    } else {
        sdARM7ResetKeep();
        sdSndMemClear();
        sdMemBlkCreate(&g_sd_drv_mem_blk);
        sdMemBlkSetPrm(g_sd_drv_mem_blk, file + 1, file->size, -1, 0);
        sdMemBlkTransfer(g_sd_drv_mem_blk, 0);
        sdARM7ResetRel();
        for (i = 0x200000; i != 0; i--)
            ;
        sdgExistSndDrv = 1;
        sdDrvGetInfo();
        sdMemBlkExecuteCallback(drv);
    }
end:
    if (g_sd_drv_mem_blk != 0)
        sdMemBlkDestroy(g_sd_drv_mem_blk);
    if (ret != 0)
        sdSysErrTrap(sdDrvInit, ret);
    return ret;
}
