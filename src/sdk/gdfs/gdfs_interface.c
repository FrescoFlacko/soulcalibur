/* @unit 8c21ea44-8c21ece4 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned char Uint8;
typedef signed char Sint8;
typedef short Sint16;
typedef unsigned int Uint32;
typedef long Bool;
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
    Sint16 act;
    Sint16 trflag;
    Sint16 used;
    Sint16 tmode;
    Sint16 stat;
    Sint16 err;
} GDFS_HANDLE;
typedef struct GDS_FS_DIRREC_ENT {
    long fad;
    long fsize;
    Uint8 flag;
    Uint8 sid;
    Sint8 fname[(30 + 1) + 1];
    Sint8 pad[2];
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
    Uint8 flag;
    Uint8 pad[3];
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
    Sint16 f_init;
    Sint16 daplayed;
    GDFS_LIF *liftbl;
    Uint32 sctbuf[((2048 * 2) + 64) / 4];
    GDFS_HANDLE hndlist[1];
};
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
    Bool (*is_tray_open)(void);
};
extern GDFS_LIF *gdfs_lif;
#define NULL ((void *)0)
#define FALSE (0)
#define GDD_ERR_INIT (-1)
/* the file system's public calls, each passed on to its function in the
 * interface */

/* the member exports these functions, though no header of the SDK declares
 * them. without an interface each does nothing, and returns null for a
 * handle and 0 otherwise */
/* NOLINTBEGIN(misc-use-internal-linkage) */
/* read nsct sectors from frame address fad into buf through the system
 * handle, and wait for them. it returns GDD_ERR_BUSY while the system
 * handle's request runs, and gdFsRead's result otherwise */
long gdFsReadW(long fad, long nsct, void *buf);
/* gdFsSetGlobalErr sets the library's global error, a GDD_ERR_ code, and
 * returns TRUE. gdFsGetGlobalErr returns the global error */
long gdFsSetGlobalErr(long err);
long gdFsGetGlobalErr(void);
/* open the closed handle gdfs on fsize bytes from frame address fad, with fid
 * its entry number. it returns gdfs, or null for an open gdfs. the handle
 * gets no callbacks, and gdg_fs_def_tmode's transfer mode */
GDFS gdFsCreateHn(struct GDS_FS_HANDLE *gdfs, long fid, long fad, long fsize);
/* gdFsLoadDirFast does what gdFsLoadDir does, and gdFsOpenFast what gdFsOpen
 * does */
long gdFsLoadDirFast(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
GDFS gdFsOpenFast(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec);
/* NOLINTEND(misc-use-internal-linkage) */

/* the interface the calls are made through, or null before gdFsInitOvl and
 * after gdFsFinish */
extern const GDFS_LIF gdg_fs_lif_tbl;

/* gdFsReadW */
long gdFsReadW(long fad, long nsct, void *buf)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->read_w(fad, nsct, buf);
    }
    return 0;
}

/* gdFsSetGlobalErr */
long gdFsSetGlobalErr(long err)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->set_global_err(err);
    }
    return 0;
}

/* gdFsGetGlobalErr */
long gdFsGetGlobalErr(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->get_global_err();
    }
    return 0;
}

long gdFsInitOvl(long max_open, void *gdfs_work, long max_dirent,
                   void *dirbuf)
{
    long ret;

    gdfs_lif = (GDFS_LIF *)&gdg_fs_lif_tbl;

    ret = gdfs_lif->init(max_open, gdfs_work, max_dirent, dirbuf, gdfs_lif);
    return ret;
}

/* gdFsReinit */
long gdFsReinit(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->reinit();
    }
    return GDD_ERR_INIT;
}

void gdFsFinish(void)
{
    if (gdfs_lif != NULL) {
        gdfs_lif->finish();
        gdfs_lif = NULL;
    }
}

/* gdFsCreateHn */
GDFS gdFsCreateHn(struct GDS_FS_HANDLE *gdfs, long fid, long fad, long fsize)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->create_hn(gdfs, fid, fad, fsize);
    }
    return NULL;
}

long gdFsLoadDir(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->load_dir(dirname, gf_dirrec);
    }
    return 0;
}

/* gdFsLoadDirFast */
long gdFsLoadDirFast(const char *dirname, struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->load_dir_fast(dirname, gf_dirrec);
    }
    return 0;
}

/* gdFsSetDir */
long gdFsSetDir(struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->set_dir(gf_dirrec);
    }
    return 0;
}

/* gdFsGetDirInfo */
long gdFsGetDirInfo(const char *name, GDFS_DIRINFO *dirinfo)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->get_dir_info(name, dirinfo);
    }
    return 0;
}

GDFS gdFsOpen(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->open(fname, gf_dirrec);
    }
    return NULL;
}

/* gdFsOpenFast */
GDFS gdFsOpenFast(const char *fname, struct GDS_FS_DIRREC_TBL *gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->open_fast(fname, gf_dirrec);
    }
    return NULL;
}

/* gdFsOpenRange */
GDFS gdFsOpenRange(long stsct, long nsct)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->open_range(stsct, nsct);
    }
    return NULL;
}

/* gdFsGetWorkHn */
GDFS gdFsGetWorkHn(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->get_work_hn();
    }
    return NULL;
}

/* gdFsGetSysHn */
GDFS gdFsGetSysHn(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->get_sys_hn();
    }
    return NULL;
}

/* gdFsExecServer */
void gdFsExecServer(void)
{
    if (gdfs_lif != NULL) {
        gdfs_lif->exec_server();
    }
}

/* gdFsEntryErrFuncAll */
void gdFsEntryErrFuncAll(void (*erfunc)(void *, long), void *obj)
{
    if (gdfs_lif != NULL) {
        gdfs_lif->entry_err_func_all(erfunc, obj);
    }
}

/* gdFsGetToc */
long gdFsGetToc(long type, void *buf)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->get_toc(type, buf);
    }
    return 0;
}

/* gdFsGetDrvStat */
long gdFsGetDrvStat(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->get_drv_stat();
    }
    return 0;
}

/* gdFsReqDrvStat */
long gdFsReqDrvStat(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->req_drv_stat();
    }
    return 0;
}

/* shinobi_gd_fs_da_play */
long gdFsDaPlay(long st_track, long end_track, long reptime)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->da_play(st_track, end_track, reptime);
    }
    return 0;
}

/* shinobi_gd_fs_da_play_sectors */
long gdFsDaPlaySct(long st_sct, long end_sct, long reptime)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->da_play_sct(st_sct, end_sct, reptime);
    }
    return 0;
}

/* shinobi_gd_fs_da_stop */
long gdFsDaStop(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->da_stop();
    }
    return 0;
}

/* shinobi_gd_fs_da_pause */
long gdFsDaPause(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->da_pause();
    }
    return 0;
}

/* shinobi_gd_fs_da_release */
long gdFsDaRelease(long reptime)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->da_release(reptime);
    }
    return 0;
}

/* shinobi_gd_fs_da_get_info */
long gdFsDaGetInfo(GDFS_DAINFO *dainfo)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->da_get_info(dainfo);
    }
    return 0;
}

/* shinobi_gd_fs_is_tray_open */
Bool gdFsIsTrayOpen(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->is_tray_open();
    }
    return FALSE;
}
