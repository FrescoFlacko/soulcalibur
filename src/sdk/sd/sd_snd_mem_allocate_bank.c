/* @unit 8c22a6d4-8c22a86c @shc 5.1r08 -noextra */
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
    Sint32 adr;
    Sint32 size;
} SD_BANK;

typedef struct {
    SD_BANK midi_prg[16];
    SD_BANK midi_seq[16];
    SD_BANK shot[16];
    SD_BANK pstm[16];
    SD_BANK fx_out[16];
    SD_BANK fx_prg;
    SD_BANK fx_wrk;
} SD_BANK_TBL;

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
    Sint32 pad1d4[4];
    SD_BANK_TBL bank;
} SD_SYS_WRK;

extern SD_SYS_WRK *sdgWrkPtr;
extern Sint32 sdSndMemWriteSint32();

Sint32 sdSndMemAllocateBank(Sint32 id, Sint8 no, Sint32 adr, Sint32 size)
{
    Sint32 ret = 0;
    SD_BANK *snd;
    Sint32 one;
    SD_BANK *loc;
    SD_SYS_WRK *wrk = sdgWrkPtr;

    if (wrk == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (no < 0)
        goto range;
    one = 1;
    switch (id) {
    case 0x42534d53:
        if (no >= 16)
            goto range;
        snd = &((SD_BANK_TBL *)wrk->bank_adr)->midi_prg[no];
        loc = &wrk->bank.midi_prg[no];
        break;
    case 0x42504d53:
        if (no >= 16)
            goto range;
        snd = &((SD_BANK_TBL *)wrk->bank_adr)->midi_seq[no];
        loc = &wrk->bank.midi_seq[no];
        break;
    case 0x42534f53:
        if (no >= 16)
            goto range;
        snd = &((SD_BANK_TBL *)wrk->bank_adr)->shot[no];
        loc = &wrk->bank.shot[no];
        break;
    case 0x52535053:
        if (no >= 16)
            goto range;
        snd = &((SD_BANK_TBL *)wrk->bank_adr)->pstm[no];
        loc = &wrk->bank.pstm[no];
        break;
    case 0x42504653:
        if (no >= one)
            goto range;
        snd = &((SD_BANK_TBL *)wrk->bank_adr)->fx_out[0];
        loc = &wrk->bank.fx_out[0];
        break;
    case 0x424f4653:
        if (no >= one)
            goto range;
        snd = &((SD_BANK_TBL *)wrk->bank_adr)->fx_prg;
        loc = &wrk->bank.fx_prg;
        break;
    case 0x57504653:
        if (no >= one)
            {
range:
            ret = 0x8000003;
            goto end;
        }
        snd = &((SD_BANK_TBL *)wrk->bank_adr)->fx_wrk;
        loc = &wrk->bank.fx_wrk;
        break;
    case 0x56524453:
    case 0x544c4d53:
    case 0x44534d53:
    case 0x44534f53:
    case 0x44535053:
    default:
        ret = 0x9000001;
        goto end;
    }
    sdSndMemWriteSint32(&snd->adr, adr);
    sdSndMemWriteSint32(&snd->size, size);
    loc->adr = adr;
    loc->size = size;
end:
    return ret;
}
