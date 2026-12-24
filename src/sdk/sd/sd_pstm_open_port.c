/* @unit 8c21bda8-8c21bf10 @shc 5.1r08 -noextra */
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
typedef char *va_list;
#define va_start(ap, param)                                                     \
    ((ap) = ((unsigned int)((char *)&(param) + sizeof(param)) % 4u              \
                 ? (char *)&(param) + sizeof(param) + (4u - sizeof(param) % 4u) \
                 : (char *)&(param) + sizeof(param)))
#define va_arg(ap, type)                                            \
    ((ap) = ((unsigned int)((ap) + sizeof(type)) % 4u               \
                 ? (ap) + sizeof(type) + (4u - sizeof(type) % 4u)   \
                 : (ap) + sizeof(type)),                            \
     *(type *)((unsigned int)((ap) - sizeof(type)) % 4u             \
                   ? (ap) - sizeof(type) - (4u - sizeof(type) % 4u) \
                   : (ap) - sizeof(type)))
extern Sint32 sdModuleOpenPort(), sdPstmSetUseCh(SD_HANDLE *, Sint8),
    sdPstmSetBaseVol(SD_HANDLE *, Sint8);

Sint32 sdPstmOpenPort(SD_HANDLE **handle, Sint8 num, ...)
{
    Sint32 ret = 0;
    Sint32 i;
    Sint8 bank[2];
    Sint8 *p;
    SD_PSTM *ps;
    Sint32 err;
    Sint8 val;
    Sint32 j;
    Sint8 port;
    va_list ap;

    if (sdgWrkPtr == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (num < 1 || num > 2)
        goto range;
    va_start(ap, num);
    for (i = 0; i < num; i++) {
        bank[i] = va_arg(ap, Sint32);
        if (bank[i] < 0 || bank[i] > 15) {
        range:
            err = 0x3000001;
            ret = err;
            goto end;
        }
    }
    for (i = num; i < 2; i++)
        bank[i] = -1;
    ret = sdModuleOpenPort(handle, 3);
    if (ret != 0)
        goto end;
    port = (*handle)->port;
    ps = &sdgWrkPtr->pstm[port];
    ps->type = 1;
    ps->max_ch = num;
    sdPstmSetUseCh(*handle, num);
    sdPstmSetBaseVol(*handle, 0);
    for (i = 0; i < num; i++) {
        ps->bank[i] = bank[i];
        ps->first[i] = 1;
        ps->pos[i] = 0;
        ps->cnt[i] = 0;
    }
end:
    if (ret != 0)
        sdSysErrTrap(sdPstmOpenPort, ret);
    return ret;
}
