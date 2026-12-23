/* @unit 8c21ce30-8c21e160 @fill 00 @shc 5.1r08 -noextra */
struct app_root_info {
    char root[12];
    signed char mode;
    signed char track;
    signed char reserved_0e;
};
typedef struct GDS_FS_HANDLE *GDFS;
typedef struct GDS_FS_DIRREC_TBL *GDFS_DIRREC;
typedef struct GDS_FS_WORK GDFS_WORK;
typedef struct GDS_DCF GD_DCF;
typedef struct GDS_FS_LIF GDFS_LIF;
typedef void (*GDFS_FUNC)(void *obj);
typedef void (*GDFS_ERRFUNC)(void *obj, long err);
typedef struct GDS_FS_HANDLE {
    GDFS_WORK *wk;
    long fid;
    long fad;
    long fsize;
    long fsctsize;
    long ofs;
    long trnsed;
    long rsize;
    long trsize;
    GDFS_FUNC rdendcb;
    void *rdcb_1st;
    GDFS_FUNC trendcb;
    void *trcb_1st;
    GDFS_ERRFUNC errcb;
    void *errcb_1st;
    long gdchn;
    volatile long gdchn_wait;
    long ex_errcode;
    short act;
    short trflag;
    short used;
    short tmode;
    short stat;
    short err;
} GDFS_HANDLE;
typedef struct GDS_FS_DIRREC_ENT {
    long fad;
    long fsize;
    unsigned char flag;
    unsigned char sid;
    signed char fname[(30 + 1) + 1];
    signed char pad[2];
} GDFS_DIRREC_ENT;
typedef struct GDS_FS_DIRREC_TBL {
    long dir_num;
    long max_ent;
    long dir_fad;
    long pad;
    GDFS_DIRREC_ENT dirrec_tbl[1];
} GDFS_DIRREC_TBL;
typedef struct GDS_FS_DIRINFO {
    long fad;
    long fsize;
    unsigned char flag;
    unsigned char pad[3];
} GDFS_DIRINFO;
typedef struct GDS_FS_DAINFO {
    long track;
    long min;
    long sec;
    long frame;
    long fad;
} GDFS_DAINFO;
struct GDS_FS_WORK {
    long max_open;
    long pathtbl_fad;
    long pathtbl_size;
    GD_DCF *dcf;
    GDFS_DIRREC curdir;
    GDFS syshdl;
    GDFS hndtbl;
    volatile GDFS now_work;
    volatile long f_svr;
    GDFS_ERRFUNC g_errcb;
    void *g_errcb_1st;
    long gdc_ver;
    long errstat;
    long istray;
    short f_init;
    short daplayed;
    GDFS_LIF *liftbl;
    unsigned long sctbuf[((2048 * 2) + 64) / 4];
    GDFS_HANDLE hndlist[1];
};
long gdFsInit(long max_open, void *gdfs_work, long max_dirent,
                void *dirbuf);
long gdFsInitOvl(long max_open, void *gdfs_work, long max_dirent,
                   void *dirbuf);
GDFS_DIRREC gdFsCreateDirhn(void *dirbuf, long max_dirent);
void gdFsClose(struct GDS_FS_HANDLE *gdfs);
long gdFsRead(struct GDS_FS_HANDLE *gdfs, long nsct, void *buf);
long gdFsWaitCompleteReq(struct GDS_FS_HANDLE *gdfs);
GDFS gdFsReopenHn(struct GDS_FS_HANDLE *gdfs, long fid, long fad, long fsize);
void gdrom_gdc_g1_dma_end(GDFS_FUNC func, void *obj);
struct GDS_DCF {
    long (*init_system)(void);
    long (*read)(long fad, long nsct, void *buf, long tmode);
    long (*req_gd_read)(long fad, long nsct);
    long (*trans)(long gdchn, void *buf, long nbytes);
    long (*get_cmd_stat)(long gdchn, long *info);
    void (*read_abort)(long gdchn);
    long (*seek)(long fad);
    long (*init_drive)(void);
    long (*get_drv_stat)(long *info);
    long (*check_trans)(long gdchn, long *size);
    long (*da_play)(long st_track, long end_track, long reptime);
    long (*da_play_sct)(long st_sct, long end_sct, long reptime);
    long (*da_pause)(void);
    long (*da_release)(long reptime);
    long (*get_toc)(long type, void *buf);
    long (*get_scd)(long type, long size, void *buf);
    long (*exec_server)(void);
    void (*reset)(void);
    long (*get_pos)(long *stat, long *track, long *fad, long *index);
    long (*get_ver)(char *ver);
};
GD_DCF *gdFsGetGdDcf(void);
struct subcode_position {
    unsigned long track;
    unsigned long minute;
    unsigned long second;
    unsigned long frame;
    unsigned long disc_frame;
    unsigned long index;
};
long gdDecSubcode(signed char *subcode, struct subcode_position *position);
struct GDS_FS_LIF {
    void *reserved_00[3];
    long (*init)(long max_open, void *gdfs_work, long max_dirent,
                   void *dirbuf, GDFS_LIF *lif);
    long (*reinit)(void);
    void (*finish)(void);
    long (*set_global_err)(long err);
    long (*read_w)(long fad, long nsct, void *buf);
    long (*load_dir)(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
    long (*load_dir_fast)(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
    long (*set_dir)(struct GDS_FS_DIRREC_TBL *gf_dirrec);
    long (*get_dir_info)(const char *name, GDFS_DIRINFO *dirinfo);
    GDFS (*get_work_hn)(void);
    GDFS (*get_sys_hn)(void);
    GDFS (*create_hn)(struct GDS_FS_HANDLE *gdfs, long fid, long fad, long fsize);
    GDFS (*open)(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
    GDFS (*open_fast)(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
    GDFS (*open_range)(long stsct, long nsct);
    void (*exec_server)(void);
    long (*get_global_err)(void);
    long (*get_toc)(long type, void *buf);
    long (*get_drv_stat)(void);
    long (*req_drv_stat)(void);
    long (*da_play)(long st_track, long end_track, long reptime);
    long (*da_play_sct)(long st_sct, long end_sct, long reptime);
    long (*da_stop)(void);
    long (*da_pause)(void);
    long (*da_release)(long reptime);
    long (*da_get_info)(GDFS_DAINFO *dainfo);
    void (*entry_err_func_all)(GDFS_ERRFUNC erfunc, void *obj);
    long (*is_tray_open)(void);
};
long gdFsReadWG(long fad, long nsct, void *buf);
long gdFsGetLE4(const unsigned char *bytes);
long gdFsGetDirEnt(unsigned char *buf, long fad, struct GDS_FS_DIRREC_TBL *gf_dirrec,
                     long size);
long gdFsSearchName(const char *name, struct GDS_FS_DIRREC_TBL *gf_dirrec, long exact);
long gdFsSearchPath(unsigned char *buf, long fad, long size, const char *path);
long gdFsSearchPath_dds(unsigned char *buf, long fad, long size, const char *path,
                          const char *first_name);
void gdFsMemcpy(const void *src, void *dst, long size);
typedef short SY_CHAIN_EVENT;
typedef unsigned long SYCHAIN;
SYCHAIN syChainAddHandler(SY_CHAIN_EVENT event, void (*usrIsr)(void *),
                          unsigned long priority, void *arg);
void syChainDeleteHandler(SYCHAIN chain);
struct app_root {
    short mode;
    short track;
    long fad;
    char root[12 + 1];
};
long gdFsInitG(long max_open, void *gdfs_work, long max_dirent,
                 void *dirbuf, GDFS_LIF *lif);
long gdFsReinitG(void);
void gdFsFinishG(void);
long gdFsSetGlobalErrG(long err);
long gdFsLoadDirG(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
long gdFsLoadDirFastG(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
long gdFsSetDirG(struct GDS_FS_DIRREC_TBL *gf_dirrec);
long gdFsGetDirInfoG(const char *name, GDFS_DIRINFO *dirinfo);
GDFS gdFsGetWorkHnG(void);
GDFS gdFsGetSysHnG(void);
GDFS gdFsCreateHnG(struct GDS_FS_HANDLE *gdfs, long fid, long fad, long fsize);
GDFS gdFsOpenG(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
GDFS gdFsOpenFastG(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
GDFS gdFsOpenRangeG(long stsct, long nsct);
void gdFsExecServerG(void);
long gdFsGetGlobalErrG(void);
long gdFsGetTocG(long type, void *buf);
long gdFsGetDrvStatG(void);
long gdFsReqDrvStatG(void);
long gdFsDaPlayG(long st_track, long end_track, long reptime);
long gdFsDaPlaySctG(long st_sct, long end_sct, long reptime);
long gdFsDaStopG(void);
long gdFsDaPauseG(void);
long gdFsDaReleaseG(long reptime);
long gdFsDaGetInfoG(GDFS_DAINFO *dainfo);
void gdFsEntryErrFuncAllG(void (*erfunc)(void *, long), void *obj);
long gdFsIsTrayOpenG(void);
long gdFsGetStatG(void);
extern const long gdg_fs_pvd;
extern const long gdg_fs_def_tmode;
extern const unsigned char iso_vd_id[];
extern GDFS_WORK *g_gdfs_work_ptr; /* gdfs_global_work */
extern SYCHAIN gdfs_vblank_chain;
extern SYCHAIN gdfs_cddmae_chain;
extern char gdc_ver_str[32];
extern struct app_root app_root_work;
extern struct app_root *app_root;
extern long da_stat;
extern long da_track;
extern long da_index;
extern long da_mode;
extern long da_first;
extern long da_last;
extern long da_repeats;
extern long da_play_fad;
extern long da_stop_fad;

long gdFsGetLE4(const unsigned char *bytes)
{
    long val;
    val = bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | (bytes[3] << 24);
    return val;
}

long shinobi_gdfs_check_iso_descriptor(const unsigned char *sct)
{
    const unsigned char *id = iso_vd_id;
    const unsigned char *field = sct + 1;
    long i;
    for (i = 0; i < 5; i++) {
        if (*id++ != *field++) {
            return (0);
        }
    }
    return (1);
}

long gdFsSetGlobalErrG(long err)
{
    g_gdfs_work_ptr->errstat = err;
    return (1);
}

long gdFsGetStatG(void)
{
    long info[3];
    struct subcode_position pos;
    long size;
    struct GDS_FS_HANDLE *gdfs;
    long stat;
    long gdchn;
    long result;
    long drvstat;
    long act;
    g_gdfs_work_ptr->f_svr = (1);
    gdfs = g_gdfs_work_ptr->now_work;
    gdchn = gdfs == ((void *)0) ? 0 : gdfs->gdchn;
    stat = g_gdfs_work_ptr->dcf->get_cmd_stat(gdchn, info);
    if (gdfs != ((void *)0)) {
        switch (stat) {
        case 0:
        case 1:
            act = gdfs->act;
            g_gdfs_work_ptr->now_work = ((void *)0);
            gdfs->stat = stat;
            gdfs->gdchn = 0;
            gdfs->act = 0;
            if (stat == 1) {
                if (act == 1) {
                    gdfs->trnsed = info[0];
                    gdfs->ofs += gdfs->rsize;
                    gdfs->trflag = 2;
                    if (gdfs->rdendcb != ((void *)0)) {
                        gdfs->rdendcb(gdfs->rdcb_1st);
                    }
                } else if (act == 3) {
                    gdfs->trflag = 2;
                } else if (act == 4) {
                    gdfs->trnsed = gdfs->trsize;
                    gdfs->ofs += gdfs->rsize;
                    gdfs->trflag = 2;
                } else if (act == 7) {
                    result = gdDecSubcode((signed char *)g_gdfs_work_ptr->sctbuf, &pos);
                    if (result != 0) {
                        gdfs->stat = 5;
                        gdfs->err = (-19);
                        gdfs->ex_errcode = 0;
                        goto error;
                    } else {
                        ((GDFS_DAINFO *)gdfs->fad)->track = pos.track;
                        ((GDFS_DAINFO *)gdfs->fad)->min = pos.minute;
                        ((GDFS_DAINFO *)gdfs->fad)->sec = pos.second;
                        ((GDFS_DAINFO *)gdfs->fad)->frame = pos.frame;
                        ((GDFS_DAINFO *)gdfs->fad)->fad =
                            pos.disc_frame & 0xffffff;
                    }
                } else if (act == 8) {
                    gdchn = g_gdfs_work_ptr->dcf->get_pos(&da_stat, &da_track,
                                                (long *)gdfs->fid, &da_index);
                    if (gdchn != 0) {
                        gdfs->gdchn = gdchn;
                        gdfs->stat = 4;
                        gdfs->act = 6;
                        g_gdfs_work_ptr->now_work = gdfs;
                    } else {
                        gdfs->stat = 5;
                        gdfs->err = (-28);
                        gdfs->ex_errcode = 0;
                        *(long *)gdfs->fid = 0;
                        goto error;
                    }
                }
            }
            break;
        case 65:
            result = g_gdfs_work_ptr->dcf->check_trans(gdfs->gdchn, &size);
            if (result == 0) {
                if (size > 0) {
                    gdfs->trflag = 0;
                } else {
                    gdfs->trflag = 2;
                }
                gdfs->trnsed = gdfs->trsize;
            } else if (result == 1) {
                gdfs->trnsed = size;
            }
            break;
        case 4:
            gdfs->gdchn_wait = info[2];
            if (gdfs->act == 1) {
                gdfs->trnsed = info[0];
            }
            break;
        case 67:
            break;
        case 5:
        case 64:
            gdfs->stat = stat;
            gdfs->err = info[0];
            gdfs->ex_errcode = info[1];
            gdfs->gdchn = 0;
            g_gdfs_work_ptr->now_work = ((void *)0);
            if (gdfs->err == (-29)) {
                if (gdfs->ex_errcode == 0x3a) {
                    drvstat = gdFsGetDrvStatG();
                    if (drvstat == 0x06 ||
                        drvstat == 0x00) {
                        gdfs->err = (-23);
                    }
                } else if (gdfs->ex_errcode == 0x104) {
                    gdfs->err = (-37);
                }
            }
        error:
            if (gdfs->err == (-23) ||
                gdfs->err == (-33)) {
                g_gdfs_work_ptr->istray = (1);
            }
            if (g_gdfs_work_ptr->g_errcb != ((void *)0)) {
                g_gdfs_work_ptr->g_errcb(g_gdfs_work_ptr->g_errcb_1st, gdfs->err);
            }
            if (gdfs->errcb != ((void *)0)) {
                gdfs->errcb(gdfs->errcb_1st, gdfs->err);
            }
            break;
        default:
            gdfs->stat = (unsigned char)stat;
            gdfs->gdchn = 0;
            g_gdfs_work_ptr->now_work = ((void *)0);
            break;
        }
    }
    g_gdfs_work_ptr->f_svr = (0);
    return stat;
}

long gdFsReadWG(long fad, long nsct, void *buf)
{
    struct GDS_FS_HANDLE *gdfs;
    long result;
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, fad, nsct * 2048);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    result = gdFsRead(gdfs, nsct, buf);
    return result;
}

void shinobi_gdfs_dma_end_handler(void *work)
{
    struct GDS_FS_HANDLE *gdfs = ((GDFS_WORK *)work)->now_work;
    GDFS_FUNC func = ((void *)0);
    void *arg = ((void *)0);
    if (gdfs != ((void *)0) && gdfs->trendcb != ((void *)0)) {
        func = gdfs->trendcb;
        arg = gdfs->trcb_1st;
    }
    gdrom_gdc_g1_dma_end(func, arg);
}

void shinobi_gdfs_vblank_handler(void *work)
{
    if (((GDFS_WORK *)work)->f_svr != (1)) {
        gdFsExecServerG();
    }
}

void shinobi_gdfs_fix_root_parent(struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    GDFS_DIRREC_ENT *ent;
    if (gf_dirrec != ((void *)0) && gf_dirrec->dir_num >= 2) {
        ent = gf_dirrec->dirrec_tbl;
        ent[1].fad = ent[0].fad;
    }
}

long shinobi_gdfs_mount(void)
{
    long mask;
    long err;
    do {
        long result;
        mask = _builtin_get_imask();
        _builtin_set_imask(15);
        if (gdfs_vblank_chain == 0) {
            gdfs_vblank_chain =
                syChainAddHandler(0x0900,
                                  shinobi_gdfs_vblank_handler, 80, g_gdfs_work_ptr);
        }
        if (gdfs_cddmae_chain == 0) {
            gdfs_cddmae_chain =
                syChainAddHandler(0x0a40,
                                  shinobi_gdfs_dma_end_handler, 16, g_gdfs_work_ptr);
        }
        {
            long gdchn;
            long info[2];
            struct GDS_FS_HANDLE *gdfs;
            gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
            if (gdfs == ((void *)0)) {
                err = (-2);
                break;
            }
            gdchn = g_gdfs_work_ptr->dcf->init_drive();
            if (gdchn == 0) {
                err = (-2);
                break;
            }
            gdfs->gdchn = gdchn;
            gdfs->stat = 4;
            gdfs->wk->now_work = gdfs;
            result = gdFsWaitCompleteReq(gdfs);
            if (g_gdfs_work_ptr->dcf->get_drv_stat(info) == (0)) {
                err = (-2);
                break;
            }
            if (result != 0) {
                if (result == (-29) && *info == 0x06) {
                    err = (-23);
                } else {
                    err = result;
                }
                break;
            }
            if (info[1] != 0x80) {
                err = (-5);
                break;
            }
        }
        {
            long gdchn;
            struct GDS_FS_HANDLE *gdfs;
            gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
            if (gdfs == ((void *)0)) {
                err = (-2);
                break;
            }
            g_gdfs_work_ptr->gdc_ver = 0;
            gdchn = g_gdfs_work_ptr->dcf->get_ver(gdc_ver_str);
            if (gdchn != 0) {
                gdfs->gdchn = gdchn;
                gdfs->stat = 4;
                gdfs->wk->now_work = gdfs;
                result = gdFsWaitCompleteReq(gdfs);
                if (result == 0) {
                    g_gdfs_work_ptr->gdc_ver |= (gdc_ver_str[12] - '0')
                                      << 16;
                    g_gdfs_work_ptr->gdc_ver |= (gdc_ver_str[14] - '0')
                                      << 8;
                    g_gdfs_work_ptr->gdc_ver |= gdc_ver_str[15] - '0';
                }
            }
        }
        result = gdFsReadWG(gdg_fs_pvd, 1, g_gdfs_work_ptr->sctbuf);
        if (result != 0) {
            err = (-4);
            break;
        }
        if (!shinobi_gdfs_check_iso_descriptor((unsigned char *)g_gdfs_work_ptr->sctbuf)) {
            err = (-5);
            break;
        }
        g_gdfs_work_ptr->pathtbl_fad =
            gdFsGetLE4((unsigned char *)g_gdfs_work_ptr->sctbuf + 0x8c);
        g_gdfs_work_ptr->pathtbl_fad += 150;
        g_gdfs_work_ptr->pathtbl_size =
            gdFsGetLE4((unsigned char *)g_gdfs_work_ptr->sctbuf + 0x84);
        app_root = &app_root_work;
        app_root->mode = ((struct app_root_info *)0x8c0080f0)->mode;
        if (app_root->mode == 1) {
            long i;
            char *from;
            char *to;
            app_root->track = ((struct app_root_info *)0x8c0080f0)->track;
            app_root->fad = 0;
            to = app_root->root;
            from = ((struct app_root_info *)0x8c0080f0)->root;
            for (i = 0; i < 12; i++) {
                if (*from == ' ') {
                    break;
                }
                *to++ = *from++;
            }
            *to = '\0';
        }
        {
            long fad;
            long size;
            fad = gdFsGetLE4((unsigned char *)g_gdfs_work_ptr->sctbuf + 0x9e);
            fad += 150;
            size = gdFsGetLE4((unsigned char *)g_gdfs_work_ptr->sctbuf + 0xa6);
            g_gdfs_work_ptr->curdir->dir_fad = 0;
            result =
                gdFsGetDirEnt((unsigned char *)g_gdfs_work_ptr->sctbuf, fad, g_gdfs_work_ptr->curdir, size);
            if (result == (-12)) {
                err = result;
                break;
            } else if (result != 0) {
                err = (-4);
                break;
            }
        }
        if (g_gdfs_work_ptr->curdir->dir_num == 0) {
            err = (-5);
            break;
        }
        if (app_root->mode == 1) {
            GDFS_DIRINFO dirinfo;
            long fad;
            if (gdFsGetDirInfoG(app_root->root, &dirinfo) != 0) {
                err = (-4);
                break;
            }
            fad = app_root->fad = dirinfo.fad;
            result =
                gdFsGetDirEnt((unsigned char *)g_gdfs_work_ptr->sctbuf, fad, g_gdfs_work_ptr->curdir, 1);
            if (result == (-12)) {
                err = result;
                break;
            } else if (result != 0) {
                err = (-4);
                break;
            }
            if (g_gdfs_work_ptr->curdir->dir_num == 0) {
                err = (-5);
                break;
            }
            shinobi_gdfs_fix_root_parent(g_gdfs_work_ptr->curdir);
        }
        g_gdfs_work_ptr->f_init = (1);
        err = 0;
    } while ((0));
    _builtin_set_imask(mask);
    return err;
}

/* gdFsInit */
long gdFsInit(long max_open, void *gdfs_work, long max_dirent,
                void *dirbuf)
{
    return gdFsInitOvl(max_open, gdfs_work, max_dirent, dirbuf);
}

long gdFsInitG(long max_open, void *gdfs_work, long max_dirent,
                 void *dirbuf, GDFS_LIF *lif)
{
    GD_DCF *dcf;
    long mask;
    struct GDS_FS_HANDLE *gdfs;
    long i;
    if (g_gdfs_work_ptr != ((void *)0) && g_gdfs_work_ptr->f_init == (1)) {
        return 0;
    }
    if (((unsigned long)gdfs_work & (32 - 1)) != 0) {
        return (-14);
    }
    dcf = gdFsGetGdDcf();
    dcf->init_system();
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    g_gdfs_work_ptr = gdfs_work;
    g_gdfs_work_ptr->f_init = (0);
    g_gdfs_work_ptr->f_svr = (0);
    g_gdfs_work_ptr->max_open = max_open;
    g_gdfs_work_ptr->curdir = gdFsCreateDirhn(dirbuf, max_dirent);
    g_gdfs_work_ptr->dcf = dcf;
    g_gdfs_work_ptr->now_work = ((void *)0);
    g_gdfs_work_ptr->daplayed = (0);
    g_gdfs_work_ptr->g_errcb = ((void *)0);
    g_gdfs_work_ptr->istray = (0);
    g_gdfs_work_ptr->liftbl = lif;
    for (i = 0, gdfs = g_gdfs_work_ptr->hndlist; i < g_gdfs_work_ptr->max_open + 1; i++, gdfs++) {
        gdfs->used = (0);
        gdfs->wk = g_gdfs_work_ptr;
    }
    g_gdfs_work_ptr->syshdl = &g_gdfs_work_ptr->hndlist[0];
    g_gdfs_work_ptr->hndtbl = &g_gdfs_work_ptr->hndlist[1];
    gdFsCreateHnG(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    _builtin_set_imask(mask);
    return shinobi_gdfs_mount();
}

long gdFsReinitG(void)
{
    long mask;
    struct GDS_FS_HANDLE *gdfs;
    long i;
    if (g_gdfs_work_ptr == ((void *)0)) {
        return (-1);
    }
    for (i = 0, gdfs = g_gdfs_work_ptr->hndlist; i < g_gdfs_work_ptr->max_open + 1; gdfs++, i++) {
        gdFsClose(gdfs);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    g_gdfs_work_ptr->dcf->init_system();
    g_gdfs_work_ptr->f_init = (0);
    g_gdfs_work_ptr->f_svr = (0);
    g_gdfs_work_ptr->now_work = ((void *)0);
    g_gdfs_work_ptr->daplayed = (0);
    for (i = 0, gdfs = g_gdfs_work_ptr->hndlist; i < g_gdfs_work_ptr->max_open + 1; i++, gdfs++) {
        gdfs->used = (0);
        gdfs->wk = g_gdfs_work_ptr;
    }
    g_gdfs_work_ptr->syshdl = &g_gdfs_work_ptr->hndlist[0];
    g_gdfs_work_ptr->hndtbl = &g_gdfs_work_ptr->hndlist[1];
    gdFsCreateHnG(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    _builtin_set_imask(mask);
    return shinobi_gdfs_mount();
}

void gdFsFinishG(void)
{
    struct GDS_FS_HANDLE *gdfs;
    long i;
    if (gdfs_vblank_chain != 0) {
        syChainDeleteHandler(gdfs_vblank_chain);
    }
    if (gdfs_cddmae_chain != 0) {
        syChainDeleteHandler(gdfs_cddmae_chain);
    }
    gdfs_vblank_chain = 0;
    gdfs_cddmae_chain = 0;
    for (i = 0, gdfs = g_gdfs_work_ptr->hndlist; i < g_gdfs_work_ptr->max_open + 1; gdfs++, i++) {
        gdFsClose(gdfs);
    }
    g_gdfs_work_ptr = ((void *)0);
}

long gdFsLoadDirG(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    GDFS_DIRREC_ENT *ent;
    struct app_root *app;
    long fad;
    long size;
    long sector;
    long no;
    long result;
    if (gf_dirrec == ((void *)0)) {
        gf_dirrec = g_gdfs_work_ptr->curdir;
    }
    app = app_root;
    if (*dirname == '/' || *dirname == '\\') {
        if (app->mode == 1) {
            sector = gdFsSearchPath_dds((unsigned char *)g_gdfs_work_ptr->sctbuf + 64,
                                        g_gdfs_work_ptr->pathtbl_fad, g_gdfs_work_ptr->pathtbl_size,
                                        dirname, app->root);
        } else {
            sector = gdFsSearchPath((unsigned char *)g_gdfs_work_ptr->sctbuf + 64,
                                    g_gdfs_work_ptr->pathtbl_fad, g_gdfs_work_ptr->pathtbl_size,
                                    dirname);
        }
        if (sector == 0) {
            return (-8);
        }
        fad = sector + 150;
        size = 2048;
    } else {
        no = gdFsSearchName(dirname, g_gdfs_work_ptr->curdir, (0));
        if (no == 0) {
            return (-8);
        }
        ent = g_gdfs_work_ptr->curdir->dirrec_tbl;
        ent += no - 1;
        if ((ent->flag & 0x02) == 0) {
            return (-11);
        }
        fad = ent->fad + 150;
        size = ent->fsize;
    }
    result = gdFsGetDirEnt((unsigned char *)g_gdfs_work_ptr->sctbuf, fad, gf_dirrec, size);
    if (app_root->mode == 1 && app_root->fad == fad &&
        (result == 0 || result == (-12))) {
        shinobi_gdfs_fix_root_parent(gf_dirrec);
    }
    return result;
}

/* gdFsLoadDirFastG */
long gdFsLoadDirFastG(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    return gdFsLoadDirG(dirname, gf_dirrec);
}

long gdFsSetDirG(struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    GDFS_DIRREC curdir = g_gdfs_work_ptr->curdir;
    long max_ent = curdir->max_ent;
    long dir_num = gf_dirrec->dir_num;
    long num;
    long i;
    GDFS_DIRREC_ENT *src;
    GDFS_DIRREC_ENT *dst;
    num = max_ent > dir_num ? dir_num : max_ent;
    curdir->dir_fad = gf_dirrec->dir_fad;
    for (i = 0, src = gf_dirrec->dirrec_tbl, dst = curdir->dirrec_tbl; i < num;
         i++) {
        gdFsMemcpy(src++, dst++, sizeof(GDFS_DIRREC_ENT));
    }
    curdir->dir_num = i;
    if (max_ent < dir_num) {
        return (-12);
    }
    return 0;
}

long gdFsGetDirInfoG(const char *name, GDFS_DIRINFO *dirinfo)
{
    GDFS_DIRREC_ENT *ent;
    long no;
    no = gdFsSearchName(name, g_gdfs_work_ptr->curdir, (0));
    if (no == 0) {
        return (-8);
    }
    ent = g_gdfs_work_ptr->curdir->dirrec_tbl;
    ent += no - 1;
    dirinfo->fad = ent->fad + 150;
    dirinfo->fsize = ent->fsize;
    dirinfo->flag = ent->flag;
    return 0;
}

GDFS gdFsCreateHnG(struct GDS_FS_HANDLE *gdfs, long fid, long fad, long fsize)
{
    if (gdfs->used != (0)) {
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
    gdfs->rdendcb = ((void *)0);
    gdfs->trendcb = ((void *)0);
    gdfs->errcb = ((void *)0);
    gdfs->gdchn = 0;
    gdfs->gdchn_wait = 0;
    gdfs->ex_errcode = 0;
    gdfs->act = 0;
    gdfs->trflag = 0;
    gdfs->used = (1);
    gdfs->tmode = gdg_fs_def_tmode;
    gdfs->stat = 0;
    gdfs->err = 0;
    return gdfs;
}

GDFS gdFsOpenG(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    struct GDS_FS_HANDLE *gdfs;
    GDFS_DIRREC_ENT *ent;
    long no;
    long i;
    if (gf_dirrec == ((void *)0)) {
        gf_dirrec = g_gdfs_work_ptr->curdir;
    }
    no = gdFsSearchName(fname, gf_dirrec, (0));
    if (no == 0) {
        gdFsSetGlobalErrG((-8));
        return ((void *)0);
    }
    for (i = 0, gdfs = g_gdfs_work_ptr->hndtbl; i < g_gdfs_work_ptr->max_open; i++, gdfs++) {
        if (gdfs->used == (0)) {
            ent = &gf_dirrec->dirrec_tbl[no - 1];
            gdFsCreateHnG(gdfs, no, ent->fad + 150, ent->fsize);
            gdFsSetGlobalErrG(0);
            return gdfs;
        }
    }
    gdFsSetGlobalErrG((-9));
    return ((void *)0);
}

/* gdFsOpenFastG */
GDFS gdFsOpenFastG(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    return gdFsOpenG(fname, gf_dirrec);
}

GDFS gdFsOpenRangeG(long stsct, long nsct)
{
    struct GDS_FS_HANDLE *gdfs;
    long i;
    if (stsct < 45150) {
        gdFsSetGlobalErrG((-32));
        return ((void *)0);
    }
    for (i = 0, gdfs = g_gdfs_work_ptr->hndtbl; i < g_gdfs_work_ptr->max_open; i++, gdfs++) {
        if (gdfs->used == (0)) {
            gdFsCreateHnG(gdfs, 0, stsct, nsct * 2048);
            gdFsSetGlobalErrG(0);
            return gdfs;
        }
    }
    gdFsSetGlobalErrG((-9));
    return ((void *)0);
}

void gdFsExecServerG(void)
{
    g_gdfs_work_ptr->dcf->exec_server();
    if (g_gdfs_work_ptr->now_work != ((void *)0)) {
        gdFsGetStatG();
    }
}

/* gdFsGetGlobalErrG */
long gdFsGetGlobalErrG(void)
{
    return g_gdfs_work_ptr->errstat;
}

/* gdFsGetWorkHnG */
GDFS gdFsGetWorkHnG(void)
{
    return g_gdfs_work_ptr->now_work;
}

/* gdFsGetSysHnG */
GDFS gdFsGetSysHnG(void)
{
    return g_gdfs_work_ptr->syshdl;
}

long gdFsGetTocG(long type, void *buf)
{
    struct GDS_FS_HANDLE *gdfs;
    long mask;
    long gdchn;
    long result;
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = g_gdfs_work_ptr->dcf->get_toc(type, buf);
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->stat = 4;
        gdfs->wk->now_work = gdfs;
    }
    _builtin_set_imask(mask);
    if (gdchn == 0) {
        result = (-13);
    } else {
        result = gdFsWaitCompleteReq(gdfs);
    }
    return result;
}

long gdFsGetDrvStatG(void)
{
    long info[2];
    long reported;
    reported = g_gdfs_work_ptr->dcf->get_drv_stat(info);
    if (reported == (0)) {
        return (-1);
    }
    return info[0];
}

long gdFsReqDrvStatG(void)
{
    struct GDS_FS_HANDLE *gdfs;
    long mask;
    long gdchn;
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = g_gdfs_work_ptr->dcf->get_scd(1, 14, g_gdfs_work_ptr->sctbuf);
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->stat = 4;
        gdfs->act = 10;
        gdfs->wk->now_work = gdfs;
        g_gdfs_work_ptr->dcf->exec_server();
    }
    _builtin_set_imask(mask);
    if (gdchn == 0) {
        return (-13);
    }
    return 0;
}

void gdFsEntryErrFuncAllG(void (*erfunc)(void *, long), void *obj)
{
    long mask;
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    g_gdfs_work_ptr->g_errcb = erfunc;
    g_gdfs_work_ptr->g_errcb_1st = obj;
    _builtin_set_imask(mask);
}

long gdFsDaPlayG(long st_track, long end_track, long reptime)
{
    struct GDS_FS_HANDLE *gdfs;
    long mask;
    long gdchn;
    if (app_root->mode == 1) {
        st_track += app_root->track - 4;
        end_track += app_root->track - 4;
    }
    if (st_track < 3) {
        return (-13);
    }
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = g_gdfs_work_ptr->dcf->da_play(st_track, end_track, reptime);
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->stat = 4;
        if (g_gdfs_work_ptr->gdc_ver >= 0x10001) {
            g_gdfs_work_ptr->daplayed = (1);
            da_mode = 1;
            da_first = st_track;
            da_last = end_track;
            da_repeats = reptime;
            gdfs->fid = (long)&da_play_fad;
            gdfs->act = 8;
        } else {
            gdfs->act = 6;
        }
        gdfs->wk->now_work = gdfs;
        g_gdfs_work_ptr->dcf->exec_server();
    }
    _builtin_set_imask(mask);
    if (gdchn == 0) {
        return (-13);
    }
    return 0;
}

long gdFsDaPlaySctG(long st_sct, long end_sct, long reptime)
{
    struct GDS_FS_HANDLE *gdfs;
    long mask;
    long gdchn;
    if (st_sct < 45150) {
        return (-13);
    }
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = g_gdfs_work_ptr->dcf->da_play_sct(st_sct, end_sct, reptime);
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->stat = 4;
        if (g_gdfs_work_ptr->gdc_ver >= 0x10001) {
            g_gdfs_work_ptr->daplayed = (1);
            da_mode = 2;
            da_first = st_sct;
            da_last = end_sct;
            da_repeats = reptime;
            gdfs->fid = (long)&da_play_fad;
            gdfs->act = 8;
        } else {
            gdfs->act = 6;
        }
        gdfs->wk->now_work = gdfs;
        g_gdfs_work_ptr->dcf->exec_server();
    }
    _builtin_set_imask(mask);
    if (gdchn == 0) {
        return (-13);
    }
    return 0;
}

long gdFsDaStopG(void)
{
    struct GDS_FS_HANDLE *gdfs;
    long mask;
    long gdchn;
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = g_gdfs_work_ptr->dcf->da_pause();
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->stat = 4;
        if (g_gdfs_work_ptr->daplayed && g_gdfs_work_ptr->gdc_ver >= 0x10001) {
            gdfs->fid = (long)&da_stop_fad;
            gdfs->act = 8;
        } else {
            gdfs->act = 6;
        }
        gdfs->wk->now_work = gdfs;
        g_gdfs_work_ptr->dcf->exec_server();
    }
    _builtin_set_imask(mask);
    if (gdchn == 0) {
        return (-13);
    }
    return 0;
}

long gdFsDaPauseG(void)
{
    struct GDS_FS_HANDLE *gdfs;
    long mask;
    long gdchn;
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = g_gdfs_work_ptr->dcf->da_pause();
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->stat = 4;
        if (g_gdfs_work_ptr->daplayed && g_gdfs_work_ptr->gdc_ver >= 0x10001) {
            gdfs->fid = (long)&da_stop_fad;
            gdfs->act = 8;
        } else {
            gdfs->act = 6;
        }
        gdfs->wk->now_work = gdfs;
        g_gdfs_work_ptr->dcf->exec_server();
    }
    _builtin_set_imask(mask);
    if (gdchn == 0) {
        return (-13);
    }
    return 0;
}

long gdFsDaReleaseG(long reptime)
{
    struct GDS_FS_HANDLE *gdfs;
    long mask;
    long gdchn;
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    if (g_gdfs_work_ptr->daplayed && da_play_fad != da_stop_fad) {
        g_gdfs_work_ptr->daplayed = (0);
    }
    if (g_gdfs_work_ptr->daplayed && g_gdfs_work_ptr->gdc_ver >= 0x10001) {
        if (da_mode == 1) {
            gdchn = g_gdfs_work_ptr->dcf->da_play(da_first, da_last, da_repeats);
        } else {
            gdchn = g_gdfs_work_ptr->dcf->da_play_sct(da_first, da_last, da_repeats);
        }
        if (gdchn != 0) {
            gdfs->gdchn = gdchn;
            gdfs->stat = 4;
            gdfs->fid = (long)&da_play_fad;
            gdfs->act = 8;
            gdfs->wk->now_work = gdfs;
            g_gdfs_work_ptr->dcf->exec_server();
        }
    } else {
        gdchn = g_gdfs_work_ptr->dcf->da_release(reptime);
        if (gdchn != 0) {
            gdfs->gdchn = gdchn;
            gdfs->stat = 4;
            gdfs->act = 6;
            gdfs->wk->now_work = gdfs;
            g_gdfs_work_ptr->dcf->exec_server();
        }
    }
    _builtin_set_imask(mask);
    if (gdchn == 0) {
        return (-13);
    }
    return 0;
}

long gdFsDaGetInfoG(GDFS_DAINFO *dainfo)
{
    struct GDS_FS_HANDLE *gdfs;
    long mask;
    long gdchn;
    gdfs = gdFsReopenHn(g_gdfs_work_ptr->syshdl, 0, 0, 0);
    if (gdfs == ((void *)0)) {
        return (-13);
    }
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    gdchn = g_gdfs_work_ptr->dcf->get_scd(0, 100, g_gdfs_work_ptr->sctbuf);
    if (gdchn != 0) {
        gdfs->gdchn = gdchn;
        gdfs->stat = 4;
        gdfs->act = 7;
        gdfs->fad = (long)dainfo;
        gdfs->wk->now_work = gdfs;
        g_gdfs_work_ptr->dcf->exec_server();
    }
    _builtin_set_imask(mask);
    if (gdchn == 0) {
        return (-13);
    }
    return 0;
}

long gdFsIsTrayOpenG(void)
{
    long stat;
    if (g_gdfs_work_ptr->istray == (1)) {
        return (1);
    }
    stat = gdFsGetDrvStatG();
    if (stat == 0x06) {
        g_gdfs_work_ptr->istray = (1);
        return (1);
    }
    if (stat == 0x00) {
        gdFsReqDrvStatG();
    }
    return (0);
}
