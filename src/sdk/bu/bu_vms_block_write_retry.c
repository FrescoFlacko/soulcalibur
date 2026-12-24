/* @unit 8c22e9f0-8c22ead4 @fill 00 @shc 5.1r08 -noextra */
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
#define CALLBACKS buVmsCmd
extern VmsCallbacks buVmsCmd[];
#define RETRIES _vmsfs_retryCount
extern int _vmsfs_retryCount;
extern int _vmsfs_strictCheck;
#define FAIL_FAST _vmsfs_strictCheck
extern int vmsio_block_write(int, int, const void *);
extern void vmsfs_c_progress(int, int, int, int);

int vmsfs_write_retry(int drive, int block, const void *buffer)
{
    VmsDrive *work;
    VmsCallbacks *callbacks;
    int retries = RETRIES;
    int result;
    work = &buVmsDrive[drive];
    do {
        result = vmsio_block_write(drive, block, buffer);
        if (result == 0)
            break;
        if (FAIL_FAST) {
            if (result == -208)
                return -255;
        }
        work->errors = work->errors + 1;
    } while (retries-- || RETRIES == -1);
    work = &buVmsDrive[drive];
    callbacks = &CALLBACKS[drive];
    vmsfs_c_progress(drive, callbacks->progress, work->requests++, work->errors);
    switch (result) {
    case 0:
        return 0;
    case -255:
        return -255;

    case -192:
        return -192;
    default:
        return -65536;
    }
}
