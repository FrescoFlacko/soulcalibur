/* @unit 8c22b248-8c22b2d8 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef unsigned char Uint8;
typedef short Sint16;
typedef int Sint32;
typedef unsigned int Uint32;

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
    Sint8 pad000[0x1b8];
    SD_STAT_AREA *stat;
} SD_SYS_WRK;

typedef struct {
    Sint8 kind;
    Sint8 port;
} SD_HANDLE;

extern SD_SYS_WRK *sdgWrkPtr;
extern Sint32 sdSndMemReadSint32();
extern void sdSysErrTrap();

Sint32 sdPstmGetPitch(SD_HANDLE *handle, Sint8 ch, Sint16 *pitch)
{
    Sint32 ret = 0;
    Sint32 val;
    SD_SYS_WRK *wrk = sdgWrkPtr;
    Sint32 *src;

    if (wrk == 0) {
        ret = 0xd000001;
        goto end;
    }
    if (handle == 0) {
        ret = 0x7000103;
        goto end;
    }
    if (pitch == 0) {
        ret = 0x7000203;
        goto end;
    }
    src = &wrk->stat->pstm[handle->port][ch].pitch;
    sdSndMemReadSint32(src, &val);
    *pitch = val;
end:
    if (ret != 0)
        sdSysErrTrap(sdPstmGetPitch, ret);
    return ret;
}
