/* @unit 8c22f53c-8c2330a8 @fill 00 @shc 5.1r13 -noextra */
typedef struct {
    unsigned short year;
    unsigned char month;
    unsigned char day;
    unsigned char hour;
    unsigned char minute;
    unsigned char second;
    unsigned char dayofweek;
} BUS_TIME;
typedef struct {
    unsigned char volume[32];
    unsigned short total_blocks;
    unsigned short total_user_blocks;
    unsigned short free_blocks;
    unsigned short free_user_blocks;
    unsigned short total_exe_blocks;
    unsigned short free_exe_blocks;
    unsigned short block_size;
    unsigned short icon_no;
    BUS_TIME time;
} BUS_DISKINFO;
typedef struct {
    unsigned long filesize;
    unsigned short blocks;
    unsigned char type;
    unsigned char copyflag;
    unsigned short headerofs;
    BUS_TIME time;
} BUS_FILEINFO;
typedef long (*BU_COMPLETECALLBACK)(long drive, long operation,
                                      long result, unsigned long argument);
typedef long (*BU_PROGRESSCALLBACK)(long drive, long operation,
                                      long done, long total);
long buIsFormat(long drive);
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
    long reserved_00;
    long kind;
    unsigned short header;
    unsigned char copy;
    char align_0b;
    long first_block;
    char name[16];
    unsigned char time[8];
    long blocks;
} VMS_DIRINFO;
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
long vmsio_isready(long drive);
long vmsio_ismount(long drive);
long vmsio_block_read(long drive, long block, void *buffer);
long vmsfs_mediainfo_retry(long drive, VMS_MEDIA *media);
long vmsfs_read_retry(long drive, long block, void *buffer);
long vmsfs_write_retry(long drive, long block, const void *buffer);
long vmsfs_isready(void);
long vmsfs_ismount(long drive);
long vmsfs_mount(long drive);
long vmsfs_connect(long drive);
long vmsfs_unmount(long drive);
long vmsfs_isformat(long drive);
long vmsfs_format(long drive, const char *label, long icon,
                    const BUS_TIME *timestamp, long erase_blocks);
long vmsfs_getinfo(long drive, BUS_DISKINFO *output);
long vmsfs_diskfree(long drive, long kind);
long vmsfs_fgetinfo(long drive, const char *name, BUS_FILEINFO *output);
long vmsfs_fgetsize(long drive, const char *name);
long vmsfs_fisexist(long drive, const char *name);
long vmsfs_findfirst(long drive, char *name);
long vmsfs_findnext(long drive, char *name);
long vmsfs_findfirst_ex(long drive, char *name, BUS_FILEINFO *output);
long vmsfs_findnext_ex(long drive, char *name, BUS_FILEINFO *output);
long vmsfs_xfind(long drive, char *name);
long vmsfs_fsetattr(long drive, const char *name, unsigned short header_offset,
                      unsigned char copy_flag);
long vmsfs_frename(long drive, const char *old_name, const char *new_name);
long vmsfs_fdelete(long drive, const char *name);
long vmsfs_fdelete_ex(long drive, const char **names, long count);
long vmsfs_xdefrag(long drive, void *buffer);
long vmsfs_fopen(long drive, const char *name, BU_FILE **output);
long vmsfs_fcreate(long drive, const char *name, const BUS_TIME *timestamp,
                     BU_FILE **opened);
long vmsfs_xcreate(long drive, const char *name, const BUS_TIME *timestamp,
                     BU_FILE **opened);
long vmsfs_fsetparam(BU_FILE *file, unsigned short header_offset, unsigned char copy_flag);
long vmsfs_fclose(BU_FILE *file, long report_progress);
long vmsfs_fread(BU_FILE *file, void *buffer, long count);
long vmsfs_fwrite(BU_FILE *file, const void *buffer, long count);
long vmsfs_read_disk_image(long drive, void *buffer);
long vmsfs_write_disk_image(long drive, const void *buffer);
long vmsfs_load_file(long drive, const char *name, void *buffer,
                       unsigned long block_count);
long vmsfs_load_file_ex(long drive, const char *name, void *buffer,
                          unsigned long first_block, unsigned long block_count);
long vmsfs_save_file(long drive, const char *name, const void *buffer,
                       unsigned long block_count, BUS_TIME *timestamp, long flags);
long vmsfs_save_exec_file(long drive, const char *name, const void *buffer,
                            unsigned long block_count, BUS_TIME *timestamp,
                            long flags);
long vmsfs_rewrite_exec_file(long drive, const char *name,
                               const void *buffer, unsigned long first_block,
                               unsigned long block_count);
typedef struct {
    long reserved_00;
    volatile long state;
    long operation;
    long reserved_0c;
    long drive;
    long argument[6];
    char name[16];
    char new_name[16];
    char label[32];
    BUS_TIME time;
    BU_COMPLETECALLBACK completed;
    BU_PROGRESSCALLBACK progress;
    unsigned long callback_argument;
} VMS_COMMAND;
extern VMS_COMMAND buVmsCmd[8];
void vmsfs_c_progress(long drive, long operation, long done,
                      long total);
long vmsfs_memcmp(const unsigned char *first, const unsigned char *second);
typedef struct dir_entry VMS_DIRENTRY;
struct dir_entry {
    unsigned char kind;
    unsigned char copy;
    unsigned short first_block;
    char name[12];
    unsigned char time[8];
    unsigned short blocks;
    unsigned short header;
    unsigned char reserved_1c[4];
};
long vmsfs_fat_find_system(long drive, unsigned short value);
long vmsfs_fat_find_in(long drive, unsigned short value, long first,
                          long last);
long vmsfs_drop_file(long drive, const char *name);
long vmsfs_first_used_block(long drive);
long vmsfs_last_free_block(long drive, long first);
VMS_DIRENTRY *vmsfs_entry_starting_at(long drive, long block);
long vmsfs_check_links(long drive);
long vmsfs_cache_dir(long drive);
long vmsfs_rechain_dir(long drive);
long vmsfs_flush_dir(long drive);
long vmsfs_name_length(const char *name);
long vmsfs_name_equal(const char *first, const char *second);
void vmsfs_unpack_entry(struct dir_entry *entry, VMS_DIRINFO *output);
long vmsfs_find_file(long drive, const char *name, VMS_DIRINFO *output);
long vmsfs_find_exec_file(long drive, VMS_DIRINFO *output);
long vmsfs_find_free_slot(long drive);
long vmsfs_read_system_block(long drive);
long vmsfs_write_system_block(long drive);
long vmsfs_read_fat(long drive);
long vmsfs_write_fat_once(long drive);
long vmsfs_find_fat_run(long drive);
long vmsfs_write_fat(long drive);
long vmsfs_fat_find_user(long drive, unsigned short value);
long vmsfs_find_free_block(long drive);
long vmsfs_unclaimed_block(long drive, unsigned short block);
void vmsfs_fat_store(long drive, long index, unsigned short value);
unsigned short vmsfs_fat_fetch(long drive, long index);
long vmsfs_load_caches(long drive);
VMS_DIRENTRY *vmsfs_dir_slot(long drive, long index);
void vmsfs_dir_mark_unsaved(long drive, long index);
BU_FILE * vmsfs_alloc_file();
void vmsfs_free_file(BU_FILE *file);
long vmsfs_check_name();
long vmsfs_check_chain(long drive, const char *name);
unsigned char vmsfs_pack_bcd(unsigned long value);
unsigned short vmsfs_unpack_bcd(unsigned long value);
void vmsfs_pack_time(unsigned char *output, const BUS_TIME *time);
void vmsfs_unpack_time(BUS_TIME *time, const unsigned char *input);
long vms_validate_media_layout(VMS_DRIVE *record);
long vmsfs_mount2(long drive);
long vmsfs_stat(void);
long vmsfs_sysdiskfree(long drive);
long vmsfs_getvolume(long drive, char *output);
long vmsfs_setvolume(long drive, const char *label);
long vmsfs_fsettime(long drive, const char *name, const BUS_TIME *time);
long vmsfs_fgettime(long drive, const char *name, BUS_TIME *time);
long vmsfs_fread1(BU_FILE *file, void *buffer);
long vmsfs_fwrite1(BU_FILE *file, const void *buffer);
long vmsfs_xwrite1(BU_FILE *file, const void *buffer);
long vmsfs_scanfile(long drive, const char *name, unsigned short *chain);
long vmsfs_fseek(BU_FILE *file, unsigned long count, long origin);
long vmsfs_save_file_verify(long drive, const char *name,
                              const void *buffer, unsigned long block_count,
                              BUS_TIME *timestamp, long flags);
long vmsfs_save_exec_file_verify(long drive, const char *name,
                                   const void *buffer, unsigned long block_count,
                                   BUS_TIME *timestamp, long flags);
extern const long buRealFree;
extern const unsigned long buEnableHeaderOffset;
extern long buProgMaxTbl[][20];
extern long buIllegalFormat[8];
extern unsigned long _vms_verify_buf[8][2048 / sizeof(unsigned long)];
extern VMS_MEDIA vmsfs_media_info[8];
extern BU_FILE files[8];
extern long file_limit;
extern long vmsfs_file_lookup_status;
extern long blank_blocks[8][512 / sizeof(long)];
extern long probe_block[512 / sizeof(long)];

long vmsfs_isready(void)
{
    long drive;
    long ready_bits = 0;
    long bit;
    for (drive = 0, bit = 1; drive < 8; drive++, bit <<= 1) {
        if (vmsio_isready(drive)) {
            ready_bits |= bit;
        }
    }
    return ready_bits;
}

long vmsfs_ismount(long drive)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (vmsio_ismount(drive) && record->mounted) {
        return 1;
    }
    return 0;
}

long vmsfs_mount(long drive)
{
    long result;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (_vm->separate_workspaces == 1) {
        return vmsfs_mount2(drive);
    }
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][1]); };
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; VMS_COMMAND *command = &buVmsCmd[drive]; vmsfs_c_progress(drive, command->operation, progress_record->progress_done++, progress_record->progress_total); };
    if (vmsfs_mediainfo_retry(drive, record->media) < 0) {
        record->connected = 0;
        record->mounted = 0;
        return ((long)0xffffff01);
    } else {
        if (vms_validate_media_layout(record) < 0) { return ((long)0xffffff83); }
        record->media->user_blocks = record->media->extra_block;
        record->connected = 1;
        record->mounted = 1;
        result = 0;
        record->system_cached = 0;
        record->fat_cached = 0;
        record->directory_cached = 0;
        return vmsfs_load_caches(drive);
    }
}

long vmsfs_connect(long drive)
{
    long result;
    VMS_DRIVE *record = &buVmsDrive[drive];
    record->media = &vmsfs_media_info[drive];
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][18]); };
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; VMS_COMMAND *command = &buVmsCmd[drive]; vmsfs_c_progress(drive, command->operation, progress_record->progress_done++, progress_record->progress_total); };
    if (vmsfs_mediainfo_retry(drive, record->media) >= 0) goto valid_media;
    return (record->connected = 0, record->mounted = 0, ((long)0xffffff01));
valid_media:
    if (vms_validate_media_layout(record) < 0) {
        return ((long)0xffffff83);
    }
    record->media->user_blocks = record->media->extra_block;
    if (vmsio_block_read(drive, 0, probe_block) < 0) {
        return ((long)0xffffff01);
    }
    record->connected = 1;
    record->system_cached = 0;
    record->fat_cached = 0;
    record->directory_cached = 0;
    switch (record->capacity_class) {
    case 0:
        return 15;
    case 1:
        return 33;
    case 2:
        return 65;
    case 3:
        return 122;
    }
    return ((long)0xffffff83);
}

long vmsfs_mount2(long drive)
{
    long unused_result;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][1]); };
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; VMS_COMMAND *command = &buVmsCmd[drive]; vmsfs_c_progress(drive, command->operation, progress_record->progress_done++, progress_record->progress_total); };
    return vmsfs_load_caches(drive);
}

long vmsfs_unmount(long drive)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    record->connected = 0;
    record->mounted = 0;
    record->system_cached = 0;
    record->fat_cached = 0;
    record->directory_cached = 0;
    record->capacity_class = 0;
    return 0;
}

long vmsfs_fgetinfo(long drive, const char *name, BUS_FILEINFO *output)
{
    long result;
    VMS_DIRINFO info;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    result = vmsfs_find_file(drive, name, &info);
    if (result < 0) {
        return ((long)0xffffff05);
    }
    output->filesize = info.blocks * (record->media->last_byte + 1);
    output->blocks = info.blocks;
    output->type = info.kind;
    output->copyflag = info.copy;
    output->headerofs = info.header;
    if (info.kind == 0xcc) {
        output->type = 1;
    } else {
        output->type = 0;
    }
    vmsfs_unpack_time(&output->time, info.time);
    return 0;
}

long vmsfs_format(long drive, const char *label, long icon,
                    const BUS_TIME *timestamp, long erase_blocks)
{
    long index;
    long result;
    long user_blocks;
    long directory_blocks;
    long directory_start;
    long fat_start;
    unsigned char *erase_buffer;
    const char *label_cursor;
    unsigned char disk_time[8];
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (erase_blocks) {
        { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][3]); };
    } else {
        { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][3] / 10); };
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    erase_buffer = (unsigned char *)blank_blocks[drive];
    memset(record->system_cache, 0, 512);
    result = vmsfs_write_retry(drive, record->media->system_block,
                                    record->system_cache);
    if (result < 0) {
        if (result != -192) return -255;
        return -127;
    } else if ((result = vmsfs_mediainfo_retry(drive, record->media)) < 0) {
        return ((long)0xffffff01);
    } else if (vms_validate_media_layout(record) < 0) {
        return ((long)0xffffff83);
    }
    record->media->user_blocks = record->media->extra_block;
    memset(record->system_cache, 0, 512);
    memset(record->system_cache + 16, ' ', 32);
    label_cursor = label;
    for (index = 0; index < 32; index++, label_cursor++) {
        record->system_cache[index + 16] = *label_cursor;
    }
    vmsfs_pack_time(disk_time, timestamp);
    for (index = 0; index < 8; index++) {
        record->system_cache[index + 48] = disk_time[index];
    }
    fat_start = record->media->fat_block;
    directory_start = record->media->directory_block;
    _vm->write_word(record->system_cache, 66,
                    record->media->partition);
    record->system_cache[78] = icon;
    record->system_cache[79] = 0;
    _vm->write_word(record->system_cache, 64,
                    record->media->last_block);
    _vm->write_word(record->system_cache, 74, directory_start);
    _vm->write_word(record->system_cache, 70, fat_start);
    _vm->write_word(record->system_cache, 76,
                    record->media->directory_blocks);
    _vm->write_word(record->system_cache, 72,
                    record->media->fat_blocks);
    _vm->write_word(record->system_cache, 80,
                    record->media->extra_block);
    _vm->write_word(record->system_cache, 82,
                    record->media->extra_blocks);
    _vm->write_word(record->system_cache, 84,
                    record->media->exec_block);
    _vm->write_word(record->system_cache, 86,
                    record->media->exec_blocks);
    _vm->write_word(record->system_cache, 68,
                    record->media->last_block);
    memset(erase_buffer, 0, 512);
    for (index = 0; index < record->media->last_block; index++) {
        if (erase_blocks) {
            result = vmsfs_write_retry(drive, index, erase_buffer);
        } else {
            result = 0;
        }
        switch (result) {
        case ((long)0xffffff01):
            return ((long)0xffffff01);
        case ((long)0xffffff40):
            vmsfs_fat_store(drive, index, 0xffff);
            break;
        default:
            vmsfs_fat_store(drive, index, 0xfffc);
        }
    }
    user_blocks = record->media->user_blocks;
    directory_blocks = record->media->directory_blocks;
    memset(record->directory_cache, 0, directory_blocks * 512);
    vmsfs_rechain_dir(drive);
    vmsfs_fat_store(drive, record->media->system_block, 0xfffa);
    for (index = 0; index < record->media->fat_blocks; index++) {
        vmsfs_fat_store(drive, record->media->fat_block + index, 0xfffa);
    }
    vmsfs_fat_store(drive, record->media->system_block, 0xfffa);
    for (index = 0; index < record->media->fat_blocks; index++) {
        vmsfs_fat_store(drive, record->media->fat_block + index, 0xfffa);
    }
    vmsfs_write_fat(drive);
    memset(record->system_cache, 0x55, 16);
    vmsfs_write_system_block(drive);
    memset(record->system_cache, 0, 16);
    record->fat_cached = 0;
    record->directory_cached = 0;
    record->system_cached = 0;
    return vmsfs_load_caches(drive);
}

long vmsfs_fat_find_system(long drive, unsigned short value)
{
    long first;
    long last;
    long found;
    VMS_DRIVE *record = &buVmsDrive[drive];
    first = record->media->system_block - record->media->fat_blocks -
            record->media->directory_blocks;
    last = record->media->system_block - record->media->fat_blocks - 1;
    if ((found = vmsfs_fat_find_in(drive, value, first, last)) > 0) {
        return found;
    }
    first = record->media->extra_block;
    last = record->media->extra_block + record->media->extra_blocks - 1;
    if ((found = vmsfs_fat_find_in(drive, value, first, last)) > 0) {
        return found;
    }
    return -1;
}

long vmsfs_fat_find_in(long drive, unsigned short value, long first, long last)
{
    long index;
    VMS_DRIVE *record = &buVmsDrive[drive];
    for (index = last; index >= first; index--) {
        if (_vm->read_word(record->fat_cache, index * 2) ==
            value) {
            return index;
        }
    }
    return -1;
}

long vmsfs_getinfo(long drive, BUS_DISKINFO *output)
{
    long index;
    long unused_counter;
    unsigned char disk_time[8];
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    for (index = 0; index < 32; index++,
        unused_counter++) {
        output->volume[index] = record->system_cache[16 + index];
    }
    for (index = 0; index < 8; index++) {
        disk_time[index] = record->system_cache[48 + index];
    }
    vmsfs_unpack_time(&output->time, disk_time);
    output->total_blocks = record->media->last_block + 1;
    output->total_user_blocks = record->media->user_blocks;
    output->free_user_blocks = vmsfs_diskfree(drive, 0);
    output->free_blocks = output->free_user_blocks;
    output->total_exe_blocks = record->media->exec_blocks;
    output->free_exe_blocks = vmsfs_diskfree(drive, 1);
    output->block_size = record->media->last_byte + 1;
    output->icon_no = record->system_cache[78];
    return 0;
}

long vmsfs_diskfree(long drive, long kind)
{
    long block;
    long available;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    available = 0;
    if (kind == 1) {
        for (block = 0; block < record->media->exec_blocks; block++) {
            if (vmsfs_fat_fetch(drive, block) != 0xfffc) {
                break;
            }
        }
        available = block;
    } else {
        if (buRealFree) {
            for (block = 0; block < record->media->user_blocks; block++) {
                if (vmsfs_fat_fetch(drive, block) == 0xfffc) {
                    if (vmsfs_unclaimed_block(drive, block) >= 0) {
                        available++;
                    }
                }
            }
        } else {
            for (block = 0; block < record->media->user_blocks; block++) {
                if (vmsfs_fat_fetch(drive, block) == 0xfffc) {
                    available++;
                }
            }
        }
    }
    return available;
}

long vmsfs_sysdiskfree(long drive)
{
    long block;
    long available;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    available = 0;
    for (block = 0; block < record->media->fat_blocks *
                                (record->media->last_byte + 1) / 2;
         block++) {
        if (vmsfs_fat_fetch(drive, block) == 0xfffc) {
            available++;
        }
    }
    return available;
}

long vmsfs_fopen(long drive, const char *name, BU_FILE **output)
{
    BU_FILE *file;
    VMS_DIRINFO info;
    long result;
    *output = ((void *)0);
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_check_name(drive, name) < 0) {
        return ((long)0xffffff07);
    }
    if ((result = vmsfs_check_chain(drive, name)) < 0) {
        return ((long)0xffffff41);
    }
    file = vmsfs_alloc_file(drive);
    if (!file) {
        return ((long)0xffffff07);
    }
    vmsfs_file_lookup_status = vmsfs_find_file(drive, name, &info);
    if (vmsfs_file_lookup_status < 0) {
        vmsfs_free_file(file);
        return ((long)0xffffff05);
    }
    file->mode = 0;
    file->remaining_blocks = info.blocks;
    file->first_block = info.first_block;
    file->next_block = file->first_block;
    file->drive = drive;
    file->header = info.header;
    file->copy = info.copy;
    *output = file;
    return 0;
}

long vmsfs_xcreate(long drive, const char *name, const BUS_TIME *timestamp,
                     BU_FILE **opened)
{
    long slot;
    struct dir_entry
        *entry;
    char *destination;
    BU_FILE *file;
    VMS_DIRINFO info;
    VMS_DRIVE *record = &buVmsDrive[drive];
    *opened = ((void *)0);
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (!record->media->exec_blocks) {
        return ((long)0xffffff08);
    }
    if (vmsfs_check_name(drive, name) < 0) {
        return ((long)0xffffff08);
    }
    if (vmsfs_find_file(drive, name, &info) >= 0) {
        return ((long)0xffffff06);
    }
    if (vmsfs_find_exec_file(drive, &info) >= 0) {
        return ((long)0xffffff09);
    }
    if (vmsfs_fat_fetch(drive, 0) != 0xfffc) {
        return ((long)0xffffff08);
    }
    slot = vmsfs_find_free_slot(drive);
    if (slot < 0) {
        return ((long)0xffffff08);
    }
    entry = vmsfs_dir_slot(drive, slot);
    file = vmsfs_alloc_file(drive);
    if (file == ((void *)0)) {
        return ((long)0xffffff07);
    }
    file->type = 1;
    file->mode = 2;
    file->directory_slot = slot;
    file->first_block = 0xffff;
    file->written_blocks = 0;
    file->drive = drive;
    file->header = 1;
    file->copy = 0;
    destination = file->name;
    while (*name) {
        *destination++ = *name++;
    }
    *destination = 0;
    vmsfs_pack_time(file->time, timestamp);
    *opened = file;
    return 0;
}

long vmsfs_fcreate(long drive, const char *name, const BUS_TIME *timestamp,
                     BU_FILE **opened)
{
    long slot;
    struct dir_entry
        *entry;
    char *destination;
    BU_FILE *file;
    VMS_DIRINFO info;
    *opened = ((void *)0);
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_check_name(drive, name) < 0) {
        return ((long)0xffffff08);
    }
    if (vmsfs_find_file(drive, name, &info) >= 0) {
        if ((slot = vmsfs_drop_file(drive, name)) < 0) {
            return slot;
        }
    }
    slot = vmsfs_find_free_slot(drive);
    if (slot < 0) {
        return ((long)0xffffff08);
    }
    entry = vmsfs_dir_slot(drive, slot);
    file = vmsfs_alloc_file(drive);
    if (file == ((void *)0)) {
        return ((long)0xffffff07);
    }
    file->type = 0;
    file->mode = 1;
    file->directory_slot = slot;
    file->first_block = 0xffff;
    file->written_blocks = 0;
    file->drive = drive;
    file->header = 0;
    file->copy = 0;
    destination = file->name;
    while (*name) {
        *destination++ = *name++;
    }
    *destination = 0;
    vmsfs_pack_time(file->time, timestamp);
    *opened = file;
    return 0;
}

long vmsfs_fsetparam(BU_FILE *file, unsigned short header_offset, unsigned char copy_flag)
{
    if (!file) {
        return ((long)0xffffff00);
    }
    if (!buVmsDrive[file->drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(file->drive)) {
        vmsfs_unmount(file->drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(file->drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[file->drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(file->drive) < 0) {
        return ((long)0xffffff03);
    }
    file->header = header_offset;
    file->copy = copy_flag;
    return 0;
}

long vmsfs_fclose(BU_FILE *file, long report_progress)
{
    long index;
    long result;
    long drive;
    struct dir_entry *entry;
    unsigned char kind;
    if (!file) {
        return ((long)0xffffff00);
    }
    result = 0;
    if (!buVmsDrive[file->drive].enabled) {
        goto release_file;
    }
    if (!vmsio_ismount(file->drive)) {
        goto release_file;
    }
    if (!buVmsDrive[file->drive].mounted) {
        goto release_file;
    }
    if (!vmsio_isready(file->drive)) {
        vmsfs_unmount(file->drive);
        goto release_file;
    }
    if (buIsFormat(file->drive) < 0) {
        goto release_file;
    }
    drive = file->drive;
    if (file->mode != 0) {
        if (report_progress) {
            { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][4]); };
        }
        entry = vmsfs_dir_slot(drive, file->directory_slot);
        if (file->type == 1) {
            kind = 0xcc;
        } else {
            kind = 0x33;
        }
        entry->kind = kind;
        entry->copy = file->copy;
        _vm->write_word(entry, 2, file->first_block);
        _vm->write_word(entry, 24, file->written_blocks);
        _vm->write_word(entry, 26, file->header);
        for (index = 0; index < 12; index++) {
            ((unsigned char *)entry)[index + 4] = file->name[index];
        }
        for (index = 0; index < 8; index++) {
            ((unsigned char *)entry)[index + 16] = file->time[index];
        }
        vmsfs_dir_mark_unsaved(drive, file->directory_slot);
        if ((result = vmsfs_flush_dir(drive)) < 0) {
            goto release_file;
        }
        result = vmsfs_write_fat(drive);
    }
    result = 0;
release_file:
    vmsfs_free_file(file);
    return result;
}

long vmsfs_fwrite(BU_FILE *file, const void *buffer, long count)
{
    long index;
    long result;
    const char *cursor;
    long (*write_block)(BU_FILE *, const void *);
    if (!file) {
        return ((long)0xffffff00);
    }
    if (!buVmsDrive[file->drive].enabled) {
        return ((long)0xffffff01);
    }
    switch (file->mode) {
    case 1:
        write_block = vmsfs_fwrite1;
        break;
    case 2:
        write_block = vmsfs_xwrite1;
        break;
    default:
        return ((long)0xffffff0b);
    }
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[file->drive]; progress_record->progress_done = 1, progress_record->progress_total = (count); };
    for (index = 0; index < count; index++) {
        result = write_block(file, cursor);
        if (result < 0) {
            return result;
        }
        cursor += 512;
    }
    return 0;
}

long vmsfs_fwrite1(BU_FILE *file, const void *buffer)
{
    long block;
    long result;
    long drive;
    long type;
    if (!vmsio_isready(file->drive)) {
        vmsfs_unmount(file->drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(file->drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[file->drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(file->drive) < 0) {
        return ((long)0xffffff03);
    }
    type = file->type;
    drive = file->drive;
    block = vmsfs_find_free_block(drive);
    if (block < 0) {
        return ((long)0xffffff04);
    }
    result = vmsfs_write_retry(drive, block, buffer);
    if (result < 0) {
        if (result == ((long)0xffffff01)) {
            return result;
        }
        while (1) {
            vmsfs_fat_store(drive, block, 0xffff);
            block = vmsfs_fat_find_user(drive, 0xfffc);
            if (block < 0) {
                return ((long)0xffffff04);
            }
            result = vmsfs_write_retry(drive, block, buffer);
            if (result == 0) {
                break;
            }
        }
    }
    vmsfs_fat_store(drive, block, 0xfffa);
    if (file->first_block == 0xffff) {
        file->first_block = (short)block;
        file->previous_block = (short)block;
    } else {
        vmsfs_fat_store(drive, file->previous_block, block);
        file->previous_block = (short)block;
    }
    file->written_blocks++;
    return 0;
}

long vmsfs_xwrite1(BU_FILE *file, const void *buffer)
{
    long block;
    long result;
    long drive;
    long type;
    VMS_DRIVE *record = &buVmsDrive[file->drive];
    if (!vmsio_isready(file->drive)) {
        vmsfs_unmount(file->drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(file->drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[file->drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(file->drive) < 0) {
        return ((long)0xffffff03);
    }
    type = file->type;
    drive = file->drive;
    block = file->written_blocks;
    if (vmsfs_fat_fetch(drive, block) != 0xfffc) {
        return ((long)0xffffff04);
    }
    if (file->written_blocks >= record->media->exec_blocks) {
        return ((long)0xffffff04);
    }
    result = vmsfs_write_retry(drive, block, buffer);
    if (result < 0) {
        return result;
    }
    vmsfs_fat_store(drive, block, 0xfffa);
    if (file->first_block == 0xffff) {
        file->first_block = (short)block;
        file->previous_block = (short)block;
    } else {
        vmsfs_fat_store(drive, file->previous_block, block);
        file->previous_block = (short)block;
    }
    file->written_blocks++;
    return 0;
}

long vmsfs_fread(BU_FILE *file, void *buffer, long count)
{
    long index;
    long result;
    char *cursor;
    if (!file) {
        return ((long)0xffffff00);
    }
    if (!buVmsDrive[file->drive].enabled) {
        return ((long)0xffffff01);
    }
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[file->drive]; progress_record->progress_done = 1, progress_record->progress_total = (count); };
    for (index = 0; index < count; index++) {
        result = vmsfs_fread1(file, cursor);
        if (result < 0) {
            return result;
        }
        cursor += 512;
    }
    return 0;
}

long vmsfs_fread1(BU_FILE *file, void *buffer)
{
    long block;
    long drive;
    long result;
    if (!vmsio_isready(file->drive)) {
        vmsfs_unmount(file->drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(file->drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[file->drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(file->drive) < 0) {
        return ((long)0xffffff03);
    }
    drive = file->drive;
    if (file->next_block == 0xfffa) {
        if (file->remaining_blocks == 0) {
            return 0;
        } else {
            return ((long)0xffff0000);
        }
    }
    if (file->remaining_blocks == 0) {
        return 0;
    }
    if (file->next_block == 0xfffc) {
        return ((long)0xffffff41);
    }
    if (file->next_block == 0xffff) {
        return ((long)0xffffff41);
    }
    block = file->next_block;
    result = vmsfs_read_retry(drive, block, buffer);
    if (result < 0) {
        return result;
    }
    file->next_block = vmsfs_fat_fetch(drive, block);
    file->remaining_blocks--;
    return file->remaining_blocks;
}

long vmsfs_fisexist(long drive, const char *name)
{
    long unused_local;
    VMS_DIRINFO info;
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_find_file(drive, name, &info) >= 0) {
        return 0;
    }
    return ((long)0xffffff05);
}

long vmsfs_findfirst(long drive, char *name)
{
    long index;
    long character;
    long found;
    unsigned char kind;
    struct dir_entry *entry;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    record->directory_cursor = 0;
    entry = vmsfs_dir_slot(drive, record->directory_cursor);
    found = 0;
    for (index = 0; index < record->media->user_blocks; index++, entry++) {
        kind = entry->kind;
        if (kind == 0x33 || kind == 0xcc) {
            found = 1;
            break;
        }
        record->directory_cursor++;
    }
    if (!found) {
        return ((long)0xffffff05);
    }
    for (character = 0; character < 12; character++) {
        name[character] = ((unsigned char *)entry)[character + 4];
    }
    name[12] = 0;
    record->directory_cursor++;
    return 0;
}

long vmsfs_findnext(long drive, char *name)
{
    long index;
    long character;
    long found;
    unsigned char kind;
    struct dir_entry *entry;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    entry = vmsfs_dir_slot(drive, record->directory_cursor);
    found = 0;
    for (index = record->directory_cursor; index < record->media->user_blocks;
         index++, entry++) {
        record->directory_cursor++;
        kind = entry->kind;
        if (kind == 0x33 || kind == 0xcc) {
            found = 1;
            break;
        }
    }
    if (!found) {
        return ((long)0xffffff05);
    }
    for (character = 0; character < 12; character++) {
        name[character] = ((unsigned char *)entry)[character + 4];
    }
    name[12] = 0;
    return 0;
}

long vmsfs_findfirst_ex(long drive, char *name, BUS_FILEINFO *output)
{
    long index;
    long character;
    long found;
    unsigned char kind;
    struct dir_entry *entry;
    VMS_DRIVE *record = &buVmsDrive[drive];
    VMS_DIRINFO info;
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    record->directory_cursor = 0;
    entry = vmsfs_dir_slot(drive, record->directory_cursor);
    found = 0;
    for (index = 0; index < record->media->user_blocks; index++, entry++) {
        kind = entry->kind;
        if (kind == 0x33 || kind == 0xcc) {
            found = 1;
            break;
        }
        record->directory_cursor++;
    }
    if (!found) {
        return ((long)0xffffff05);
    }
    for (character = 0; character < 12; character++) {
        name[character] = ((unsigned char *)entry)[character + 4];
    }
    name[12] = 0;
    record->directory_cursor++;
    vmsfs_unpack_entry(entry, &info);
    output->filesize = info.blocks * (record->media->last_byte + 1);
    output->blocks = info.blocks;
    output->type = info.kind;
    output->copyflag = info.copy;
    output->headerofs = info.header;
    if (info.kind == 0xcc) {
        output->type = 1;
    } else {
        output->type = 0;
    }
    vmsfs_unpack_time(&output->time, info.time);
    return 0;
}

long vmsfs_findnext_ex(long drive, char *name, BUS_FILEINFO *output)
{
    long index;
    long character;
    long found;
    unsigned char kind;
    struct dir_entry *entry;
    VMS_DRIVE *record = &buVmsDrive[drive];
    VMS_DIRINFO info;
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    entry = vmsfs_dir_slot(drive, record->directory_cursor);
    found = 0;
    for (index = record->directory_cursor; index < record->media->user_blocks;
         index++, entry++) {
        record->directory_cursor++;
        kind = entry->kind;
        if (kind == 0x33 || kind == 0xcc) {
            found = 1;
            break;
        }
    }
    if (!found) {
        return ((long)0xffffff05);
    }
    for (character = 0; character < 12; character++) {
        name[character] = ((unsigned char *)entry)[character + 4];
    }
    name[12] = 0;
    vmsfs_unpack_entry(entry, &info);
    output->filesize = info.blocks * (record->media->last_byte + 1);
    output->blocks = info.blocks;
    output->type = info.kind;
    output->copyflag = info.copy;
    output->headerofs = info.header;
    if (info.kind == 0xcc) {
        output->type = 1;
    } else {
        output->type = 0;
    }
    vmsfs_unpack_time(&output->time, info.time);
    return 0;
}

long vmsfs_drop_file(long drive, const char *name)
{
    long index;
    long result;
    long block;
    long next;
    long slot;
    struct dir_entry *entry;
    VMS_DIRINFO info;
    slot = vmsfs_find_file(drive, name, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    entry = vmsfs_dir_slot(drive, slot);
    if ((result = vmsfs_check_chain(drive, name)) == 0) {
        block = info.first_block;
        for (index = 0; index < info.blocks; index++) {
            next = vmsfs_fat_fetch(drive, block);
            vmsfs_fat_store(drive, block, 0xfffc);
            block = next;
        }
    }
    memset(entry, 0, sizeof(*entry));
    vmsfs_dir_mark_unsaved(drive, slot);
    return 0;
}

long vmsfs_fdelete(long drive, const char *name)
{
    long result;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][7]); };
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_check_name(drive, name) < 0) {
        return ((long)0xffffff0b);
    }
    if ((result = vmsfs_drop_file(drive, name)) < 0) {
        return result;
    }
    if ((result = vmsfs_flush_dir(drive)) < 0) {
        return result;
    }
    return vmsfs_write_fat(drive);
}

long vmsfs_fdelete_ex(long drive, const char **names, long count)
{
    long index;
    long result;
    long failed;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][17]); };
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    for (index = 0; index < count; index++) {
        if (vmsfs_check_name(drive, names[index]) < 0) {
            goto failed_delete;
        }
    }
    failed = 0;
    for (index = 0; index < count; index++) {
        if ((result = vmsfs_drop_file(drive, names[index])) < 0) {
            failed = 1;
        }
    }
    if ((result = vmsfs_flush_dir(drive)) < 0) {
        return result;
    }
    if ((result = vmsfs_write_fat(drive)) < 0) {
        return result;
    }
    if (failed == 0) goto success;
failed_delete:
    return ((long)0xffffff0a);
success:
    return 0;
}

long vmsfs_frename(long drive, const char *old_name, const char *new_name)
{
    long index;
    long slot;
    struct dir_entry *entry;
    VMS_DIRINFO info;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][8]); };
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_check_name(drive, old_name) < 0) {
        return ((long)0xffffff0b);
    }
    slot = vmsfs_find_file(drive, old_name, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    if (vmsfs_find_file(drive, new_name, &info) >= 0) {
        return ((long)0xffffff06);
    }
    entry = vmsfs_dir_slot(drive, slot);
    for (index = 0; index < 12; index++) {
        ((unsigned char *)entry)[index + 4] = new_name[index];
    }
    vmsfs_dir_mark_unsaved(drive, slot);
    return vmsfs_flush_dir(drive);
}

long vmsfs_fsettime(long drive, const char *name, const BUS_TIME *time)
{
    long index;
    long slot;
    struct dir_entry *entry;
    unsigned char disk_time[8];
    VMS_DIRINFO info;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][10]); };
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_check_name(drive, name) < 0) {
        return ((long)0xffffff0b);
    }
    slot = vmsfs_find_file(drive, name, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    entry = vmsfs_dir_slot(drive, slot);
    vmsfs_pack_time(disk_time, time);
    for (index = 0; index < 8; index++) {
        ((unsigned char *)entry)[index + 16] = disk_time[index];
    }
    vmsfs_dir_mark_unsaved(drive, slot);
    return vmsfs_flush_dir(drive);
}

long vmsfs_fgettime(long drive, const char *name, BUS_TIME *time)
{
    long index;
    long slot;
    struct dir_entry *entry;
    VMS_DIRINFO info;
    unsigned char disk_time[8];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_check_name(drive, name) < 0) {
        return ((long)0xffffff0b);
    }
    slot = vmsfs_find_file(drive, name, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    entry = vmsfs_dir_slot(drive, slot);
    for (index = 0; index < 8; index++) {
        disk_time[index] = ((unsigned char *)entry)[index + 16];
    }
    vmsfs_unpack_time(time, disk_time);
    return 0;
}

long vmsfs_fsetattr(long drive, const char *name, unsigned short header_offset,
                      unsigned char copy_flag)
{
    long unused_local;
    long slot;
    struct dir_entry *entry;
    VMS_DIRINFO info;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][10]); };
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_check_name(drive, name) < 0) {
        return ((long)0xffffff0b);
    }
    slot = vmsfs_find_file(drive, name, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    entry = vmsfs_dir_slot(drive, slot);
    if (buEnableHeaderOffset) {
        _vm->write_word(entry, 26, header_offset);
    }
    entry->copy = copy_flag;
    vmsfs_dir_mark_unsaved(drive, slot);
    return vmsfs_flush_dir(drive);
}

long vmsfs_fgetsize(long drive, const char *name)
{
    long slot;
    VMS_DIRINFO info;
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (vmsfs_check_name(drive, name) < 0) {
        return ((long)0xffffff0b);
    }
    slot = vmsfs_find_file(drive, name, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    return info.blocks;
}

long vmsfs_xfind(long drive, char *name)
{
    long index;
    long slot;
    VMS_DIRINFO info;
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    slot = vmsfs_find_exec_file(drive, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    for (index = 0; index < 12; index++) {
        name[index] = info.name[index];
    }
    name[12] = 0;
    return 0;
}

long vmsfs_isformat(long drive)
{
    long index;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    for (index = 0; index < 16; index++) {
        if (record->system_cache[index] != 0x55) {
            record->fat_cached = 0;
            record->directory_cached = 0;
            return ((long)0xffffff03);
        }
    }
    if (buIllegalFormat[drive]) {
        return ((long)0xffffff03);
    }
    return 0;
}

long vmsfs_getvolume(long drive, char *output)
{
    long index;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    for (index = 0; index < 32; index++) {
        *output++ = record->system_cache[index + 16];
    }
    return 0;
}

long vmsfs_setvolume(long drive, const char *label)
{
    long index;
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    for (index = 0; index < 32; index++) {
        record->system_cache[index + 16] = 0;
    }
    for (index = 0; index < 32; index++) {
        record->system_cache[index + 16] = *label++;
    }
    return vmsfs_write_system_block(drive);
}

/* vmsfs_stat */
long vmsfs_stat(void)
{
    return 0;
}

long vmsfs_first_used_block(long drive)
{
    long index;
    long value;
    VMS_DRIVE *record = &buVmsDrive[drive];
    for (index = 0; index < record->media->user_blocks; index++) {
        value = _vm->read_word(record->fat_cache, index * 2);
        switch (value) {
        case 0xfffc:
        case 0xffff:
            break;
        default:
            return index;
        }
    }
    return -1;
}

long vmsfs_last_free_block(long drive, long first)
{
    long index;
    VMS_DRIVE *record = &buVmsDrive[drive];
    for (index = record->media->user_blocks - 1; index >= first; index--) {
        if (_vm->read_word(record->fat_cache, index * 2) ==
            0xfffc) {
            return index;
        }
    }
    return -1;
}

VMS_DIRENTRY *vmsfs_entry_starting_at(long drive, long block)
{
    long index;
    unsigned char kind;
    struct dir_entry *entry;
    VMS_DRIVE *record = &buVmsDrive[drive];
    entry = (struct dir_entry *)record->directory_cache;
    for (index = 0; index < record->media->user_blocks; index++, entry++) {
        kind = entry->kind;
        if (kind != 0) {
            if (_vm->read_word(entry, 2) == block) {
                return entry;
            }
        }
    }
    return ((void *)0);
}

long vmsfs_check_links(long drive)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    long index;
    long value;
    for (index = 0; index < record->media->last_block + 1; index++) {
        value = vmsfs_fat_fetch(drive, index);
        switch (value) {
        case 0xfffc:
        case 0xffff:
        case 0xfffa:
            break;
        default:
            if (index < record->media->user_blocks) {
                if (value >= record->media->user_blocks) {
                    return -1;
                }
            } else {
                if (value >= record->media->last_block + 1) {
                    return -1;
                }
            }
            break;
        }
    }
    return 0;
}

long vmsfs_xdefrag(long drive, void *buffer)
{
    long index;
    long result;
    long free_block;
    long used_block;
    long previous;
    char executable_name[16];
    VMS_DRIVE *record = &buVmsDrive[drive];
    struct dir_entry *entry;
    if (!buVmsDrive[drive].enabled) {
        return ((long)0xffffff01);
    }
    if (!vmsio_isready(drive)) {
        vmsfs_unmount(drive);
        return ((long)0xffffff01);
    }
    if (!vmsio_ismount(drive)) {
        return ((long)0xffffff01);
    }
    if (!buVmsDrive[drive].mounted) {
        return ((long)0xffffff01);
    }
    if (buIsFormat(drive) < 0) {
        return ((long)0xffffff03);
    }
    if (!record->media->exec_blocks) {
        return ((long)0xffffff0b);
    }
    result = vmsfs_xfind(drive, executable_name);
    if (result == 0) {
        return ((long)0xffffff0b);
    }
    if (vmsfs_check_links(drive) < 0) {
        return ((long)0xffffff0b);
    }
    for (;;) {
        used_block = vmsfs_first_used_block(drive);
        if (used_block < 0) {
            break;
        }
        free_block = vmsfs_last_free_block(drive, used_block + 1);
        if (free_block < 0) {
            break;
        }
        result = vmsfs_read_retry(drive, used_block, buffer);
        if (result < 0) {
            return result;
        }
        result = vmsfs_write_retry(drive, free_block, buffer);
        if (result < 0) {
            return result;
        }
        previous = vmsfs_fat_find_user(drive, used_block);
        if (previous > 0) {
            vmsfs_fat_store(drive, previous, free_block);
        } else {
            entry = vmsfs_entry_starting_at(drive, used_block);
            _vm->write_word(entry, 2, free_block);
        }
        vmsfs_fat_store(drive, free_block, vmsfs_fat_fetch(drive, used_block));
        vmsfs_fat_store(drive, used_block, 0xfffc);
    }
    for (index = 0; index < 256; index++) {
        record->dir_unsaved[index] = 1;
    }
    if ((result = vmsfs_flush_dir(drive)) < 0) {
        goto restore_lock;
    }
    result = vmsfs_write_fat(drive);
restore_lock:
    return result;
}

long vmsfs_cache_dir(long drive)
{
    long index;
    long result;
    long count;
    unsigned short block;
    unsigned short next;
    VMS_DRIVE *record = &buVmsDrive[drive];
    count = record->media->directory_blocks;
    block = record->media->directory_block;
    for (index = 0; index < count; index++) {
        result = vmsfs_read_retry(drive, block,
                                       record->directory_cache +
                                           (index * 512));
        if (result < 0) {
            return result;
        }
        next = vmsfs_fat_fetch(drive, block);
        if (next == 0xfffa) {
            break;
        }
        block = next;
    }
    return 0;
}

long vmsfs_rechain_dir(long drive)
{
    unsigned short block;
    unsigned short next;
    unsigned short first;
    long index;
    long result;
    long count;
    VMS_DRIVE *record = &buVmsDrive[drive];
    first = record->media->directory_block;
    count = record->media->directory_blocks;
    block = first;
    for (index = 0; index < count; index++) {
        next = vmsfs_fat_fetch(drive, block);
        vmsfs_fat_store(drive, block, 0xfffc);
        if (next == 0xfffa) {
            break;
        }
        if (next == 0xfffc) {
            break;
        }
        block = next;
    }
    block = first;
    for (index = 0; index < count; index++) {
        while (1) {
            result = vmsfs_write_retry(drive, block,
                                       record->directory_cache +
                                           (index * 512));
            if (result == 0) {
                break;
            }
            if (result == ((long)0xffffff01)) {
                return result;
            }
            vmsfs_fat_store(drive, block, 0xffff);
            block = vmsfs_fat_find_system(drive, 0xfffc);
        }
        if (index == 0) {
            first = block;
        }
        vmsfs_fat_store(drive, block, 0xfffa);
        if (index != count - 1) {
            next = vmsfs_fat_find_system(drive, 0xfffc);
            vmsfs_fat_store(drive, block, next);
            block = next;
        }
    }
    if (first != record->media->directory_block) {
        _vm->write_word(record->system_cache, 74, first);
        vmsfs_write_fat(drive);
        vmsfs_write_system_block(drive);
    }
    return 0;
}

long vmsfs_flush_dir(long drive)
{
    long block;
    long next;
    long previous;
    long replacement;
    unsigned short first;
    long index;
    long result;
    long count;
    long moved;
    VMS_DRIVE *record = &buVmsDrive[drive];
    first = record->media->directory_block;
    count = record->media->directory_blocks;
    block = first;
    moved = 0;
    for (index = 0; index < count; index++) {
        if (record->dir_unsaved[index]) {
            while (1) {
                result = vmsfs_write_retry(drive, block,
                                           record->directory_cache +
                                               (index * 512));
                if (result == 0) {
                    next = vmsfs_fat_fetch(drive, block);
                    break;
                }
                if (result == ((long)0xffffff01)) {
                    return result;
                }
                moved = 1;
                next = vmsfs_fat_fetch(drive, block);
                vmsfs_fat_store(drive, block, 0xffff);
                replacement = vmsfs_fat_find_system(drive, 0xfffc);
                if (replacement < 0) {
                    return ((long)0xffffff04);
                }
                vmsfs_fat_store(drive, replacement, next);
                if (index == 0) {
                    _vm->write_word(record->system_cache, 74,
                                    replacement);
                } else {
                    vmsfs_fat_store(drive, previous, replacement);
                }
                previous = block;
                block = replacement;
            }
            previous = block;
            block = next;
            record->dir_unsaved[index] = 0;
        } else {
            next = vmsfs_fat_fetch(drive, block);
            previous = block;
            block = next;
        }
    }
    if (moved) {
        result = vmsfs_write_fat(drive);
        if (result < 0) {
            return result;
        }
        result = vmsfs_write_system_block(drive);
        if (result < 0) {
            return result;
        }
    }
    return 0;
}

long vmsfs_name_length(const char *name)
{
    long index;
    long length;
    length = 0;
    for (index = 0; index < 12; index++, name++) {
        if (*name) {
            length++;
        } else {
            break;
        }
    }
    return length;
}

long vmsfs_name_equal(const char *first, const char *second)
{
    long index;
    long first_length;
    long second_length;
    first_length = vmsfs_name_length(first);
    second_length = vmsfs_name_length(second);
    if (first_length != second_length) {
        return 0;
    }
    for (index = 0; index < first_length; index++) {
        if (first[index] != second[index]) {
            return 0;
        }
    }
    return 1;
}

void vmsfs_unpack_entry(struct dir_entry *entry, VMS_DIRINFO *output)
{
    long index;
    output->kind = entry->kind;
    for (index = 0; index < 12; index++) {
        output->name[index] = entry->name[index];
    }
    output->name[12] = 0;
    for (index = 0; index < 8; index++) {
        output->time[index] = *((unsigned char *)entry + index + 16);
    }
    output->first_block = _vm->read_word(entry, 2);
    output->blocks = _vm->read_word(entry, 24);
    output->copy = ((unsigned char *)entry)[1];
    output->header = _vm->read_word(entry, 26);
}

long vmsfs_find_file(long drive, const char *name, VMS_DIRINFO *output)
{
    long index;
    unsigned char kind;
    struct dir_entry *entry;
    VMS_DRIVE *record = &buVmsDrive[drive];
    entry = (struct dir_entry *)record->directory_cache;
    for (index = 0; index < record->media->user_blocks; index++, entry++) {
        kind = entry->kind;
        switch (kind) {
        case 0x33:
        case 0xcc:
            if (vmsfs_name_equal(name, entry->name)) {
                vmsfs_unpack_entry(entry, output);
                return index;
            }
            break;
        case 0:
            break;
        default:
            break;
        }
    }
    return -1;
}

long vmsfs_find_exec_file(long drive, VMS_DIRINFO *output)
{
    long index;
    unsigned char kind;
    struct dir_entry *entry;
    VMS_DRIVE *record = &buVmsDrive[drive];
    entry = (struct dir_entry *)record->directory_cache;
    for (index = 0; index < record->media->user_blocks; index++, entry++) {
        kind = entry->kind;
        if (kind == 0xcc) {
            vmsfs_unpack_entry(entry, output);
            return index;
        }
    }
    return -1;
}

long vmsfs_find_free_slot(long drive)
{
    long index;
    unsigned char kind;
    struct dir_entry *entry;
    VMS_DRIVE *record = &buVmsDrive[drive];
    entry = (struct dir_entry *)record->directory_cache;
    for (index = 0; index < record->media->user_blocks; index++, entry++) {
        kind = entry->kind;
        if (kind == 0) {
            return index;
        }
    }
    return -1;
}

long vmsfs_read_system_block(long drive)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    return vmsfs_read_retry(drive, record->media->system_block,
                            record->system_cache);
}

long vmsfs_write_system_block(long drive)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    return vmsfs_write_retry(drive, record->media->system_block,
                             record->system_cache);
}

long vmsfs_read_fat(long drive)
{
    long index;
    long result;
    long count;
    VMS_DRIVE *record = &buVmsDrive[drive];
    count = record->media->fat_blocks;
    for (index = 0; index < count; index++) {
        result = vmsfs_read_retry(drive, record->media->fat_block + index,
                                       record->fat_cache +
                                           (index * 512));
        if (result < 0) {
            return result;
        }
    }
    return 0;
}

long vmsfs_write_fat_once(long drive)
{
    long index;
    long result;
    long count;
    VMS_DRIVE *record = &buVmsDrive[drive];
    count = record->media->fat_blocks;
    for (index = 0; index < count; index++) {
        result = vmsfs_write_retry(drive, record->media->fat_block + index,
                                        record->fat_cache +
                                            (index * 512));
        if (result < 0) {
            vmsfs_fat_store(drive, record->media->fat_block + index, 0xffff);
            return result;
        }
        vmsfs_fat_store(drive, record->media->fat_block + index, 0xfffa);
    }
    return 0;
}

long vmsfs_find_fat_run(long drive)
{
    long index;
    long first;
    long last;
    long found;
    long count;
    VMS_DRIVE *record = &buVmsDrive[drive];
    first = record->media->extra_block;
    last = record->media->extra_block + record->media->extra_blocks - 1;
    count = record->media->fat_blocks;
    while (1) {
        found = vmsfs_fat_find_in(drive, 0xfffc, first, last);
        if (found < 0) {
            return -1;
        }
        for (index = 0; index < count; index++) {
            if (vmsfs_fat_fetch(drive, found - index) != 0xfffc) {
                last = found - index - 1;
                break;
            }
        }
        if (index == count) {
            return found - count + 1;
        }
    }
}

long vmsfs_write_fat(long drive)
{
    long index;
    long result;
    long replacement;
    long moved;
    VMS_DRIVE *record = &buVmsDrive[drive];
    moved = 0;
    while (1) {
        result = vmsfs_write_fat_once(drive);
        switch (result) {
        case ((long)0xffffff01):
            return ((long)0xffffff01);
        case ((long)0xffffff40):
            replacement = vmsfs_find_fat_run(drive);
            if (replacement < 0) {
                return ((long)0xffffff40);
            }
            record->media->fat_block = replacement;
            _vm->write_word(record->system_cache, 70, replacement);
            for (index = 0; index < record->media->fat_blocks; index++) {
                vmsfs_fat_store(drive, record->media->fat_block + index, 0xfffa);
            }
            moved = 1;
            break;
        case 0:
        default:
            if (moved) {
                vmsfs_write_system_block(drive);
            }
            return 0;
        }
    }
}

long vmsfs_fat_find_user(long drive, unsigned short value)
{
    long index;
    long count;
    VMS_DRIVE *record = &buVmsDrive[drive];
    count = record->media->user_blocks;
    for (index = count - 1; index >= 0; index--) {
        if (_vm->read_word(record->fat_cache, index * 2) ==
            value) {
            return index;
        }
    }
    return -1;
}

long vmsfs_find_free_block(long drive)
{
    long index;
    while (1) {
        index = vmsfs_fat_find_user(drive, 0xfffc);
        if (index < 0) {
            return -1;
        }
        if (vmsfs_unclaimed_block(drive, index) < 0) {
            vmsfs_fat_store(drive, index, 0xfffa);
        } else {
            break;
        }
    }
    return index;
}

long vmsfs_unclaimed_block(long drive, unsigned short block)
{
    struct dir_entry *entry;
    unsigned short first_block;
    long kind;
    long index;
    VMS_DRIVE *record = &buVmsDrive[drive];
    for (index = 0; index < record->media->user_blocks; index++) {
        entry = vmsfs_dir_slot(drive, index);
        kind = entry->kind;
        if (kind == 0x33 || kind == 0xcc) {
            first_block = _vm->read_word(entry, 2);
            if (block == first_block) {
                return -1;
            }
        }
    }
    return block;
}

void vmsfs_fat_store(long drive, long index, unsigned short value)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    if (index > record->media->last_block) {
        return;
    }
    _vm->write_word(record->fat_cache, index * 2, value);
}

unsigned short vmsfs_fat_fetch(long drive, long index)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    return _vm->read_word(record->fat_cache, index * 2);
}

long vmsfs_load_caches(long drive)
{
    long result;
    VMS_DRIVE *record = &buVmsDrive[drive];
    buIllegalFormat[drive] = 0;
    if (!record->system_cached) {
        if ((result = vmsfs_read_system_block(drive)) < 0) {
            return result;
        }
    }
    if ((result = vmsfs_isformat(drive)) < 0) {
        return 0;
    }
    if (!record->fat_cached) {
        if ((result = vmsfs_read_fat(drive)) < 0) {
            if (result == ((long)0xffff0000)) {
                buIllegalFormat[drive] = 1;
                return 0;
            } else {
                return result;
            }
            return result;
        }
    }
    if (!record->directory_cached) {
        if ((result = vmsfs_cache_dir(drive)) < 0) {
            if (result == ((long)0xffff0000)) {
                buIllegalFormat[drive] = 1;
                return 0;
            } else {
                return result;
            }
        }
    }
    record->system_cached = 1;
    record->fat_cached = 1;
    record->directory_cached = 1;
    return 0;
}

VMS_DIRENTRY *vmsfs_dir_slot(long drive, long index)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    return (struct dir_entry *)record->directory_cache + index;
}

void vmsfs_dir_mark_unsaved(long drive, long index)
{
    VMS_DRIVE *record = &buVmsDrive[drive];
    record->dir_unsaved[index >> 4] = 1;
}

BU_FILE * vmsfs_alloc_file()
{
    long index;
    BU_FILE *file = files;
    for (index = 0; index < file_limit; index++, file++) {
        if (!file->open) {
            file->open = 1;
            file->index = index;
            return file;
        }
    }
    vmsfs_file_lookup_status = ((long)0xffffff07);
    return ((void *)0);
}

void vmsfs_free_file(BU_FILE *file)
{
    memset(file, 0, sizeof(*file));
}

long vmsfs_check_name()
{
    return 0;
}

long vmsfs_check_chain(long drive, const char *name)
{
    long index;
    long block;
    long next;
    long slot;
    struct dir_entry
        *entry;
    VMS_DIRINFO info;
    VMS_DRIVE *record = &buVmsDrive[drive];
    slot = vmsfs_find_file(drive, name, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    entry = vmsfs_dir_slot(drive, slot);
    block = info.first_block;
    if (block >= record->media->user_blocks) {
        return ((long)0xffffff41);
    }
    for (index = 0; index < info.blocks; index++) {
        next = vmsfs_fat_fetch(drive, block);
        if (index == info.blocks - 1) {
            if (next != 0xfffa) {
                return ((long)0xffffff41);
            }
        } else {
            if (next == block) {
                return ((long)0xffffff41);
            }
            if (next == 0xfffa) {
                return ((long)0xffffff41);
            }
            if (next == 0xfffc) {
                return ((long)0xffffff41);
            }
            if (next == 0xffff) {
                return ((long)0xffffff41);
            }
            if (next >= record->media->user_blocks) {
                return ((long)0xffffff41);
            }
        }
        block = next;
    }
    return 0;
}

unsigned char vmsfs_pack_bcd(unsigned long value)
{
    unsigned long tens;
    unsigned long units;
    tens = value / 10;
    units = value % 10;
    return (tens * 16) + units;
}

unsigned short vmsfs_unpack_bcd(unsigned long value)
{
    long tens;
    long units;
    tens = value >> 4;
    units = value & 15;
    return (tens * 10) + units;
}

void vmsfs_pack_time(unsigned char *output, const BUS_TIME *time)
{
    extern const unsigned char disk_weekday[8];
    *output++ = vmsfs_pack_bcd(time->year / 100);
    *output++ = vmsfs_pack_bcd(time->year % 100);
    *output++ = vmsfs_pack_bcd(time->month);
    *output++ = vmsfs_pack_bcd(time->day);
    *output++ = vmsfs_pack_bcd(time->hour);
    *output++ = vmsfs_pack_bcd(time->minute);
    *output++ = vmsfs_pack_bcd(time->second);
    *output++ = disk_weekday[time->dayofweek & 7];
}

void vmsfs_unpack_time(BUS_TIME *time, const unsigned char *input)
{
    extern const unsigned char api_weekday[8];
    time->year = (vmsfs_unpack_bcd(input[0]) * 100) + vmsfs_unpack_bcd(input[1]);
    time->month = vmsfs_unpack_bcd(input[2]);
    time->day = vmsfs_unpack_bcd(input[3]);
    time->hour = vmsfs_unpack_bcd(input[4]);
    time->minute = vmsfs_unpack_bcd(input[5]);
    time->second = vmsfs_unpack_bcd(input[6]);
    time->dayofweek = api_weekday[input[7] & 7];
}

long vms_validate_media_layout(VMS_DRIVE *record)
{
    VMS_MEDIA *media = record->media;
    if (media->last_block < 1 || media->last_block > 2047) {
        return -1;
    }
    if (media->last_block != media->system_block) {
        return -1;
    }
    if (media->fat_block < 0 || media->fat_block >= media->last_block) {
        return -1;
    }
    if (media->directory_block < 0 ||
        media->directory_block >= media->last_block) {
        return -1;
    }
    if (media->exec_block < 0 || media->exec_block > media->last_block) {
        return -1;
    }
    if (media->exec_blocks < 0 || media->exec_blocks > media->last_block) {
        return -1;
    }
    if (_vm->separate_workspaces == 0) {
        if (record->fat_capacity < media->fat_blocks) {
            return -1;
        }
        if (record->directory_capacity < media->directory_blocks) {
            return -1;
        }
    }
    switch (media->last_block) {
    case 255:
        record->capacity_class = 0;
        break;
    case 511:
        record->capacity_class = 1;
        break;
    case 1023:
        record->capacity_class = 2;
        break;
    case 2047:
        record->capacity_class = 3;
        break;
    default:
        return -1;
    }
    return 0;
}

long vmsfs_read_disk_image(long drive, void *buffer)
{
    long index;
    long result;
    char *cursor;
    VMS_DRIVE *record = &buVmsDrive[drive];
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][15]); };
    for (index = 0; index < record->media->last_block + 1; index++) {
        result = vmsfs_read_retry(drive, index, cursor);
        if (result < 0) {
            return result;
        }
        cursor += 512;
    }
    return 0;
}

long vmsfs_write_disk_image(long drive, const void *buffer)
{
    long index;
    long result;
    const char *cursor;
    VMS_DRIVE *record = &buVmsDrive[drive];
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (buProgMaxTbl[progress_record->capacity_class][16]); };
    for (index = 0; index < record->media->last_block + 1; index++) {
        result = vmsfs_write_retry(drive, index, cursor);
        if (result < 0) {
            return result;
        }
        cursor += 512;
    }
    return 0;
}

long vmsfs_load_file(long drive, const char *name, void *buffer,
                       unsigned long block_count)
{
    unsigned long index;
    long result;
    long file_blocks;
    unsigned char *cursor;
    BU_FILE *file;
    if (!block_count) {
        file_blocks = vmsfs_fgetsize(drive, name);
        if (file_blocks < 0) {
            return file_blocks;
        }
        block_count = file_blocks;
    }
    result = vmsfs_fopen(drive, name, &file);
    if (result < 0) {
        return result;
    }
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (block_count); };
    for (index = 0; index < block_count; index++) {
        result = vmsfs_fread1(file, cursor);
        if (result < 0) {
            goto close_file;
        }
        cursor += 512;
    }
    result = 0;
close_file:
    vmsfs_fclose(file, 0);
    return result;
}

long vmsfs_save_file(long drive, const char *name, const void *buffer,
                       unsigned long block_count, BUS_TIME *timestamp, long flags)
{
    unsigned long index;
    long result;
    long free_blocks;
    long replaced_blocks;
    long verify_requested;
    const unsigned char *cursor;
    BU_FILE *file;
    free_blocks = vmsfs_diskfree(drive, 0);
    replaced_blocks = vmsfs_fgetsize(drive, name);
    if (replaced_blocks > 0) {
        free_blocks += replaced_blocks;
    }
    if (free_blocks < 0) {
        return free_blocks;
    }
    if ((unsigned long)free_blocks < block_count) {
        return ((long)0xffffff04);
    }
    verify_requested = flags & 0x80000000;
    if (verify_requested) {
        return vmsfs_save_file_verify(drive, name, buffer, block_count,
                                      timestamp, flags);
    }
    result = vmsfs_fcreate(drive, name, timestamp, &file);
    if (result < 0) {
        return result;
    }
    file->copy = flags;
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (block_count + buProgMaxTbl[progress_record->capacity_class][12]); };
    for (index = 0; index < block_count; index++) {
        result = vmsfs_fwrite1(file, cursor);
        if (result < 0) {
            goto close_file;
        }
        cursor += 512;
    }
    result = 0;
close_file:
    vmsfs_fclose(file, 0);
    return result;
}

long vmsfs_save_file_verify(long drive, const char *name,
                              const void *buffer, unsigned long block_count,
                              BUS_TIME *timestamp, long flags)
{
    unsigned long index;
    const unsigned char *verify_buffer;
    long result;
    const unsigned char *cursor;
    const unsigned char *compare_cursor;
    BU_FILE *file;
    result = vmsfs_fcreate(drive, name, timestamp, &file);
    if (result < 0) {
        return result;
    }
    file->copy = flags;
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = ((block_count * 2) + buProgMaxTbl[progress_record->capacity_class][12]); };
    for (index = 0; index < block_count; index++) {
        result = vmsfs_fwrite1(file, cursor);
        if (result < 0) {
            goto close_file;
        }
        cursor += 512;
    }
    vmsfs_fclose(file, 0);
    result = vmsfs_fopen(drive, name, &file);
    if (result < 0) {
        return result;
    }
    compare_cursor = buffer;
    for (index = 0, verify_buffer = (const unsigned char *)_vms_verify_buf[drive]; index < block_count; index++) {
        result = vmsfs_fread1(file, (void *)verify_buffer);
        if (result < 0) {
            goto close_file;
        }
        if (vmsfs_memcmp((const unsigned char *)_vms_verify_buf[drive], compare_cursor)) {
            result = ((long)0xffffff10);
            goto close_file;
        }
        compare_cursor += 512;
    }
    result = 0;
close_file:
    vmsfs_fclose(file, 0);
    return result;
}

long vmsfs_save_exec_file(long drive, const char *name, const void *buffer,
                            unsigned long block_count, BUS_TIME *timestamp,
                            long flags)
{
    unsigned long index;
    long result;
    long free_blocks;
    long verify_requested;
    const unsigned char *cursor;
    BU_FILE *file;
    free_blocks = vmsfs_diskfree(drive, 1);
    if (free_blocks < 0) {
        return free_blocks;
    }
    if ((unsigned long)free_blocks < block_count) {
        return ((long)0xffffff04);
    }
    verify_requested = flags & 0x80000000;
    if (verify_requested) {
        return vmsfs_save_exec_file_verify(drive, name, buffer, block_count,
                                           timestamp, flags);
    }
    result = vmsfs_xcreate(drive, name, timestamp, &file);
    if (result < 0) {
        return result;
    }
    file->copy = flags;
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (block_count + buProgMaxTbl[progress_record->capacity_class][12]); };
    for (index = 0; index < block_count; index++) {
        result = vmsfs_xwrite1(file, cursor);
        if (result < 0) {
            goto close_file;
        }
        cursor += 512;
    }
    result = 0;
close_file:
    vmsfs_fclose(file, 0);
    return result;
}

long vmsfs_save_exec_file_verify(long drive, const char *name,
                                   const void *buffer, unsigned long block_count,
                                   BUS_TIME *timestamp, long flags)
{
    unsigned long index;
    const unsigned char *verify_buffer;
    long result;
    const unsigned char *cursor;
    const unsigned char *compare_cursor;
    BU_FILE *file;
    result = vmsfs_xcreate(drive, name, timestamp, &file);
    if (result < 0) {
        return result;
    }
    file->copy = flags;
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = ((block_count * 2) + buProgMaxTbl[progress_record->capacity_class][12]); };
    for (index = 0; index < block_count; index++) {
        result = vmsfs_xwrite1(file, cursor);
        if (result < 0) {
            goto close_file;
        }
        cursor += 512;
    }
    vmsfs_fclose(file, 0);
    result = vmsfs_fopen(drive, name, &file);
    if (result < 0) {
        return result;
    }
    compare_cursor = buffer;
    for (index = 0, verify_buffer = (const unsigned char *)_vms_verify_buf[drive]; index < block_count; index++) {
        result = vmsfs_fread1(file, (void *)verify_buffer);
        if (result < 0) {
            goto close_file;
        }
        if (vmsfs_memcmp((const unsigned char *)_vms_verify_buf[drive], compare_cursor)) {
            result = ((long)0xffffff10);
            goto close_file;
        }
        compare_cursor += 512;
    }
    result = 0;
close_file:
    vmsfs_fclose(file, 0);
    return result;
}

long vmsfs_fseek(BU_FILE *file, unsigned long count, long origin)
{
    long block;
    long drive;
    unsigned long index;
    drive = file->drive;
    file->next_block = file->first_block;
    for (index = 0; index < count; index++) {
        if (file->next_block == 0xfffa) {
            if (file->remaining_blocks == 0) {
                return 0;
            } else {
                return ((long)0xffff0000);
            }
        }
        if (file->remaining_blocks == 0) {
            return ((long)0xffff0000);
        }
        block = file->next_block;
        file->next_block = vmsfs_fat_fetch(drive, block);
        file->remaining_blocks--;
    }
    return file->remaining_blocks;
}

long vmsfs_load_file_ex(long drive, const char *name, void *buffer,
                          unsigned long first_block, unsigned long block_count)
{
    unsigned long index;
    long result;
    long file_blocks;
    unsigned char *cursor;
    BU_FILE *file;
    if (!block_count) {
        file_blocks = vmsfs_fgetsize(drive, name);
        if (file_blocks < 0) {
            return file_blocks;
        }
        block_count = file_blocks - first_block;
    }
    result = vmsfs_fopen(drive, name, &file);
    if (result < 0) {
        return result;
    }
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (block_count); };
    vmsfs_fseek(file, first_block, 0);
    for (index = 0; index < block_count; index++) {
        result = vmsfs_fread1(file, cursor);
        if (result < 0) {
            goto close_file;
        }
        cursor += 512;
    }
    result = 0;
close_file:
    vmsfs_fclose(file, 0);
    return result;
}

long vmsfs_scanfile(long drive, const char *name, unsigned short *chain)
{
    long index;
    long result;
    long block;
    long next_block;
    long slot;
    struct dir_entry
        *entry;
    VMS_DIRINFO info;
    slot = vmsfs_find_file(drive, name, &info);
    if (slot < 0) {
        return ((long)0xffffff05);
    }
    entry = vmsfs_dir_slot(drive, slot);
    block = info.first_block;
    *chain++ = block;
    for (index = 0; index < info.blocks; index++) {
        next_block = vmsfs_fat_fetch(drive, block);
        block = next_block;
        *chain++ = block;
    }
    if ((result = vmsfs_check_chain(drive, name)) < 0) {
        return result;
    }
    return slot;
}

long vmsfs_rewrite_exec_file(long drive, const char *name,
                               const void *buffer, unsigned long first_block,
                               unsigned long block_count)
{
    long index;
    long result;
    const unsigned char *cursor;
    VMS_DRIVE *record = &buVmsDrive[drive];
    BUS_FILEINFO info;
    cursor = buffer;
    { VMS_DRIVE *progress_record = &buVmsDrive[drive]; progress_record->progress_done = 1, progress_record->progress_total = (block_count); };
    result = vmsfs_fgetinfo(drive, name, &info);
    if (result < 0) {
        return result;
    }
    if (info.type != 1) {
        return ((long)0xffffff0b);
    }
    if (first_block >= info.blocks) {
        return ((long)0xffffff00);
    }
    if (block_count > info.blocks) {
        return ((long)0xffffff00);
    }
    if (first_block + block_count > info.blocks) {
        return ((long)0xffffff00);
    }
    if ((result = vmsfs_check_chain(drive, name)) < 0) {
        return result;
    }
    for (index = 0; (unsigned long)index < block_count; index++) {
        result = vmsfs_write_retry(drive, first_block + index, cursor);
        if (result < 0) {
            return result;
        }
        cursor += 512;
    }
    return 0;
}
