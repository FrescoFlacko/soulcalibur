/* @unit 8c0c0400-8c0c0840 -round=zero -speed */
/* Backup-unit saves: building the file image, and saving and loading it on a drive. */

#define CARD_INSERTED 1 /* the operations reported by the backup library */
#define CARD_REMOVED 2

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
extern int buSaveFile(char *drive, char *name, void *buf, int blocks, RtcDate *date,
                      unsigned int flag);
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

int vmu_save_file(int drive, char *name, void *buffer, int size, volatile int *done)
{
    int result;
    int blocks;
    int block_count;
    RtcDate date;
    register RtcDate *now = &date;
    register char *drive_id = g_vmu_drive_numbers[drive];

    syRtcGetDate(now);
    block_count = (size + 511) / 512;
    g_vmu_drives[drive].done = done;
    blocks = block_count;
    result = buSaveFile(drive_id, name, buffer, blocks, now, 0x800000FF);
    return result;
}

int vmu_save_file_wait(int drive, char *name, void *buffer, int size)
{
    volatile int done = 0;
    int result;

    result = vmu_save_file(drive, name, buffer, size, &done);
    if (result == 0) {
        while (done == 0)
            ;
    }
    return result;
}

int vmu_load_file(int drive, char *name, void *buffer, int size, volatile int *done)
{
    register char *drive_id = g_vmu_drive_numbers[drive];
    int result;

    size = (size + 511) / 512;
    result = buIsExistFile(drive, name);
    if (result == 0) {
        g_vmu_drives[drive].done = done;
        result = buLoadFile(drive_id, name, buffer, size);
    }
    return result;
}

int vmu_load_file_wait(int drive, char *name, void *buffer, int size)
{
    volatile int done = 0;
    int result;

    result = vmu_load_file(drive, name, buffer, size, &done);
    if (result == 0) {
        while (done == 0)
            ;
    }
    return result;
}

void vmu_on_init_done(void)
{
    buSetCompleteCallback(vmu_on_complete);
    buSetProgressCallback(vmu_on_progress);
    g_vmu_init_done = 1;
}

int vmu_on_complete(int drive, int operation, int stat)
{
    VmuState *vmu_state = &g_vmu_state[drive];

    switch (operation) {
    case CARD_INSERTED:
        if (stat == 0) {
            if (buGetDiskInfo(drive, vmu_state->disk_info) == 0) {
                vmu_state->status = 1;
            } else {
                vmu_state->status = 5;
            }
        }
        break;
    case CARD_REMOVED:
        vmu_state->status = 0;
        memset(vmu_state->disk_info, 0, sizeof(vmu_state->disk_info));
        break;
    case 12:
    case 11: {
        int *done = vmu_state->done;
        if (done != 0) {
            int err = buGetLastError(drive);
            if (err == 0) {
                (*done)++;
            } else {
                *done = err;
            }
            vmu_state->done = 0;
        }
    }
    default:
        vmu_state->last_result = stat;
        buGetDiskInfo(drive, vmu_state->disk_info);
        break;
    }
    return 0;
}

int vmu_on_progress(void)
{
    return 0;
}

int vmu_save_backup_image(int kind, int size, void *data, void *buffer, int drive,
                          volatile int *done)
{
    FileImage image;
    FileImage *header = &image;
    SaveKind *k;
    int *stats;
    register int checked;
    char *palette;
    char *icon;
    int result;
    int image_size;

    memset(header, 0, sizeof(FileImage));
    k = &g_save_file_kinds[kind];
    strcpy(header->title, k->title);
    strcpy(header->comment, k->comment);
    mem_copy_aligned(header->game, g_vmu_backup_game_name, 16);
    header->icon_count = k->icon_count;
    header->icon_speed = k->icon_speed;
    header->visual_type = 0;
    header->size = size;
    if (kind == 0) {
        stats_build_use_rates();
        stats = &g_character_stats;
        checked = *stats;
        icon = g_vmu_save_icon;
        palette = g_vmu_save_icon_palette;
        if (checked != 6) {
            header->palette = palette;
            header->icon = icon;
        } else {
            palette += 32;
            header->palette = palette;
            header->icon = icon + 1536;
        }
    } else {
        header->palette = k->palette;
        header->icon = k->icon;
    }
    header->visual_data = 0;
    header->data = data;
    image_size = buMakeBackupFileImage(buffer, header);
    if (image_size > 0) {
        image_size *= 512;
        result = vmu_save_file(drive, k->name, buffer, image_size, done);
        if (result != 0)
            image_size = -1;
    }
    return image_size;
}

int vmu_load_backup_file(int kind, void *buffer, int drive, volatile int *done)
{
    FileImage image;
    register SaveKind *k = &g_save_file_kinds[kind];
    int result;

    result = vmu_load_file(drive, k->name, buffer, 0, done);
    return result;
}

int vmu_extract_backup_data(void *out)
{
    FileImage image;
    int size;
    FileImage *header = &image;

    size = buAnalyzeBackupFileImage(header);

    if (size == 0) {
        mem_copy_aligned(out, header->data, size = header->size);
    }
    return size;
}
