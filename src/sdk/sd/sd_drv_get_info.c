/* @unit 8c22b9a4-8c22bab8 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef unsigned char Uint8;
typedef int Sint32;
typedef unsigned int Uint32;

typedef struct {
    Sint8 kind;
    Sint8 port;
    Sint8 delay;
    Sint8 pad03;
    Sint32 used;
} SD_HANDLE;

typedef struct {
    Uint8 flg;
    Sint8 vol;
    Sint8 pan;
    Sint8 pad03;
    Sint32 speed;
    Sint32 pitch;
    Sint32 pad0c;
    Sint8 fx_lev;
    Sint8 drct_lev;
    Sint8 pad12[2];
    Uint32 total;
    Sint32 cur_adr;
    Uint32 err;
} SD_PORT_STAT;

typedef struct {
    SD_PORT_STAT midi[16];
    SD_PORT_STAT shot[16];
    SD_PORT_STAT pstm[8][2];
} SD_STAT_AREA;

typedef struct {
    Sint32 type;
    Sint8 max_ch;
    Sint8 use_ch;
    Sint8 base_vol;
    Sint8 bank[5];
    Sint32 first[2];
    Sint32 pos[2];
    Sint32 pan[2];
    Sint32 cnt[2];
} SD_PSTM;

typedef struct {
    Sint32 id;
    Sint32 data[4];
} SD_HOST_CMD;

typedef struct {
    SD_HOST_CMD cmd;
    Sint32 used;
    Sint32 time;
} SD_CMD_ENTRY;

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

typedef struct {
    SD_MEMBLK *blk;
    void *dst;
} SD_BLK_QUE;

typedef struct {
    Sint8 (*prim)[16];
    Sint32 prim_cnt;
    Sint32 prim_busy;
    SD_CMD_ENTRY *buf;
    Sint32 max;
    Sint32 cnt;
    Sint32 wr;
    Sint32 rd;
    SD_MEMBLK *blk;
} SD_CMD_WRK;

typedef struct {
    SD_HANDLE handle[21];
    SD_PSTM pstm[4];
    SD_CMD_WRK cmd;
    SD_MEMBLK *blk;
    Sint32 blk_max;
    Sint32 blk_used;
    Sint32 blk_start;
    Sint32 blk_end;
    SD_MEMBLK *blk_cur;
    SD_BLK_QUE *que;
    Sint32 que_max;
    Sint32 que_wr;
    Sint32 que_rd;
    Sint32 que_cnt;
    Sint32 dma_mode;
    Sint32 dma;
    Sint32 pad1b0;
    Sint32 pad1b4;
    SD_STAT_AREA *stat;
    Sint32 prim_adr;
    Sint32 bank_adr;
    Sint32 adr_1c4;
    Sint32 adr_1c8;
    Sint32 pad1cc;
    Sint8 ver;
    Sint8 rev;
    Sint8 rel;
    Sint8 bld;
} SD_SYS_WRK;

extern SD_SYS_WRK *sdgWrkPtr;
extern void sdSysErrTrap();
extern Sint32 sdSndMemReadSint8(), sdSndMemReadSint32();

Sint32 sdDrvGetInfo(void)
{
    Sint32 ret = 0;
    Sint32 top;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    top = sdgWrkPtr->pad1cc + 32;
    sdgWrkPtr->pad1b0 = top;
    sdSndMemReadSint8(top, &sdgWrkPtr->ver);
    sdSndMemReadSint8(top + 1, &sdgWrkPtr->rev);
    if (sdgWrkPtr->ver == 1 && sdgWrkPtr->rev == 0)
        sdSndMemReadSint8(top + 3, &sdgWrkPtr->rel);
    else
        sdSndMemReadSint8(top + 2, &sdgWrkPtr->rel);
    sdgWrkPtr->bld = 0;
    sdSndMemReadSint32(top + 0xa0, &sdgWrkPtr->pad1b4);
    sdSndMemReadSint32(top + 0xa4, &sdgWrkPtr->stat);
    sdSndMemReadSint32(top + 0xa8, &sdgWrkPtr->prim_adr);
    sdSndMemReadSint32(top + 0xac, &sdgWrkPtr->bank_adr);
    sdSndMemReadSint32(top + 0xb0, &sdgWrkPtr->adr_1c4);
    sdSndMemReadSint32(top + 0xb4, &sdgWrkPtr->adr_1c8);
end:
    if (ret != 0)
        sdSysErrTrap(sdDrvGetInfo, ret);
    return ret;
}
