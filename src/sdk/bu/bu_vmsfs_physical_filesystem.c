/* @unit 8c22f0b4-8c22f53c @fill 00 @shc 5.1r08 -noextra */
typedef char *va_list;
extern int vsprintf(char *, const char *, va_list);
extern void *memset(void *, int, unsigned int);
typedef struct {
    long last_block;
    long partition;
    long system_block;
    long fat_block;
    long fat_blocks;
    long directory_block;
    long directory_blocks;
    long extra_block;
    long extra_blocks;
    long icon;
    long sort;
    long last_byte;
    long user_blocks;
    long exec_block;
    long exec_blocks;
    long read_count;
    long write_count;
    long read_bytes;
    long write_bytes;
} VMS_MEDIA;
typedef struct {
    long byte_order;
    long cache_class;
    long separate_workspaces;
    unsigned short (*read_word)(void *buffer, long offset);
    void (*write_word)(void *buffer, long offset, unsigned short value);
} VMS_CONTEXT;
extern VMS_CONTEXT buVmsContext;
extern VMS_CONTEXT *_vm;
typedef struct bu_file {
    char open;
    unsigned char copy;
    unsigned short header;
    long mode;
    long type;
    long index;
    char name[16];
    unsigned char time[8];
    long drive;
    long directory_slot;
    long written_blocks;
    long remaining_blocks;
    long first_block;
    long previous_block;
    long next_block;
    long reserved_44;
} BU_FILE;
typedef struct {
    short drive;
    char enabled;
    long capacity_class;
    char mounted;
    char connected;
    char system_cached;
    char fat_cached;
    char directory_cached;
    short system_capacity;
    short fat_capacity;
    short directory_capacity;
    short guard_size;
    long directory_cursor;
    VMS_MEDIA *media;
    unsigned char *system_cache;
    unsigned char *fat_cache;
    unsigned char *directory_cache;
    unsigned char *guard;
    long progress_done;
    long progress_total;
    char reserved_38[16];
    char dir_unsaved[256];
} VMS_DRIVE;
extern VMS_DRIVE buVmsDrive[8];
void vmsio_init(void);
void vmsio_exit(void);
long vmsfs_setretry(long count);
extern void (*g_vmsfs_print_func)(const char *message); /* _vmsfs_dbg_out */
long vmsfs_init(long capacity, long enabled_drives, void *workspace);
long vmsfs_setwork(long drive, void *workspace, long size);
long vmsfs_exit(void);
unsigned short vmsfs_getword_big(void *buffer, long offset);
unsigned short vmsfs_getword_little(void *buffer, long offset);
void vmsfs_setword_big(void *buffer, long offset, unsigned short value);
void vmsfs_setword_little(void *buffer, long offset, unsigned short value);
void vmsfs_dpf(char *format, ...);
void vmsfs_setdevicetype(long byte_order);
long vmsfs_init_work_new(long capacity, long enabled_drives, void *workspace);
long vmsfs_init_work_normal(long capacity, long enabled_drives,
                              void *workspace);
long vmsfs_resetwork(long drive);
extern long buCapsFats[];
extern long buCapsDirs[];
extern long buIllegalFormat[8];
extern VMS_MEDIA vmsfs_media_info[8]; /* media_table */
extern BU_FILE files[8];
extern long file_limit;
extern long vmsfs_file_lookup_status;
extern long drive_count;
extern char dpf_buffer[512];

void vmsfs_dpf(char *format, ...)
{
    va_list arguments;
    (void)((arguments)=(int)((char *) &(format)+sizeof(format))%4u?(char *) &(format)+sizeof(format)+(4u-(sizeof(format)%4u)):(char *) &(format)+sizeof(format));
    vsprintf(dpf_buffer, format, arguments);
    if (g_vmsfs_print_func) {
        g_vmsfs_print_func(dpf_buffer);
    }
}

void vmsfs_setdevicetype(long byte_order)
{
    byte_order &= 1;
    _vm->byte_order = byte_order;
    if (byte_order == 1) {
        _vm->read_word = vmsfs_getword_big;
        _vm->write_word = vmsfs_setword_big;
    } else {
        _vm->read_word = vmsfs_getword_little;
        _vm->write_word = vmsfs_setword_little;
    }
}

long vmsfs_init(long capacity, long enabled_drives, void *workspace)
{
    long drive;
    long bit;
    _vm = &buVmsContext;
    for (drive = 0; drive < 8; drive++) {
        buIllegalFormat[drive] = 0;
    }
    memset(&buVmsContext, 0, sizeof(buVmsContext));
    memset(buVmsDrive, 0, sizeof(buVmsDrive));
    vmsfs_setdevicetype(0);
    drive_count = 0;
    for (drive = 0, bit = 1; drive < 8; drive++, bit <<= 1) {
        if (enabled_drives & bit) {
            drive_count++;
        }
    }
    if (workspace) {
        vmsfs_init_work_normal(capacity, enabled_drives, workspace);
        _vm->separate_workspaces = 0;
    } else {
        vmsfs_init_work_new(capacity, enabled_drives, workspace);
        _vm->separate_workspaces = 1;
    }
    file_limit = 8;
    vmsfs_file_lookup_status = 0;
    vmsfs_setretry(10);
    memset(files, 0, sizeof(BU_FILE) * file_limit);
    vmsio_init();
    return 0;
}

long vmsfs_init_work_new(long capacity, long enabled_drives, void *workspace)
{
    switch (capacity) {
    case 15:
        _vm->cache_class = 0;
        break;
    case 33:
        _vm->cache_class = 1;
        break;
    case 65:
        _vm->cache_class = 2;
        break;
    case 122:
        _vm->cache_class = 3;
        break;
    default:
        return ((long)0xffffff00);
    }
    return 0;
}

long vmsfs_init_work_normal(long capacity, long enabled_drives,
                              void *workspace)
{
    long drive;
    unsigned char *cursor;
    long workspace_bytes;
    long fat_blocks;
    long directory_blocks;
    long bit;
    VMS_DRIVE *record = buVmsDrive;
    switch (capacity) {
    case 15:
        _vm->cache_class = 0;
        fat_blocks = buCapsFats[0];
        directory_blocks = buCapsDirs[0];
        break;
    case 33:
        _vm->cache_class = 1;
        fat_blocks = buCapsFats[1];
        directory_blocks = buCapsDirs[1];
        break;
    case 65:
        _vm->cache_class = 2;
        fat_blocks = buCapsFats[2];
        directory_blocks = buCapsDirs[2];
        break;
    case 122:
        _vm->cache_class = 3;
        fat_blocks = buCapsFats[3];
        directory_blocks = buCapsDirs[3];
        break;
    default:
        return ((long)0xffffff00);
    }
    cursor = workspace;
    workspace_bytes = (capacity * 512) + 32;
    for (drive = 0, bit = 1; drive < 8; drive++, bit <<= 1, record++) {
        if (!(enabled_drives & bit)) {
            continue;
        }
        record->enabled = 1;
        record->drive = drive;
        record->media = &vmsfs_media_info[drive];
        record->system_cached = 0;
        record->fat_cached = 0;
        record->directory_cached = 0;
        record->guard = cursor;
        record->system_cache = cursor + 32;
        record->fat_cache = cursor + 512 + 32;
        record->directory_cache =
            cursor + ((fat_blocks + 1) * 512) + 32;
        record->mounted = 0;
        record->connected = 0;
        record->system_capacity = 1;
        record->fat_capacity = fat_blocks;
        record->directory_capacity = directory_blocks;
        record->guard_size = 32;
        memset(record->reserved_38, 0, sizeof(record->reserved_38));
        memset(record->dir_unsaved, 0, sizeof(record->dir_unsaved));
        memset(record->guard, 'G', 32);
        memset(record->system_cache, 'S', 32);
        memset(record->fat_cache, 'F', 32);
        memset(record->directory_cache, 'D', 32);
        cursor += workspace_bytes;
    }
    return 0;
}

long vmsfs_resetwork(long drive)
{
    VMS_DRIVE *record;
    record = &buVmsDrive[drive];
    memset(record, 0, sizeof(VMS_DRIVE));
    record->media = &vmsfs_media_info[drive];
    return 0;
}

long vmsfs_setwork(long drive, void *workspace, long size)
{
    long unused_local;
    unsigned char *cursor;
    long fat_blocks;
    long directory_blocks;
    long capacity_class;
    long needed;
    VMS_DRIVE *record;
    if (_vm->separate_workspaces == 0) {
        return ((long)0xffffff00);
    }
    if (!workspace) {
        return ((long)0xffffff00);
    }
    record = &buVmsDrive[drive];
    capacity_class = record->capacity_class;
    switch (capacity_class) {
    case 0:
        fat_blocks = buCapsFats[0];
        directory_blocks = buCapsDirs[0];
        break;
    case 1:
        fat_blocks = buCapsFats[1];
        directory_blocks = buCapsDirs[1];
        break;
    case 2:
        fat_blocks = buCapsFats[2];
        directory_blocks = buCapsDirs[2];
        break;
    case 3:
        fat_blocks = buCapsFats[3];
        directory_blocks = buCapsDirs[3];
        break;
    default:
        return ((long)0xffffff00);
    }
    needed =
        ((fat_blocks + directory_blocks + 1) * 512) + 32;
    if (needed > size) {
        return ((long)0xffffff00);
    }
    cursor = workspace;
    record->enabled = 1;
    record->drive = drive;
    record->media = &vmsfs_media_info[drive];
    record->system_cached = 0;
    record->fat_cached = 0;
    record->directory_cached = 0;
    record->guard = cursor;
    record->system_cache = cursor + 32;
    record->fat_cache = cursor + 512 + 32;
    record->directory_cache =
        cursor + ((fat_blocks + 1) * 512) + 32;
    record->system_capacity = 1;
    record->fat_capacity = fat_blocks;
    record->directory_capacity = directory_blocks;
    record->guard_size = 32;
    memset(record->reserved_38, 0, sizeof(record->reserved_38));
    memset(record->dir_unsaved, 0, sizeof(record->dir_unsaved));
    memset(record->guard, 'G', 32);
    memset(record->system_cache, 'S', 32);
    memset(record->fat_cache, 'F', 32);
    memset(record->directory_cache, 'D', 32);
    record->media->user_blocks = record->media->extra_block;
    record->mounted = 1;
    record->connected = 1;
    return 0;
}

long vmsfs_exit(void)
{
    memset(buVmsDrive, 0, sizeof(buVmsDrive));
    vmsio_exit();
    return 0;
}
