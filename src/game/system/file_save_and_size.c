/* @unit 8c0a5dc0-8c0a6000 @fill NOP:00 -round=zero -speed */
/* Saves files to the development host, and finds file sizes on the host or the disc. */
#include "game/file.h"

#define SECTOR_MASK 2047 /* a disc sector has 2048 bytes */

extern int file_get_disc_size(char *name);
extern int file_get_host_size(char *name);

/* Write a block of memory to a file on the host. */
int file_save_to_host(void *buffer, char *name, int size, char *dir, int append)
{
    char path[256];
    int file, written;
    unsigned int mode;

    sprintf(path, g_file_host_path_fmt, dir, name);
    if (append)
        mode = 545;
    else
        mode = 289;
    if (!g_system_disc_only && (file = host_file_open(path, mode)) != -1) {
        host_file_write(file, buffer, size);
        if (size == written)
            g_file_work.error = 0;
        else
            g_file_work.error = -1;
        host_file_close(file);
    } else {
        g_file_work.error = -1;
    }
    return -1;
}

/* Length of a file, on the host when a directory is given. */
int file_get_size(char *name, char *dir)
{
    char path[256];
    int length;

    if (dir) {
        sprintf(path, g_file_host_path_fmt, dir, name);
        length = file_get_host_size(path);
    } else
        length = file_get_disc_size(name);
    return length;
}

int file_get_disc_size(char *name)
{
    void *file;
    int length, sectors;
    FileWork *work = &g_file_work;

    if ((file = gdFsOpen(name, 0)) != 0) {
        gdFsGetFileSize(file, &length);
        work->size = length;
        work->sectors = sectors = (length + SECTOR_MASK) >> 11;
        work->rounded_size = length = sectors << 11;
        gdFsClose(file);
        work->error = 0;
    } else {
        length = -1;
        work->error = -1;
    }
    return length;
}

int file_get_host_size(char *name)
{
    int file, size, sectors;

    if (!g_system_disc_only && (file = host_file_open(name, 0)) != -1) {
        size = host_file_seek(file, 0, 2);
        g_file_work.size = size;
        sectors = (size + SECTOR_MASK) >> 11;
        g_file_work.sectors = sectors;
        g_file_work.rounded_size = sectors << 11;
        host_file_close(file);
        g_file_work.error = 0;
    } else {
        size = -1;
        g_file_work.error = -1;
    }
    return size;
}
