/* @unit 8c0c0400-8c0c0840 -round=zero -speed */
/* Backup-unit saves: building the file image, and saving and loading it on a drive. */

typedef struct {
    char pad_00[12];
} RtcDate;

typedef struct {
    int status;
    int last_result;
    unsigned char disk_info[56];
    int *done;
} VmuState;

typedef struct {
    volatile int *done;
    int unk_04[16];
} SaveDrive;

typedef struct {
    char title[18];
    char comment[34];
    char game[16];
    void *palette;
    void *icon;
    short icon_count;
    short icon_speed;
    int visual_data;
    short visual_type;
    void *data;
    int size;
} FileImage;

typedef struct {
    char *name;
    char *title;
    char *comment;
    void *palette;
    void *icon;
    int icon_count;
    int icon_speed;
    int unk_1C;
} SaveKind;

extern char *g_vmu_drive_numbers[];
extern SaveDrive g_vmu_drives[];
extern VmuState g_vmu_state[];
extern SaveKind g_save_file_kinds[];
extern char g_vmu_backup_game_name[], g_vmu_save_icon_palette[], g_vmu_save_icon[];
extern int g_vmu_init_done;
extern int g_character_stats;
extern void syRtcGetDate(RtcDate *date);
extern int buSaveFile(char *drive, char *name, void *buf, int blocks, RtcDate *date, unsigned int flag);
extern int buLoadFile(char *drive, char *name, void *buf, int blocks);
extern int buGetLastError(int drive);
extern int buMakeBackupFileImage(void *buf, FileImage *image);
extern int buAnalyzeBackupFileImage(FileImage *image);
extern int buIsExistFile(int drive, char *name);
extern int buGetDiskInfo(int drive, void *info);
extern void buSetCompleteCallback(void (*func)());
extern void buSetProgressCallback(void (*func)());
extern void strcpy(char *dst, char *src);
extern void mem_copy_aligned(void *dst, void *src, int n);
extern void stats_build_use_rates(void);
extern void *memset(void *s, int c, unsigned int n);
int vmu_on_complete(int drive, int op, int stat);
int vmu_on_progress(void);

int vmu_save_file(int drive, char *name, void *buf, int size, volatile int *done)
{
    int r;
    int blocks;
    int n;
    RtcDate date;
    register RtcDate *p = &date;
    register char *d = g_vmu_drive_numbers[drive];

    syRtcGetDate(p);
    n = (size + 511) / 512;
    g_vmu_drives[drive].done = done;
    blocks = n;
    r = buSaveFile(d, name, buf, blocks, p, 0x800000FF);
    return r;
}

int vmu_save_file_wait(int drive, char *name, void *buf, int size)
{
    volatile int done = 0;
    int r;

    r = vmu_save_file(drive, name, buf, size, &done);
    if (r == 0) {
        while (done == 0)
            ;
    }
    return r;
}

int vmu_load_file(int drive, char *name, void *buf, int size, volatile int *done)
{
    register char *d = g_vmu_drive_numbers[drive];
    int r;

    size = (size + 511) / 512;
    r = buIsExistFile(drive, name);
    if (r == 0) {
        g_vmu_drives[drive].done = done;
        r = buLoadFile(d, name, buf, size);
    }
    return r;
}

int vmu_load_file_wait(int drive, char *name, void *buf, int size)
{
    volatile int done = 0;
    int r;

    r = vmu_load_file(drive, name, buf, size, &done);
    if (r == 0) {
        while (done == 0)
            ;
    }
    return r;
}

void vmu_on_init_done(void)
{
    buSetCompleteCallback(vmu_on_complete);
    buSetProgressCallback(vmu_on_progress);
    g_vmu_init_done = 1;
}

int vmu_on_complete(int drive, int op, int stat)
{
    VmuState *c = &g_vmu_state[drive];

    switch (op) {
    case 1:
        if (stat == 0) {
            if (buGetDiskInfo(drive, c->disk_info) == 0) {
                c->status = 1;
            } else {
                c->status = 5;
            }
        }
        break;
    case 2:
        c->status = 0;
        memset(c->disk_info, 0, sizeof(c->disk_info));
        break;
    case 12:
    case 11:
        {
            int *p = c->done;
            if (p != 0) {
                int err = buGetLastError(drive);
                if (err == 0) {
                    (*p)++;
                } else {
                    *p = err;
                }
                c->done = 0;
            }
        }
    default:
        c->last_result = stat;
        buGetDiskInfo(drive, c->disk_info);
        break;
    }
    return 0;
}

int vmu_on_progress(void)
{
    return 0;
}

int vmu_save_backup_image(int kind, int size, void *data, void *buf, int drive, volatile int *done)
{
    FileImage image;
    FileImage *p = &image;
    SaveKind *k;
    int *q;
    register int m;
    char *palette;
    char *icon;
    int r;
    int n;

    memset(p, 0, sizeof(FileImage));
    k = &g_save_file_kinds[kind];
    strcpy(p->title, k->title);
    strcpy(p->comment, k->comment);
    mem_copy_aligned(p->game, g_vmu_backup_game_name, 16);
    p->icon_count = k->icon_count;
    p->icon_speed = k->icon_speed;
    p->visual_type = 0;
    p->size = size;
    if (kind == 0) {
        stats_build_use_rates();
        q = &g_character_stats;
        m = *q;
        icon = g_vmu_save_icon;
        palette = g_vmu_save_icon_palette;
        if (m != 6) {
            p->palette = palette;
            p->icon = icon;
        } else {
            palette += 32;
            p->palette = palette;
            p->icon = icon + 1536;
        }
    } else {
        p->palette = k->palette;
        p->icon = k->icon;
    }
    p->visual_data = 0;
    p->data = data;
    n = buMakeBackupFileImage(buf, p);
    if (n > 0) {
        n *= 512;
        r = vmu_save_file(drive, k->name, buf, n, done);
        if (r != 0)
            n = -1;
    }
    return n;
}

int vmu_load_backup_file(int kind, void *buf, int drive, volatile int *done)
{
    FileImage image;
    register SaveKind *k = &g_save_file_kinds[kind];
    int r;

    r = vmu_load_file(drive, k->name, buf, 0, done);
    return r;
}

int vmu_extract_backup_data(void *p)
{
    FileImage image;
    int n;
    FileImage *q = &image;

    n = buAnalyzeBackupFileImage(q);

    if (n == 0) {
        mem_copy_aligned(p, q->data, n = q->size);
    }
    return n;
}
