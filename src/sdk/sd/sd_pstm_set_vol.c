/* @unit 8c21c4a4-8c21c570 @shc 5.1r08 -noextra */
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
    Sint8 ver[4];
} SD_SYS_WRK;

extern SD_SYS_WRK *sdgWrkPtr;
extern void sdSysErrTrap();
extern Sint8 k_sd_pstm_vol_channel_codes[4];

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])
extern SD_HOST_CMD sdgCmdPstmSetVol;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);

Sint32 sdPstmSetVol(SD_HANDLE *handle, Sint8 ch, Sint8 vol, Sint32 time)
{
    Sint32 ret;
    Sint32 val;
    Sint8 lo;
    Sint32 hi;
    Sint32 t;
    Sint8 port;

    register SD_SYS_WRK *wrk;

    wrk = sdgWrkPtr;
    if (wrk == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (handle == 0) {
        ret = 0x7000103;
        goto end;
    }

    port = handle->port;
    val = vol + 0x80;

    sdgCmdPstmSetVol.id = 37;
    SD_ARG(sdgCmdPstmSetVol, 0) = k_sd_pstm_vol_channel_codes[ch & 3] | port;
    t = time;
    lo = t;
    t >>= 8;
    hi = t;
    if (ch == 0 || ch == -1) {
        SD_ARG(sdgCmdPstmSetVol, 1) = val;
        SD_ARG(sdgCmdPstmSetVol, 2) = lo;
        SD_ARG(sdgCmdPstmSetVol, 3) = hi;
    }
    if (ch == 1 || ch == -1) {
        SD_ARG(sdgCmdPstmSetVol, 5) = val;
        SD_ARG(sdgCmdPstmSetVol, 6) = lo;
        SD_ARG(sdgCmdPstmSetVol, 7) = hi;
    }

    ret = sdSetHostCmd(&sdgCmdPstmSetVol);
end:
    if (ret != 0)
        sdSysErrTrap(sdPstmSetVol, ret);
    return ret;
}
