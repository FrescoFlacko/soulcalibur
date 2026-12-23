#ifndef FILE_H
#define FILE_H

/* File loading and the read queue, 8C0A5B00-8C0A6000 and 8C0ACxxx. */

typedef struct {
    void *file;                     /* 0 when the slot is free */
    int sector;
    char *buffer;
    int sectors;
    int *seek;                      /* negative value: seek only, then negate it */
    int *done;                      /* counts finished reads */
    int flags;                      /* 1: through the sector buffer, 2: high priority */
    char *source;
    char *dest;
    int length;
} FileRequest;                      /* 0x28 bytes */

#define FILE_REQUESTS 64

typedef struct {
    int write;
    int read;
    int count;
    void *file;                     /* file being read */
    int flags;
    FileRequest request[FILE_REQUESTS];
    int idle;                       /* 0xA14 */
    int sectors;
} FileQueue;                        /* 0xA1C bytes */

typedef struct {
    int offset;
    int size;                       /* negative: size of a loose file */
} ArchiveEntry;

typedef struct {
    int count;
    int magic;                      /* ARCHIVE_MAGIC */
    ArchiveEntry entry[2];          /* entry[0] holds the start of the data */
} ArchiveHeader;

#define ARCHIVE_MAGIC 0x6b6e6c6f

typedef struct {
    char *dir;
    char *name;
    int loose;                      /* read from the host instead of the archive */
} ArchiveFile;

typedef struct {
    int id;
    void *file;
    ArchiveHeader *header;
    ArchiveFile *files;
} Archive;

typedef struct {
    char *name;
    ArchiveFile *files;
} ArchiveName;

typedef struct {
    int count;
    char *free;
    char *end;
    ArchiveHeader *header;          /* 16 bytes read first */
} ArchiveWork;

typedef struct {
    int error;
    int size;
    int sectors;
    int rounded_size;
    char pad_10[0x64 - 0x10];
    int bgm_start_pending;
    int read_limit;
    FileQueue *queue;               /* 0x6C */
    FileQueue *paused_queue;
    int pad_74;
    int pad_78;
    char *memory;                   /* 0x7C */
    int volume;
    int track;
    char *track_name;
    int sound_test_active;
} FileWork;

extern FileWork g_file_work;
extern ArchiveName g_archive_names[];
extern ArchiveFile g_archive_empty_file;
extern FileQueue g_file_queues[2];
extern Archive g_archives[32];
extern char *g_archive_node_pool;
extern ArchiveWork g_archive_work;
extern char *g_file_sector_buffer;         /* one sector */
extern char g_archive_path_fmt[];        /* "%s/%s" */
extern int g_system_disc_only;           /* set when files come from the disc drive only */
extern char g_file_host_path_fmt[];        /* path format */

extern void *gdFsOpen(char *name, void *dir);
extern void gdFsClose(void *file);
extern void gdFsSeek(void *file, int sector, int origin);
extern int gdFsReqRd32(void *file, int sectors, void *buffer);
extern void gdFsStopRd(void *file);
extern void gdFsEntryRdEndFunc(void *file, void (*func)(int arg), int arg);
extern int gdFsGetWorkHn(void);
extern void gdFsEntryErrFuncAll(void (*func)(int arg, int error), int arg);
extern void mem_copy_aligned(void *dest, void *source, int size);
extern void game_exit_if_requested(void);
extern void syMalloc_default_free(void *p);
extern int gdFsRead(void *file, int sectors, void *buffer);
extern void gdFsGetFileSize(void *file, int *size);
extern void *syMalloc_default_malloc(int size);
extern int sprintf(char *buffer, char *format, ...);
extern int host_file_open(char *name, int mode);
extern int host_file_close(int file);
extern int host_file_read(int file, void *buffer, int size);
extern int host_file_write(int file, void *buffer, int size);
extern int host_file_seek(int file, int offset, int origin);

#endif
