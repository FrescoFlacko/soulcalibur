/* @unit 8c22ead4-8c22ef58 @fill 00 @shc 5.1r08 -noextra */
/* Adapted from the SA2 SDK Backup vmscmd translation unit. */
typedef struct {
    unsigned short year;
    unsigned char month;
    unsigned char day;
    unsigned char hour;
    unsigned char minute;
    unsigned char second;
    unsigned char dayofweek;
} BUS_TIME;
#define BUD_OP_NOP 0
#define BUD_OP_MOUNT 1
#define BUD_OP_FORMATDISK 3
#define BUD_OP_CLOSEFILE 4
#define BUD_OP_READFILE 5
#define BUD_OP_WRITEFILE 6
#define BUD_OP_DELETEFILE 7
#define BUD_OP_RENAMEFILE 8
#define BUD_OP_DEFRAGDISK 9
#define BUD_OP_SETFILEATTR 10
#define BUD_OP_LOADFILE 11
#define BUD_OP_SAVEFILE 12
#define BUD_OP_SAVEEXECFILE 13
#define BUD_OP_LOADFILEEX 14
#define BUD_OP_READIMAGE 15
#define BUD_OP_WRITEIMAGE 16
#define BUD_OP_DELETEFILEEX 17
#define BUD_OP_CONNECT 18
#define BUD_OP_REWRITEEXECFILE 20
typedef long (*BU_COMPLETECALLBACK)(long, long, long, unsigned long);
typedef long (*BU_PROGRESSCALLBACK)(long, long, long, long);
typedef struct { char padding[40]; long drive; } BU_FILE;
void *memset(void *, int, unsigned int);
void *vmsfb_init(void);
int vmsfb_create(void (*)(void), void *, unsigned int);
void vmsfb_exec(void);
void vmsfb_sleep(void);
void vmsfs_c_fiber_main(int);
#define NULL ((void *)0)
#define BUD_ERR_NO_DISK (-255)
void vmsfs_c_fiber0(void);
extern char vmsfs_stack0[4096]; /* vmsfs_stack0 */
void vmsfs_c_fiber1(void);
extern char vmsfs_stack1[4096]; /* vmsfs_stack1 */
void vmsfs_c_fiber2(void);
extern char vmsfs_stack2[4096]; /* vmsfs_stack2 */
void vmsfs_c_fiber3(void);
extern char vmsfs_stack3[4096]; /* vmsfs_stack3 */
void vmsfs_c_fiber4(void);
extern char vmsfs_stack4[4096]; /* vmsfs_stack4 */
void vmsfs_c_fiber5(void);
extern char vmsfs_stack5[4096]; /* vmsfs_stack5 */
void vmsfs_c_fiber6(void);
extern char vmsfs_stack6[4096]; /* vmsfs_stack6 */
void vmsfs_c_dispatch(void);
extern char vmsfs_stack7[4096]; /* vmsfs_stack7 */
typedef struct {
    long reserved_00;
    long state;
    long operation;
    long reserved_0c;
    long drive;
    /* Distinct command slots, shared by the per-operation payloads. */
    long argument0;
    long argument1;
    long argument2;
    long argument3;
    long argument4;
    long argument5;
    char name[16];
    char new_name[16];
    char label[32];
    BUS_TIME time;
    BU_COMPLETECALLBACK completed;
    BU_PROGRESSCALLBACK progress;
    unsigned long callback_argument;
} VMS_COMMAND;
extern long buLastError[8];
extern VMS_COMMAND buVmsCmd[8];
long vmsfs_mount(long drive);
long vmsfs_connect(long drive);
long vmsfs_unmount(long drive);
long vmsfs_format(long drive, const char *label, long icon,
                    const BUS_TIME *timestamp, long erase_blocks);
long vmsfs_fsetattr(long drive, const char *name, unsigned short header_offset,
                      unsigned char copy_flag);
long vmsfs_frename(long drive, const char *old_name, const char *new_name);
long vmsfs_fdelete(long drive, const char *name);
long vmsfs_fdelete_ex(long drive, const char **names, long count);
long vmsfs_xdefrag(long drive, void *buffer);
long vmsfs_fclose(BU_FILE *file, long report_progress);
long vmsfs_fread(BU_FILE *file, void *buffer, long count);
long vmsfs_fwrite(BU_FILE *file, const void *buffer, long count);
long vmsfs_read_disk_image(long drive, void *buffer); /* vmsfs_read_disk_image */
long vmsfs_write_disk_image(long drive, const void *buffer); /* vmsfs_write_disk_image */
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

/* vmsfs_c_init */
int vmsfs_c_init(int drives)
{
    /* Reset the per-drive results before clearing the commands and stacks. */
    buLastError[0] = 0;
    buLastError[1] = 0;
    buLastError[2] = 0;
    buLastError[3] = 0;
    buLastError[4] = 0;
    buLastError[5] = 0;
    buLastError[6] = 0;
    buLastError[7] = 0;
    memset(buVmsCmd, 0, sizeof(buVmsCmd));
    memset(vmsfs_stack0, '0', sizeof(vmsfs_stack0));
    memset(vmsfs_stack1, '1', sizeof(vmsfs_stack1));
    memset(vmsfs_stack2, '2', sizeof(vmsfs_stack2));
    memset(vmsfs_stack3, '3', sizeof(vmsfs_stack3));
    memset(vmsfs_stack4, '4', sizeof(vmsfs_stack4));
    memset(vmsfs_stack5, '5', sizeof(vmsfs_stack5));
    memset(vmsfs_stack6, '6', sizeof(vmsfs_stack6));
    memset(vmsfs_stack7, '7', sizeof(vmsfs_stack7));
    if (vmsfb_init() == NULL) {
        return -1;
    }

    if (drives & (1 << 0)) {
        vmsfb_create(vmsfs_c_fiber0, vmsfs_stack0, sizeof(vmsfs_stack0));
    }
    if (drives & (1 << 1)) {
        vmsfb_create(vmsfs_c_fiber1, vmsfs_stack1, sizeof(vmsfs_stack1));
    }
    if (drives & (1 << 2)) {
        vmsfb_create(vmsfs_c_fiber2, vmsfs_stack2, sizeof(vmsfs_stack2));
    }
    if (drives & (1 << 3)) {
        vmsfb_create(vmsfs_c_fiber3, vmsfs_stack3, sizeof(vmsfs_stack3));
    }
    if (drives & (1 << 4)) {
        vmsfb_create(vmsfs_c_fiber4, vmsfs_stack4, sizeof(vmsfs_stack4));
    }
    if (drives & (1 << 5)) {
        vmsfb_create(vmsfs_c_fiber5, vmsfs_stack5, sizeof(vmsfs_stack5));
    }
    if (drives & (1 << 6)) {
        vmsfb_create(vmsfs_c_fiber6, vmsfs_stack6, sizeof(vmsfs_stack6));
    }
    if (drives & (1 << 7)) {
        vmsfb_create(vmsfs_c_dispatch, vmsfs_stack7, sizeof(vmsfs_stack7));
    }

    return 0;
}

int vmsfs_c_exit(void)
{
    memset(buVmsCmd, 0, sizeof(buVmsCmd));
    return 0;
}

/* vmsfs_c_synch */
void vmsfs_c_synch(void)
{
    vmsfb_exec();
}

/* vmsfs_c_fiber0 */
void vmsfs_c_fiber0(void)
{
    vmsfs_c_fiber_main(0);
}

/* vmsfs_c_fiber1 */
void vmsfs_c_fiber1(void)
{
    vmsfs_c_fiber_main(1);
}

/* vmsfs_c_fiber2 */
void vmsfs_c_fiber2(void)
{
    vmsfs_c_fiber_main(2);
}

/* vmsfs_c_fiber3 */
void vmsfs_c_fiber3(void)
{
    vmsfs_c_fiber_main(3);
}

/* vmsfs_c_fiber4 */
void vmsfs_c_fiber4(void)
{
    vmsfs_c_fiber_main(4);
}

/* vmsfs_c_fiber5 */
void vmsfs_c_fiber5(void)
{
    vmsfs_c_fiber_main(5);
}

/* vmsfs_c_fiber6 */
void vmsfs_c_fiber6(void)
{
    vmsfs_c_fiber_main(6);
}

void vmsfs_c_dispatch(void)
{
    vmsfs_c_fiber_main(7);
}

/* the body of drive's fiber, which never returns. it runs the drive's queued
 * command, or sleeps till the server's next run while none is queued. a
 * command whose result is BUD_ERR_NO_DISK unmounts its drive. the fiber clears
 * the command before it calls the completed callback, which can then queue the
 * next */
void vmsfs_c_fiber_main(int drive)
{
    int result;
    int operation;
    unsigned int callback_argument;
    VMS_COMMAND *command;

    while (1) {
        command = &buVmsCmd[drive];
        result = 0;
        switch (command->operation) {
        case BUD_OP_CONNECT:
            command->drive = command->argument0;
            result = vmsfs_connect(command->argument0);
            break;
        case BUD_OP_MOUNT:
            command->drive = command->argument0;
            result = vmsfs_mount(command->argument0);
            break;
        case BUD_OP_FORMATDISK:
            command->drive = command->argument0;
            result = vmsfs_format(command->argument0, command->label,
                                  command->argument2, &command->time,
                                  command->argument4);
            break;
        case BUD_OP_CLOSEFILE:
            command->drive = ((BU_FILE *)command->argument0)->drive;
            result = vmsfs_fclose((BU_FILE *)command->argument0,
                                  command->argument1);
            break;
        case BUD_OP_READFILE:
            command->drive = ((BU_FILE *)command->argument0)->drive;
            result =
                vmsfs_fread((BU_FILE *)command->argument0,
                            (void *)command->argument1, command->argument2);
            break;
        case BUD_OP_WRITEFILE:
            command->drive = ((BU_FILE *)command->argument0)->drive;
            result = vmsfs_fwrite((BU_FILE *)command->argument0,
                                  (const void *)command->argument1,
                                  command->argument2);
            break;
        case BUD_OP_DELETEFILE:
            command->drive = command->argument0;
            result = vmsfs_fdelete(command->argument0, command->name);
            break;
        case BUD_OP_RENAMEFILE:
            command->drive = command->argument0;
            result = vmsfs_frename(command->argument0, command->name,
                                   command->new_name);
            break;
        case BUD_OP_SETFILEATTR:
            command->drive = command->argument0;
            result = vmsfs_fsetattr(command->argument0, command->name,
                                    command->argument2, command->argument3);
            break;
        case BUD_OP_DEFRAGDISK:
            command->drive = command->argument0;
            result = vmsfs_xdefrag(command->argument0,
                                   (void *)command->argument1);
            break;
        case BUD_OP_READIMAGE:
            command->drive = command->argument0;
            result = vmsfs_read_disk_image(command->argument0,
                                           (void *)command->argument1);
            break;
        case BUD_OP_WRITEIMAGE:
            command->drive = command->argument0;
            result = vmsfs_write_disk_image(command->argument0,
                                            (const void *)command->argument1);
            break;
        case BUD_OP_LOADFILE:
            command->drive = command->argument0;
            result = vmsfs_load_file(command->argument0, command->name,
                                     (void *)command->argument2,
                                     command->argument3);
            break;
        case BUD_OP_SAVEFILE:
            command->drive = command->argument0;
            result = vmsfs_save_file(command->argument0, command->name,
                                     (const void *)command->argument2,
                                     command->argument3, &command->time,
                                     command->argument5);
            break;
        case BUD_OP_SAVEEXECFILE:
            command->drive = command->argument0;
            result = vmsfs_save_exec_file(command->argument0, command->name,
                                          (const void *)command->argument2,
                                          command->argument3, &command->time,
                                          command->argument5);
            break;
        case BUD_OP_LOADFILEEX:
            command->drive = command->argument0;
            result =
                vmsfs_load_file_ex(command->argument0, command->name,
                                   (void *)command->argument2,
                                   command->argument3, command->argument4);
            break;
        case BUD_OP_DELETEFILEEX:
            command->drive = command->argument0;
            result = vmsfs_fdelete_ex(command->argument0,
                                      (const char **)command->argument1,
                                      command->argument2);
            break;
        case BUD_OP_REWRITEEXECFILE:
            command->drive = command->argument0;
            result = vmsfs_rewrite_exec_file(
                command->argument0, command->name,
                (const void *)command->argument2, command->argument3,
                command->argument4);
            break;
        case BUD_OP_NOP:
        default:
            vmsfb_sleep();
            continue;
        }
        if (result == BUD_ERR_NO_DISK) {
            vmsfs_unmount(command->drive);
        }
        buLastError[drive] = result;
        operation = command->operation;
        callback_argument = command->callback_argument;
        command->reserved_00 = 0;
        command->state = 0;
        command->operation = BUD_OP_NOP;
        command->reserved_0c = 0;
        command->drive = 0;
        command->argument0 = 0;
        command->argument1 = 0;
        command->argument2 = 0;
        command->argument3 = 0;
        command->argument4 = 0;
        command->argument5 = 0;
        if (command->completed != NULL) {
            command->completed(drive, operation, result, callback_argument);
        }
    }
}

void vmsfs_c_execcallback(int drive, int operation, int result)
{
    VMS_COMMAND *command = &buVmsCmd[drive];

    if (command->completed != NULL) {
        command->completed(drive, operation, result,
                           command->callback_argument);
    }
}

void vmsfs_c_progress(int drive, int operation, int done, int total)
{
    VMS_COMMAND *command = &buVmsCmd[drive];

    if (command->progress != NULL) {
        command->progress(drive, operation, done, total);
    }
}
