/* @unit 8c21e160-8c21ea44 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned char Uint8;
typedef signed char Sint8;
typedef short Sint16;
typedef unsigned int Uint32;
typedef int Sint32;
typedef Sint32 Bool;
extern Uint32 syTmrGetCount(void);
extern Uint32 syTmrDiffCount(Uint32 count1, Uint32 count2);
typedef struct GDS_FS_HANDLE *GDFS;
typedef struct GDS_FS_DIRREC_TBL *GDFS_DIRREC;
typedef struct GDS_FS_WORK GDFS_WORK;
typedef struct GDS_DCF GD_DCF;
typedef struct GDS_FS_LIF GDFS_LIF;
typedef void (*GDFS_FUNC)(void *obj);
typedef void (*GDFS_ERRFUNC)(void *obj, Sint32 err);
typedef struct GDS_FS_HANDLE {
    GDFS_WORK *wk;
    Sint32 fid;
    Sint32 fad;
    Sint32 fsize;
    Sint32 fsctsize;
    Sint32 ofs;
    Sint32 trnsed;
    Sint32 rsize;
    Sint32 trsize;
    GDFS_FUNC rdendcb;
    void *rdcb_1st;
    GDFS_FUNC trendcb;
    void *trcb_1st;
    GDFS_ERRFUNC errcb;
    void *errcb_1st;
    Sint32 gdchn;
    volatile Sint32 gdchn_wait;
    Sint32 ex_errcode;
    Sint16 act;
    Sint16 trflag;
    Sint16 used;
    Sint16 tmode;
    Sint16 stat;
    Sint16 err;
} GDFS_HANDLE;
typedef struct GDS_FS_DIRREC_ENT {
    Sint32 fad;
    Sint32 fsize;
    Uint8 flag;
    Uint8 sid;
    Sint8 fname[(30 + 1) + 1];
    Sint8 pad[2];
} GDFS_DIRREC_ENT;
typedef struct GDS_FS_DIRREC_TBL {
    Sint32 dir_num;
    Sint32 max_ent;
    Sint32 dir_fad;
    Sint32 pad;
    GDFS_DIRREC_ENT dirrec_tbl[1];
} GDFS_DIRREC_TBL;
typedef struct GDS_FS_DIRINFO {
    Sint32 fad;
    Sint32 fsize;
    Uint8 flag;
    Uint8 pad[3];
} GDFS_DIRINFO;
typedef struct GDS_FS_DAINFO {
    Sint32 track;
    Sint32 min;
    Sint32 sec;
    Sint32 frame;
    Sint32 fad;
} GDFS_DAINFO;
struct GDS_FS_WORK {
    Sint32 max_open;
    Sint32 pathtbl_fad;
    Sint32 pathtbl_size;
    GD_DCF *dcf;
    GDFS_DIRREC curdir;
    GDFS syshdl;
    GDFS hndtbl;
    volatile GDFS now_work;
    volatile Sint32 f_svr;
    GDFS_ERRFUNC g_errcb;
    void *g_errcb_1st;
    Sint32 gdc_ver;
    Sint32 errstat;
    Sint32 istray;
    Sint16 f_init;
    Sint16 daplayed;
    GDFS_LIF *liftbl;
    Uint32 sctbuf[((2048 * 2) + 64) / 4];
    GDFS_HANDLE hndlist[1];
};
extern Sint32 gdFsLoadDir(const char *dirname, GDFS_DIRREC gf_dirrec);
struct GDS_DCF {
    Sint32 (*init_system)(void);
    Sint32 (*read)(Sint32 fad, Sint32 nsct, void *buf, Sint32 tmode);
    Sint32 (*req_gd_read)(Sint32 fad, Sint32 nsct);
    Sint32 (*trans)(Sint32 gdchn, void *buf, Sint32 nbytes);
    Sint32 (*get_cmd_stat)(Sint32 gdchn, Sint32 *info);
    void (*read_abort)(Sint32 gdchn);
    Sint32 (*seek)(Sint32 fad);
    Sint32 (*init_drive)(void);
    Bool (*get_drv_stat)(Sint32 *info);
    Sint32 (*check_trans)(Sint32 gdchn, Sint32 *size);
    Sint32 (*da_play)(Sint32 st_track, Sint32 end_track, Sint32 reptime);
    Sint32 (*da_play_sct)(Sint32 st_sct, Sint32 end_sct, Sint32 reptime);
    Sint32 (*da_pause)(void);
    Sint32 (*da_release)(Sint32 reptime);
    Sint32 (*get_toc)(Sint32 type, void *buf);
    Sint32 (*get_scd)(Sint32 type, Sint32 size, void *buf);
    Bool (*exec_server)(void);
    void (*reset)(void);
    Sint32 (*get_pos)(Sint32 *stat, Sint32 *track, Sint32 *fad, Sint32 *index);
    Sint32 (*get_ver)(char *ver);
};
struct GDS_FS_LIF {
    void *reserved_00[3];
    Sint32 (*init)(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                   void *dirbuf, GDFS_LIF *lif);
    Sint32 (*reinit)(void);
    void (*finish)(void);
    Sint32 (*set_global_err)(Sint32 err);
    Sint32 (*read_w)(Sint32 fad, Sint32 nsct, void *buf);
    Sint32 (*load_dir)(const char *dirname, GDFS_DIRREC gf_dirrec);
    Sint32 (*load_dir_fast)(const char *dirname, GDFS_DIRREC gf_dirrec);
    Sint32 (*set_dir)(GDFS_DIRREC gf_dirrec);
    Sint32 (*get_dir_info)(const char *name, GDFS_DIRINFO *dirinfo);
    GDFS (*get_work_hn)(void);
    GDFS (*get_sys_hn)(void);
    GDFS (*create_hn)(GDFS gdfs, Sint32 fid, Sint32 fad, Sint32 fsize);
    GDFS (*open)(const char *fname, GDFS_DIRREC gf_dirrec);
    GDFS (*open_fast)(const char *fname, GDFS_DIRREC gf_dirrec);
    GDFS (*open_range)(Sint32 stsct, Sint32 nsct);
    void (*exec_server)(void);
    Sint32 (*get_global_err)(void);
    Sint32 (*get_toc)(Sint32 type, void *buf);
    Sint32 (*get_drv_stat)(void);
    Sint32 (*req_drv_stat)(void);
    Sint32 (*da_play)(Sint32 st_track, Sint32 end_track, Sint32 reptime);
    Sint32 (*da_play_sct)(Sint32 st_sct, Sint32 end_sct, Sint32 reptime);
    Sint32 (*da_stop)(void);
    Sint32 (*da_pause)(void);
    Sint32 (*da_release)(Sint32 reptime);
    Sint32 (*da_get_info)(GDFS_DAINFO *dainfo);
    void (*entry_err_func_all)(void (*erfunc)(void *, Sint32), void *obj);
    Bool (*is_tray_open)(void);
};
typedef struct GDS_FS_HANDLE * sa2_GDS_FS_HANDLE_p1;
typedef struct GDS_FS_DIRREC_TBL * sa2_GDS_FS_DIRREC_TBL_p1;
long gdFsWaitCompleteReq(struct GDS_FS_HANDLE * gdfs);
sa2_GDS_FS_HANDLE_p1 gdFsReopenHn(struct GDS_FS_HANDLE * gdfs, long fid, long fad, long fsize);
sa2_GDS_FS_DIRREC_TBL_p1 gdFsCreateDirhn(void *dirbuf, long max_dirent);
long gdFsChangeDir(const char *dirname);
void gdFsClose(struct GDS_FS_HANDLE * gdfs);
int gdFsGetFileSize(struct GDS_FS_HANDLE * gdfs, long *fsize);
int gdFsGetFileSctSize(struct GDS_FS_HANDLE * gdfs, long *fsctsize);
int gdFsGetFileFad(struct GDS_FS_HANDLE * gdfs, long *fad);
long gdFsSeek(struct GDS_FS_HANDLE * gdfs, long sctno, long type);
long gdFsTell(struct GDS_FS_HANDLE * gdfs);
long gdFsCheckEof(struct GDS_FS_HANDLE * gdfs, int *iseof);
long gdFsSetTmode(struct GDS_FS_HANDLE * gdfs, long tmode);
long gdFsRead(struct GDS_FS_HANDLE * gdfs, long nsct, void *buf);
long shinobi_req_rd_cpu(struct GDS_FS_HANDLE * gdfs, long nsct, void *buf);
long gdFsReqRd32(struct GDS_FS_HANDLE * gdfs, long nsct, void *buf);
long gdFsReqGdRd(struct GDS_FS_HANDLE * gdfs, long nsct);
long gdFsTrans32(struct GDS_FS_HANDLE * gdfs, long nbytes, void *buf);
long gdFsGetTransStat(struct GDS_FS_HANDLE * gdfs);
long gdFsMovePickup(struct GDS_FS_HANDLE * gdfs);
long gdFsGetStat(struct GDS_FS_HANDLE * gdfs);
long gdFsGetNumRd(struct GDS_FS_HANDLE * gdfs);
long gdFsStopRd(struct GDS_FS_HANDLE * gdfs);
long gdFsGetErrStat(struct GDS_FS_HANDLE * gdfs);
void gdFsEntryRdEndFunc(struct GDS_FS_HANDLE * gdfs, void (*func)(void *), void *obj);
void gdFsEntryTrEndFunc(struct GDS_FS_HANDLE * gdfs, void (*func)(void *), void *obj);
void gdFsEntryErrFunc(struct GDS_FS_HANDLE * gdfs, void (*erfunc)(void *, Sint32), void *obj);

long gdFsWaitCompleteReq(struct GDS_FS_HANDLE * gdfs)
{
    Uint32 start;
    Sint32 trnsed;
    Sint32 stat;
    Uint32 elapsed;
    Uint32 now;
    trnsed = gdfs->trnsed;
    start = syTmrGetCount();
    for (;;) {
        gdfs->wk->liftbl->exec_server();
        stat = gdFsGetStat(gdfs);
        switch (stat) {
        case 0:
            return (-32);
        case 1:
            return 0;
        case 2:
        case 3:
        case 4:
            if (trnsed != gdfs->trnsed) {
                start = syTmrGetCount();
                trnsed = gdfs->trnsed;
            }
            break;
        case 5:
        case 64:
            return gdfs->err;
        default:
            return (-25);
        }
        now = syTmrGetCount();
        elapsed = syTmrDiffCount(start, now);
        if (elapsed > 15625000) {
            return (-21);
        }
    }
}

sa2_GDS_FS_HANDLE_p1 gdFsReopenHn(struct GDS_FS_HANDLE * gdfs, long fid, long fad, long fsize)
{
    if (gdfs == ((void *)0)) {
        return ((void *)0);
    }
    if (gdfs->wk->now_work == gdfs) {
        return ((void *)0);
    }
    gdfs->fid = fid;
    gdfs->fad = fad;
    gdfs->fsize = fsize;
    gdfs->fsctsize = (((gdfs->fsize) + (2048 - 1)) >> 11);
    gdfs->ofs = 0;
    gdfs->trnsed = 0;
    gdfs->rsize = 0;
    gdfs->trsize = 0;
    gdfs->gdchn = 0;
    gdfs->ex_errcode = 0;
    gdfs->act = 0;
    gdfs->trflag = 0;
    gdfs->used = (1);
    gdfs->stat = 0;
    gdfs->err = 0;
    return gdfs;
}

sa2_GDS_FS_DIRREC_TBL_p1 gdFsCreateDirhn(void *dirbuf, long max_dirent)
{
    GDFS_DIRREC dirrec = dirbuf;
    dirrec->dir_num = 0;
    dirrec->max_ent = max_dirent;
    dirrec->dir_fad = 0;
    return dirrec;
}

long gdFsChangeDir(const char *dirname)
{
    return gdFsLoadDir(dirname, ((void *)0));
}

void gdFsClose(struct GDS_FS_HANDLE * gdfs)
{
    if (gdfs == ((void *)0)) {
        return;
    }
    if (gdfs->used == (0)) {
        return;
    }
    if (gdfs->stat == 2 || gdfs->stat == 3 ||
        gdfs->stat == 4) {
        gdFsStopRd(gdfs);
    }
    gdfs->used = (0);
}

/* gdFsGetFileSize */
int gdFsGetFileSize(struct GDS_FS_HANDLE * gdfs, long *fsize)
{
    if (gdfs == ((void *)0)) {
        return (0);
    }
    if (gdfs->used == (0)) {
        return (0);
    }
    *fsize = gdfs->fsize;
    return (1);
}

int gdFsGetFileSctSize(struct GDS_FS_HANDLE * gdfs, long *fsctsize)
{
    if (gdfs == ((void *)0)) {
        return (0);
    }
    if (gdfs->used == (0)) {
        return (0);
    }
    *fsctsize = gdfs->fsctsize;
    return (1);
}

/* gdFsGetFileFad */
int gdFsGetFileFad(struct GDS_FS_HANDLE * gdfs, long *fad)
{
    if (gdfs == ((void *)0)) {
        return (0);
    }
    if (gdfs->used == (0)) {
        return (0);
    }
    *fad = gdfs->fad;
    return (1);
}

long gdFsSeek(struct GDS_FS_HANDLE * gdfs, long sctno, long type)
{
    Sint32 fsctsize;
    Sint32 ofs;
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    fsctsize = gdfs->fsctsize;
    switch (type) {
    case 0:
        ofs = sctno;
        break;
    case 1:
        ofs = gdfs->ofs + sctno;
        break;
    case 2:
        ofs = sctno + fsctsize;
        break;
    default:
        return (-16);
    }
    if (ofs < 0 || ofs > fsctsize) {
        return (-17);
    }
    gdfs->ofs = ofs;
    return 0;
}

/* gdFsTell */
long gdFsTell(struct GDS_FS_HANDLE * gdfs)
{
    if (gdfs == ((void *)0)) {
        return 0;
    }
    if (gdfs->used == (0)) {
        return 0;
    }
    return gdfs->ofs;
}

long gdFsCheckEof(struct GDS_FS_HANDLE * gdfs, int *iseof)
{
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    if (gdfs->ofs >= gdfs->fsctsize) {
        *iseof = (1);
    } else {
        *iseof = (0);
    }
    return 0;
}

/* gdFsSetTmode */
long gdFsSetTmode(struct GDS_FS_HANDLE * gdfs, long tmode)
{
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    gdfs->tmode = tmode;
    return 0;
}

long gdFsRead(struct GDS_FS_HANDLE * gdfs, long nsct, void *buf)
{
    Bool align32;
    Sint32 tries;
    Sint32 result;
    Sint32 delay;
    if (((Uint32)buf & (32 - 1)) == 0) {
        align32 = (1);
    } else {
        align32 = (0);
    }
    for (tries = 0; tries < 20000; tries++) {
        if (align32 == (1)) {
            result = gdFsReqRd32(gdfs, nsct, buf);
        } else {
            result = shinobi_req_rd_cpu(gdfs, nsct, buf);
        }
        if (result != 0) {
            break;
        }
        if (nsct == 0) {
            break;
        }
        if (gdfs->ofs >= gdfs->fsctsize) {
            break;
        }
        for (delay = 50000; delay != 0; delay--) {
        }
    }
    if (tries == 20000) {
        return (-21);
    }
    if (result >= 0) {
        result = gdFsWaitCompleteReq(gdfs);
    }
    return result;
}

long shinobi_req_rd_cpu(struct GDS_FS_HANDLE * gdfs, long nsct, void *buf)
{
    Sint32 fad;
    Sint32 end;
    Sint32 gdchn;
    Sint32 mask;
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    if (gdfs->wk->now_work != ((void *)0)) {
        return 0;
    }
    fad = gdfs->fad + gdfs->ofs;
    end = gdfs->fad + gdfs->fsctsize;
    if (fad >= end) {
        gdfs->trnsed = 0;
        gdfs->stat = 1;
        return 0;
    }
    if (fad + nsct > end) {
        nsct = end - fad;
    }
    if (nsct == 0) {
        gdfs->trnsed = 0;
        gdfs->stat = 1;
        return 0;
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = gdfs->wk->dcf->read(fad, nsct, buf, 0);
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->rsize = nsct;
        gdfs->stat = 2;
        gdfs->trflag = 1;
        gdfs->act = 1;
        gdfs->trnsed = 0;
        gdfs->wk->now_work = gdfs;
        gdfs->wk->dcf->exec_server();
    } else {
        gdfs->stat = 1;
    }
    _builtin_set_imask(mask);
    if (gdchn != 0) {
        return nsct;
    }
    return 0;
}

long gdFsReqRd32(struct GDS_FS_HANDLE * gdfs, long nsct, void *buf)
{
    Sint32 fad;
    Sint32 end;
    Sint32 gdchn;
    Sint32 mask;
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    if (gdfs->wk->now_work != ((void *)0)) {
        return 0;
    }
    if (((Uint32)buf & (32 - 1)) != 0) {
        return (-14);
    }
    fad = gdfs->fad + gdfs->ofs;
    end = gdfs->fad + gdfs->fsctsize;
    if (fad >= end) {
        gdfs->trnsed = 0;
        gdfs->stat = 1;
        return 0;
    }
    if (fad + nsct > end) {
        nsct = end - fad;
    }
    if (nsct == 0) {
        gdfs->trnsed = 0;
        gdfs->stat = 1;
        return nsct;
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = gdfs->wk->dcf->read(fad, nsct, buf, gdfs->tmode);
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->rsize = nsct;
        gdfs->stat = 2;
        gdfs->trflag = 1;
        gdfs->act = 1;
        gdfs->trnsed = 0;
        gdfs->wk->now_work = gdfs;
        gdfs->wk->dcf->exec_server();
    } else {
        gdfs->stat = 1;
    }
    _builtin_set_imask(mask);
    if (gdchn != 0) {
        return nsct;
    }
    return 0;
}

long gdFsReqGdRd(struct GDS_FS_HANDLE * gdfs, long nsct)
{
    Sint32 fad;
    Sint32 end;
    Sint32 gdchn;
    Sint32 mask;
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    if (gdfs->wk->now_work != ((void *)0)) {
        return 0;
    }
    fad = gdfs->fad + gdfs->ofs;
    end = gdfs->fad + gdfs->fsctsize;
    if (fad >= end) {
        gdfs->trnsed = 0;
        gdfs->stat = 1;
        return 0;
    }
    if (fad + nsct > end) {
        nsct = end - fad;
    }
    if (nsct == 0) {
        gdfs->trnsed = 0;
        gdfs->stat = 1;
        return nsct;
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = gdfs->wk->dcf->req_gd_read(fad, nsct);
    if (gdchn != 0) {
        gdfs->wk->now_work = gdfs;
        gdfs->gdchn = gdchn;
        gdfs->rsize = nsct;
        gdfs->stat = 2;
        gdfs->trflag = 1;
        gdfs->act = 4;
        gdfs->trsize = 0;
        gdfs->trnsed = 0;
        gdfs->wk->dcf->exec_server();
    } else {
        gdfs->stat = 1;
    }
    _builtin_set_imask(mask);
    if (gdchn != 0) {
        return nsct;
    }
    return 0;
}

long gdFsTrans32(struct GDS_FS_HANDLE * gdfs, long nbytes, void *buf)
{
    Sint32 result;
    Sint32 mask;
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    if (((Uint32)buf & (32 - 1)) != 0) {
        return (-14);
    }
    if ((nbytes & (32 - 1)) != 0) {
        return (-15);
    }
    if (gdfs->act != 4) {
        return (-20);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    result = gdfs->wk->dcf->trans(gdfs->gdchn, buf, nbytes);
    if (result == 0) {
        gdfs->trflag = 1;
        gdfs->trsize = nbytes;
        gdfs->trnsed = 0;
        gdfs->wk->dcf->exec_server();
        result = 0;
    } else if (result == -1) {
        result = (-24);
    } else {
        result = (-13);
    }
    _builtin_set_imask(mask);
    return result;
}

/* gdFsGetTransStat */
long gdFsGetTransStat(struct GDS_FS_HANDLE * gdfs)
{
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    return gdfs->trflag;
}

long gdFsMovePickup(struct GDS_FS_HANDLE * gdfs)
{
    Sint32 mask;
    Sint32 gdchn;
    Sint32 fad;
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    if (gdfs->wk->now_work != ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    fad = gdfs->fad + gdfs->ofs;
    gdchn = gdfs->wk->dcf->seek(fad);
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->stat = 3;
        gdfs->act = 2;
        gdfs->wk->now_work = gdfs;
        gdfs->wk->dcf->exec_server();
    }
    _builtin_set_imask(mask);
    if (gdchn != 0) {
        gdchn = gdFsWaitCompleteReq(gdfs);
        return gdchn;
    }
    return (-13);
}

long gdFsGetStat(struct GDS_FS_HANDLE * gdfs)
{
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    return gdfs->stat;
}

/* gdFsGetNumRd */
long gdFsGetNumRd(struct GDS_FS_HANDLE * gdfs)
{
    if (gdfs == ((void *)0)) {
        return 0;
    }
    if (gdfs->used == (0)) {
        return 0;
    }
    return gdfs->trnsed;
}

long gdFsStopRd(struct GDS_FS_HANDLE * gdfs)
{
    Sint32 result;
    Sint32 mask;
    Uint32 start;
    Uint32 elapsed;
    if (gdfs == ((void *)0)) {
        return (-10);
    }
    if (gdfs->used == (0)) {
        return (-10);
    }
    if (gdfs->stat != 2 && gdfs->stat != 4) {
        gdfs->stat = 0;
        return 0;
    }
    if (gdfs->wk->now_work != gdfs) {
        return (-13);
    }
    start = syTmrGetCount();
    while (gdfs->gdchn_wait != 1) {
        if (gdfs->stat != 2 && gdfs->stat != 4) {
            gdfs->stat = 0;
            return 0;
        }
        elapsed = syTmrDiffCount(start, syTmrGetCount());
        if (elapsed > 15625000) {
            return (-21);
        }
        gdfs->wk->liftbl->exec_server();
    }
    start = syTmrGetCount();
    do {
        elapsed = syTmrDiffCount(start, syTmrGetCount());
    } while (elapsed < 1563);
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    do {
        if (gdfs->stat != 2 && gdfs->stat != 4) {
            gdfs->stat = 0;
            result = 0;
            break;
        }
        if (gdfs->wk->now_work != gdfs) {
            result = (-13);
            break;
        }
        gdfs->wk->dcf->read_abort(gdfs->gdchn);
        gdfs->act = 3;
        _builtin_set_imask(mask);
        result = gdFsWaitCompleteReq(gdfs);
        return result;
    } while ((0));
    _builtin_set_imask(mask);
    return result;
}

/* gdFsGetErrStat */
long gdFsGetErrStat(struct GDS_FS_HANDLE * gdfs)
{
    if (gdfs == ((void *)0)) {
        return 0;
    }
    if (gdfs->used == (0)) {
        return 0;
    }
    return gdfs->err;
}

void gdFsEntryRdEndFunc(struct GDS_FS_HANDLE * gdfs, void (*func)(void *), void *obj)
{
    Sint32 mask;
    if (gdfs == ((void *)0)) {
        return;
    }
    if (gdfs->used == (0)) {
        return;
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdfs->rdendcb = func;
    gdfs->rdcb_1st = obj;
    _builtin_set_imask(mask);
}

void gdFsEntryTrEndFunc(struct GDS_FS_HANDLE * gdfs, void (*func)(void *), void *obj)
{
    Sint32 mask;
    if (gdfs == ((void *)0)) {
        return;
    }
    if (gdfs->used == (0)) {
        return;
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdfs->trendcb = func;
    gdfs->trcb_1st = obj;
    _builtin_set_imask(mask);
}

void gdFsEntryErrFunc(struct GDS_FS_HANDLE * gdfs, void (*erfunc)(void *, Sint32), void *obj)
{
    Sint32 mask;
    if (gdfs == ((void *)0)) {
        return;
    }
    if (gdfs->used == (0)) {
        return;
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdfs->errcb = erfunc;
    gdfs->errcb_1st = obj;
    _builtin_set_imask(mask);
}
