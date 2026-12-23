/* @unit 8c21c254-8c21c3e4 @shc 5.1r08 -noextra */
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
extern Sint8 k_sd_pstm_pan_channel_codes[4];

/* n-th argument byte behind the command number */
#define SD_ARG(cmd, n) (((Sint8 *)&(cmd))[4 + (n)])
extern SD_HOST_CMD sdgCmdPstmSetPan;
extern Sint32 sdSetHostCmd(SD_HOST_CMD *);

Sint32 sdPstmSetPan(SD_HANDLE *handle, Sint8 ch, Sint8 pan, Sint32 time)
{
    Sint32 ret;
    Sint32 i;
    Sint8 lo;
    Sint8 *arg;
    Sint32 hi;
    Sint32 t;
    Sint32 val[2];
    Sint8 port;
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
    port = handle->port;
    ps = &wrk->pstm[port];
    ps->pan[ch] = pan;
    for (i = 0; i < ps->use_ch; i++)
        val[i] = pan;
    switch (ps->use_ch) {
    case 1:
        break;
    case 2:
        switch (ch) {
        case 0:
            val[0] += 128;
            break;
        case 1:
            val[1] -= 128;
            if (val[1] >= -1)
                val[1] = -2;
            break;
        }
        for (i = 0; i < ps->use_ch; i++)
            val[i] /= 2;
        break;
    }
    for (i = 0; i < ps->use_ch; i++)
        val[i] += 128;
    sdgCmdPstmSetPan.id = 38;
    SD_ARG(sdgCmdPstmSetPan, 0) = k_sd_pstm_pan_channel_codes[ch & 3] | port;
    arg = &SD_ARG(sdgCmdPstmSetPan, 1);
    lo = time;
    t = time >> 8;
    hi = t;
    switch (ch) {
    case 0:
        *arg = val[0];
        SD_ARG(sdgCmdPstmSetPan, 2) = lo;
        SD_ARG(sdgCmdPstmSetPan, 3) = hi;
        SD_ARG(sdgCmdPstmSetPan, 5) = 0;
        SD_ARG(sdgCmdPstmSetPan, 6) = 0;
        SD_ARG(sdgCmdPstmSetPan, 7) = 0;
        break;
    case 1:
        *arg = 0;
        SD_ARG(sdgCmdPstmSetPan, 2) = 0;
        SD_ARG(sdgCmdPstmSetPan, 3) = 0;
        SD_ARG(sdgCmdPstmSetPan, 5) = val[1];
        SD_ARG(sdgCmdPstmSetPan, 6) = lo;
        SD_ARG(sdgCmdPstmSetPan, 7) = hi;
        break;
    }
    ret = sdSetHostCmd(&sdgCmdPstmSetPan);
end:
    if (ret != 0)
        sdSysErrTrap(sdPstmSetPan, ret);
    return ret;
}
