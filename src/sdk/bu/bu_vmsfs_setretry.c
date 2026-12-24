/* @unit 8c22e83c-8c22e918 @fill 00 @shc 5.1r13 -noextra */
typedef struct {
    unsigned int reserved[12];
    int directory_entries;
} VmsGeometry;
typedef struct {
    unsigned char reserved0[2], mounted, reserved3[5], ready, reserved9[15];
    int search_index;
    VmsGeometry *geometry;
    int reserved32[4], requests, errors;
    char reserved56[272];
} VmsDrive;
extern VmsDrive buVmsDrive[];
typedef struct {
    int reserved[2], progress;
    char trailing[116];
} VmsCallbacks;
extern VmsCallbacks buVmsCmd[];
extern int _vmsfs_retryCount;
extern int _vmsfs_strictCheck;
extern void vmsfs_c_progress(int, int, int, int);
extern int vmsio_get_media_info(int, void *);

int vmsfs_setretry(int count)
{
    _vmsfs_retryCount = count;
    return count;
}

int vmsfs_mediainfo_retry(int drive, void *info)
{
    unsigned int offset;
    VmsDrive *work;
    VmsCallbacks *callbacks;
    int retries = _vmsfs_retryCount;
    int result;
    work = (VmsDrive *)((char *)buVmsDrive + (offset = drive * sizeof(VmsDrive)));
    do {
        result = vmsio_get_media_info(drive, info);
        if (result == 0)
            break;
        if (_vmsfs_strictCheck) {
            if (result == -208)
                return -255;
        }
        work->errors = work->errors + 1;
    } while (retries-- || _vmsfs_retryCount == -1);
    work = &buVmsDrive[drive];
    callbacks = &buVmsCmd[drive];
    vmsfs_c_progress(drive, callbacks->progress, work->requests++, work->errors);
    switch (result) {
    case 0:
        return 0;
    case -255:
        return -255;

    default:
        return -65536;
    }
}
