/* @unit 8c21c620-8c21c838 @shc 5.1r08 -noextra */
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
typedef struct {
    Sint32 busy;
    SD_MEMBLK *src;
    SD_MEMBLK *blk;
    SD_HANDLE *handle;
    Sint32 wrap;
} SD_PSTM_TRANS;

extern SD_PSTM_TRANS sd_pstm_transfer_table[4][2];
extern Sint32 sdMemBlkCreate(), sdMemBlkSetPrm(), sdSndMemGetBankStat(), sdSndMemReadUint32(),
    sdSndMemWriteUint32(), sdMemBlkTransfer(), sdMemBlkExecuteCallback();
void sd_pstm_transfer_end_callback();

Sint32 sdPstmTransferWaveData(SD_HANDLE *handle, Sint8 ch, SD_MEMBLK *blk)
{
    Sint32 ret = 0;
    Sint32 adr;
    Sint32 len;
    Sint32 size;
    SD_PSTM *ps;
    Uint32 val;
    Sint32 ofs;
    Sint8 port;
    SD_SYS_WRK *wrk = sdgWrkPtr;

    if (wrk == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (handle == 0 || blk == 0) {
        ret = 0x7000103;
        goto end;
    }
    port = handle->port;
    ps = &wrk->pstm[port];
    if (sd_pstm_transfer_table[port][ch].blk == 0)
        sdMemBlkCreate(&sd_pstm_transfer_table[port][ch].blk);
    sd_pstm_transfer_table[port][ch].busy = 1;
    sd_pstm_transfer_table[port][ch].src = blk;
    sd_pstm_transfer_table[port][ch].handle = handle;
    sdMemBlkSetPrm(sd_pstm_transfer_table[port][ch].blk, blk->src, blk->size,
                   sd_pstm_transfer_end_callback, &sd_pstm_transfer_table[port][ch]);
    ofs = ps->pos[ch];
    len = blk->size;
    if (ps->use_ch <= ch)
        goto range;
    sdSndMemGetBankStat(0x52535053, ps->bank[ch], &adr, &size);
    switch (ps->type) {
    case 2:
        if (size > 0x7f00)
            size = 0x7000;
        break;
    case 0:
        if (size > 0xff00)
            size = 0xf000;
        break;
    case 1:
        break;
    }
    if (ps->pos[ch] + len > size) {
        goto range;
    }
    if (sd_pstm_transfer_table[port][ch].wrap == 1) {
        sdSndMemReadUint32(adr, &val);
        sdSndMemWriteUint32(size + adr, val);
        sd_pstm_transfer_table[port][ch].wrap = 0;
    }
    if (ps->pos[ch] == 0)
        sd_pstm_transfer_table[port][ch].wrap = 1;
    sdMemBlkTransfer(sd_pstm_transfer_table[port][ch].blk, adr + ofs);
    ps->pos[ch] += len;
    if (ps->pos[ch] == size) {
        ps->pos[ch] = 0;
        ps->cnt[ch]++;
    }
    goto end;
range:
    ret = 0x3000001;
end:
    if (ret == 0)
        return ret;
    sdSysErrTrap(sdPstmTransferWaveData, ret);
    return ret;
}

void sd_pstm_transfer_end_callback(SD_PSTM_TRANS *p)
{
    sdMemBlkExecuteCallback(p->src);
}
