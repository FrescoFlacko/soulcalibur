/* @unit 8c21bf10-8c21c01c @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef unsigned char Uint8;
typedef unsigned short Uint16;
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
    Sint8 ver[4];
} SD_SYS_WRK;

extern SD_SYS_WRK *sdgWrkPtr;
extern void sdSysErrTrap();

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])
#define SD_ARG_AT(cmd, n) (((Sint8 *)&((Sint32 *)&(cmd))[1])[n])
extern SD_HOST_CMD sdgCmdPstmPlay;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);

Sint32 sdPstmPlay(SD_HANDLE *handle, Sint32 mode, Uint16 freq, Sint8 bank)
{
    Sint32 ret;
    Sint32 i;
    Sint32 bits;
    Sint32 st;
    Sint8 *p;
    Sint32 port;
    SD_PSTM *ps;
    SD_SYS_WRK *wrk = sdgWrkPtr;

    if (wrk == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (handle == 0) {
        ret = 0x7000103;
        goto end;
    }
    if (bank & 0xfffffff0)
        goto err;
    port = handle->port;
    ps = &wrk->pstm[(Sint8)port];
    ps->type = mode;
    switch (ps->use_ch) {
    case 1:
        st = 0;
        break;
    case 2:
        st = 0x80;
        break;
    default:
        goto err;
    }
    switch (ps->type) {
    case 1:
        bits = 0;
        break;
    case 0:
        bits = 0x10;
        break;
    case 2:
        bits = 0x30;
        break;
    default:
    err:
        ret = 0x3000001;
        goto end;
    }
    ps->first[0] = 0;
    ps->first[1] = 0;
    *(Sint32 *)&sdgCmdPstmPlay = 33;
    SD_ARG(sdgCmdPstmPlay, 0) = (port |= st) | bits;
    SD_ARG(sdgCmdPstmPlay, 1) = ps->base_vol;
    SD_ARG(sdgCmdPstmPlay, 2) = freq;
    SD_ARG(sdgCmdPstmPlay, 3) = freq >> 8;
    SD_ARG(sdgCmdPstmPlay, 4) = bank << 3;
    p = ps->bank;
    for (i = 5; i < 7; i++)
        SD_ARG_AT(sdgCmdPstmPlay, i) = *p++;
    ret = sdSetHostCmd(&sdgCmdPstmPlay);
end:
    if (ret != 0)
        sdSysErrTrap(sdPstmPlay, ret);
    return ret;
}
