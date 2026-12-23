/* @unit 8c241860-8c241e20 @fill 00 @shc 5.1r08 -noextra */
typedef struct {
    unsigned char on;
    unsigned char old;
    unsigned char connect;
    unsigned char remove;
    unsigned char response;
    unsigned char dst_ap;
    unsigned char src_ap;
    unsigned char datasize;
    void *recvdata;
    long errcode;
    unsigned long reserved[2];
} KDS_DEVICE;
typedef struct {
    unsigned long function;
    unsigned char fd[3][4];
    unsigned char is_root;
    unsigned char area_code;
    unsigned char connector_dir[2];
    char product_name[32];
    char license[64];
    unsigned short stdby_pow;
    unsigned short max_pow;
} KDS_DEVICEINFO;
typedef struct {
    unsigned short partition;
    unsigned short blocksize;
    unsigned short writecount;
    unsigned short readcount;
    unsigned short removable;
    unsigned short reserved;
} KDS_STORAGEINFO;
const KDS_DEVICEINFO *kdGetDeviceInfo(long device);
const KDS_DEVICE *kdGetDevice(long device);
long kdGetStatus(long device, long seqno);
long kdIsChanged(long device);
void kdRecognizeChanged(long device);
long kdSetGetMediaInfo(long device, long func, long pt);
long kdSetBlockRead(long device, long func, long pt, long phase,
                      long block);
long kdSetBlockWrite(long device, long func, long pt, long phase,
                       long block, const void *src, long size);
long kdSetGetLastError(long device, long func, long pt, long phase,
                         long block);
long kdDevGetStorageInfo(KDS_STORAGEINFO *sinfo, const KDS_DEVICEINFO *info);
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
void vmsio_init(void);
void vmsio_exit(void);
long vmsio_get_media_info(long drive, VMS_MEDIA *media);
long vmsio_block_read(long drive, long block, void *buffer);
long vmsio_block_write(long drive, long block, const void *buffer);
void vmsfb_sleep(void);
long vmsfs_memcmp(const unsigned char *first, const unsigned char *second);
void vmsfs_memcpyl(void *destination, const void *source, long bytes);
extern const long vmsio_drive_devices[8];
extern long (*vmsio_sim_error)(long drive, long block, unsigned char *response,
                          long *error);

void vmsio_init(void)
{
    vmsio_sim_error = ((void *)0);
}

void vmsio_exit(void)
{
}

long vmsio_get_media_info(long drive, VMS_MEDIA *media)
{
    long device;
    long sequence;
    const KDS_DEVICE *state;
    const KDS_DEVICEINFO *info;
    KDS_STORAGEINFO storage;
    unsigned char *data;
    device = vmsio_drive_devices[drive];
    state = kdGetDevice(device);
    info = kdGetDeviceInfo(device);
    if (!state->on) {
        goto absent;
    }
    if (!(info->function & 0x00000002)) {
        goto absent;
    }
    kdRecognizeChanged(device);
retry:
    for (;;) {
        state = kdGetDevice(device);
        sequence = kdSetGetMediaInfo(device, 0x00000002, 0);
        if (sequence >= 0) {
            break;
        }
        vmsfb_sleep();
    }
    for (;;) {
        if (kdGetStatus(device, sequence)) {
            break;
        }
        vmsfb_sleep();
    }
    state = kdGetDevice(device);
    if (kdIsChanged(device)) {
        vmsfb_sleep();
        return ((long)0xffffff30);
    }
    data = (unsigned char *)state->recvdata + 8;
    switch (state->response) {
    case 0x08:
        break;
    case 0xfc:
        goto retry;
    default:
        return ((long)0xffffff01);
    }
    media->last_block = _vm->read_word(data, ((64) - 64));
    media->partition = _vm->read_word(data, ((66) - 64));
    media->system_block = _vm->read_word(data, ((68) - 64));
    media->fat_block = _vm->read_word(data, ((70) - 64));
    media->fat_blocks = _vm->read_word(data, ((72) - 64));
    media->directory_block = _vm->read_word(data, ((74) - 64));
    media->directory_blocks = _vm->read_word(data, ((76) - 64));
    media->extra_block = _vm->read_word(data, ((80) - 64));
    media->extra_blocks = _vm->read_word(data, ((82) - 64));
    media->exec_block = _vm->read_word(data, ((84) - 64));
    media->exec_blocks = 128;
    media->icon = data[((78) - 64)];
    media->sort = data[((79) - 64)];
    media->last_byte = 512 - 1;
    info = kdGetDeviceInfo(device);
    if (kdDevGetStorageInfo(&storage, info) < 0) {
        goto absent;
    }
    media->read_count = storage.readcount;
    media->write_count = storage.writecount;
    media->read_bytes = 512 / storage.readcount;
    media->write_bytes = 512 / storage.writecount;
    return 0;
absent:
    vmsfb_sleep();
    return ((long)0xffffff01);
}

long vmsio_block_read(long drive, long block, void *buffer)
{
    long count;
    long device;
    long sequence;
    long phase;
    unsigned char *cursor;
    const KDS_DEVICE *state;
    unsigned char *reply;
    VMS_DRIVE *record;
    record = &buVmsDrive[drive];
    if (!vmsio_ismount(drive)) {
        vmsfb_sleep();
        return ((long)0xffffff01);
    }
    device = vmsio_drive_devices[drive];
    state = kdGetDevice(device);
    cursor = buffer;
    for (count = 0, phase = 0; count < record->media->read_count;
         count++, phase++) {
    retry:
        for (;;) {
            if (kdIsChanged(device)) {
                return ((long)0xffffff30);
            }
            sequence =
                kdSetBlockRead(device, 0x00000002, 0, phase, block);
            if (sequence >= 0) {
                break;
            }
            vmsfb_sleep();
        }
        while (1) {
            if (kdGetStatus(device, sequence)) break;
            vmsfb_sleep();
        }
        state = kdGetDevice(device);
        if (kdIsChanged(device)) {
            return ((long)0xffffff30);
        }
        reply = state->recvdata;
        switch (state->response) {
        case 0x08:
            break;
        case 0xfc:
            goto retry;
        case 0xfb:
            return ((long)0xffff0000);
        default:
            return ((long)0xffffff01);
        }
        vmsfs_memcpyl(cursor, reply + (8 + 4),
                      record->media->read_bytes);
        cursor += record->media->read_bytes;
    }
    return 0;
}

long vmsio_block_write(long drive, long block, const void *buffer)
{
    long count;
    long device;
    long sequence;
    long phase;
    long bytes;
    const unsigned char *cursor;
    const KDS_DEVICE *state;
    unsigned char *reply;
    VMS_DRIVE *record;
    unsigned char response;
    long error;
    record = &buVmsDrive[drive];
    if (!vmsio_ismount(drive)) {
        vmsfb_sleep();
        return ((long)0xffffff01);
    }
    device = vmsio_drive_devices[drive];
    state = kdGetDevice(device);
    cursor = buffer;
    bytes = record->media->write_bytes;
    for (count = 0, phase = 0; count < record->media->write_count;
         count++, phase++) {
    retry_write:
        for (;;) {
            if (kdIsChanged(device)) {
                return ((long)0xffffff30);
            }
            sequence = kdSetBlockWrite(device, 0x00000002, 0, phase,
                                       block, cursor, bytes / 4);
            if (sequence >= 0) {
                break;
            }
            vmsfb_sleep();
        }
        while (1) {
            if (kdGetStatus(device, sequence)) break;
            vmsfb_sleep();
        }
        state = kdGetDevice(device);
        if (kdIsChanged(device)) {
            return ((long)0xffffff30);
        }
        reply = state->recvdata;
        switch (state->response) {
        case 0x07:
            break;
        case 0xfc:
            goto retry_write;
        default:
            return ((long)0xffffff01);
        }
        cursor += bytes;
    }
retry_error:
    for (;;) {
        if (kdIsChanged(device)) {
            return ((long)0xffffff30);
        }
        sequence = kdSetGetLastError(device, 0x00000002, 0, phase, block);
        if (sequence >= 0) {
            break;
        }
        vmsfb_sleep();
    }
    while (1) {
        if (kdGetStatus(device, sequence)) {
            break;
        }
        vmsfb_sleep();
    }
    state = kdGetDevice(device);
    if (kdIsChanged(device)) {
        return ((long)0xffffff30);
    }
    if (vmsio_sim_error != ((void *)0)) {
        if (!vmsio_sim_error(drive, block, &response, &error)) {
            response = state->response;
            error = state->errcode;
        }
    } else {
        response = state->response;
        error = state->errcode;
    }
    switch (response) {
    case 0x07:
        return 0;
    case 0xfc:
        goto retry_error;
    case 0xfb:
        return ((long)0xffffff40);
    default:
        return ((long)0xffffff01);
    }
}

long vmsfs_memcmp(const unsigned char *first, const unsigned char *second)
{
    long i;
    long result;
    result = 0;
    for (i = 0; i < 512; i++, first++, second++) {
        if (*first != *second) {
            result = -1;
        }
    }
    return result;
}

long vmsio_isready(long drive)
{
    long device;
    const KDS_DEVICE *state;
    const KDS_DEVICEINFO *info;
    device = vmsio_drive_devices[drive];
    state = kdGetDevice(device);
    info = kdGetDeviceInfo(device);
    if (!state->on) {
        return 0;
    }
    if (!(info->function & 0x00000002)) {
        return 0;
    }
    return 1;
}

long vmsio_ismount(long drive)
{
    long device;
    const KDS_DEVICE *state;
    const KDS_DEVICEINFO *info;
    device = vmsio_drive_devices[drive];
    state = kdGetDevice(device);
    info = kdGetDeviceInfo(device);
    if (!state->on) {
        return 0;
    }
    if (kdIsChanged(device)) {
        return 0;
    }
    if (!(info->function & 0x00000002)) {
        return 0;
    }
    return 1;
}
