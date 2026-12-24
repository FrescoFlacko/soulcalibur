/* @unit 8c0a5bc0-8c0a5dc0 -round=zero -speed */
/* Loads a whole file, from the disc or from the development host. */
#include "game/file.h"

#define SECTOR_MASK 2047 /* a disc sector has 2048 bytes */

void *file_load_from_disc(void *buffer, char *name, int size);
void *file_load_from_host(void *buffer, char *name, int size);

void file_load(void *buffer, char *name, int size, char *dir)
{
    char path[256];

    if (dir) {
        sprintf(path, g_file_host_path_fmt, dir, name);
        file_load_from_host(buffer, path, size);
    } else
        file_load_from_disc(buffer, name, size);
}

void *file_load_from_disc(register void *buffer, char *name, int size)
{
    void *file;
    int length;
    FileWork *work = &g_file_work;

    if ((file = gdFsOpen(name, 0)) != 0) {
        if (!size)
            gdFsGetFileSize(file, &length);
        work->size = length;
        work->sectors = length = (length + SECTOR_MASK) >> 11;
        work->rounded_size = size = length << 11;
        if (!buffer)
            buffer = syMalloc_default_malloc(size);
        if (buffer) {
            gdFsRead(file, length, buffer);
            work->error = 0;
        } else
            work->error = -1;
        gdFsClose(file);
    } else {
        buffer = 0;
        work->error = -1;
    }
    return buffer;
}

void *file_load_from_host(void *buffer, char *name, int size)
{
    int file, sectors;

    if (!g_system_disc_only && (file = host_file_open(name, 0)) != -1) {
        if (!size) {
            size = host_file_seek(file, 0, 2);
            host_file_seek(file, 0, 0);
        }
        g_file_work.size = size;
        sectors = (size + SECTOR_MASK) >> 11;
        size = sectors << 11;
        g_file_work.sectors = sectors;
        g_file_work.rounded_size = size;
        if (!buffer)
            buffer = syMalloc_default_malloc(size);
        if (buffer) {
            host_file_read(file, buffer, size);
            g_file_work.error = 0;
        } else
            g_file_work.error = -1;
        host_file_close(file);
    } else {
        buffer = 0;
        g_file_work.error = -1;
    }
    return buffer;
}
