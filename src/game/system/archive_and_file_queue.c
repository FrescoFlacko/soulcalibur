/* @unit 8c0ac0c0-8c0ad040 -round=zero -speed */
/* Reading from the disc: archives with their file tables, and the queue that reads in the
   background. */
#include "game/file.h"
#include "game/sc_ui_defs.h"

#define SECTOR_MASK 2047 /* a disc sector has 2048 bytes */

typedef struct {
    char unk_00[0xB0];
    int mode;
    char unk_B4[0x100 - 0xB4];
    int disc_error;
} GameWork;

extern GameWork g_system;
extern void bgm_play(int track);
extern void bgm_stop(void);

char *archive_read_file(int id, int index, int offset, char *buffer, int size, int *done);
char *archive_read_loose_file(ArchiveFile *file, int offset, char *buffer, int size, int *done);
char *file_queue_read_bytes(void *file, int offset, char *buffer, int size, int *done, int flags);
char *file_queue_add(void *file, int offset, char *buffer, int size, int *seek, int *done,
                     int flags, int skip);
void file_queue_advance(int arg);

/* Read error: after a broken read, queue the request again. */
void file_on_read_error(int unused, int error)
{
    register int index;
    GameWork *game = &g_system;
    register FileWork *work;
    register FileQueue *queue;
    register FileRequest *request;

    if (error == -23 || error == -33)
        game->disc_error = 1;
    else if (error && error != -27) {
        work = &g_file_work;
        queue = work->queue;
        request = &queue->request[(queue->read - 1) & 63];
        if (!(request->flags & 2)) {
            queue->count++;
            queue->read = (queue->read - 1) & 63;
            file_queue_advance(0);
        } else if (game->mode != 71 && game->mode != 47) {
            index = work->track;
            work->track = -1;
            bgm_play(index);
        } else
            bgm_stop();
    }
}

/* Open the archives and read their file tables. */
void archive_init(void)
{
    ArchiveWork *work;
    ArchiveName *name;
    ArchiveHeader *header;
    Archive *archive;
    void *file;
    char *buffer;
    unsigned int size;
    int length;
    int count;
    int done;

    gdFsEntryErrFuncAll(file_on_read_error, 0);
    g_file_sector_buffer = syMalloc_default_malloc(2048);
    g_archive_node_pool = syMalloc_default_malloc(0x2000);
    work = &g_archive_work;
    if (!g_file_sector_buffer) /* error print compiled out, as below */
        ;
    work->count = 0;
    work->free = g_archive_node_pool;
    work->end = g_archive_node_pool + 0x2000;
    header = syMalloc_default_malloc(16);
    work->header = header;
    if (!header)
        ;
    archive = g_archives;
    name = g_archive_names;
    while (name->name) {
        archive->id = work->count | -256;
        archive->files = name->files;
        if ((file = gdFsOpen(name->name, 0)) != 0) {
            gdFsEntryRdEndFunc(file, file_queue_advance, 0);
            archive->file = file;
            done = 0;
            if (file_queue_read_bytes(file, 0, (char *)header, 16, &done, 0)) {
                while (!done)
                    game_exit_if_requested();
                if (header->magic == ARCHIVE_MAGIC) {
                    buffer = work->free;
                    count = (header->count + 2) * 8;
                    size = count;
                    if (size + buffer < work->end) {
                        length = size;
                        done = 0;
                        if (file_queue_read_bytes(file, 0, buffer, length, &done, 0)) {
                            while (!done)
                                game_exit_if_requested();
                            archive->header = (ArchiveHeader *)buffer;
                            work->free =
                                (char *)((size + (int)buffer + SC_ALIGN_32) & ~SC_ALIGN_32);
                        }
                    }
                }
            }
        }
        name++;
        archive++;
        work->count++;
        if (work->count >= 32)
            break;
    }
}

/* Add an archive that is itself a file of archive id. */
int archive_add_nested(int id, int index, ArchiveFile *files)
{
    int base;
    int length;
    Archive *archive, *added;
    int count;
    ArchiveFile *file;
    unsigned int size;
    ArchiveWork *work = &g_archive_work;
    ArchiveEntry *entry;
    int done;
    ArchiveHeader *header;
    char *buffer;

    if (!(id >= 0 && work->count > id))
        return -1;
    archive = &g_archives[id];
    header = work->header;
    if (archive->files && archive->files[index].loose)
        return -1;
    entry = archive->header->entry;
    base = entry->offset;
    entry += index + 1;
    base += entry->offset;
    done = 0;
    if (!archive_read_file(id, index, 0, (char *)header, 16, &done))
        return -1;
    while (!done)
        game_exit_if_requested();
    if (header->magic == ARCHIVE_MAGIC) {
        buffer = work->free;
        count = header->count + 2;
        size = count * 8;
        if (buffer + size < work->end) {
            length = size;
            done = 0;
            if (archive_read_file(id, index, 0, buffer, length, &done)) {
                while (!done)
                    game_exit_if_requested();
                done = work->count;
                added = &g_archives[done];
                added->file = archive->file;
                header = (ArchiveHeader *)buffer;
                added->header = header;
                added->files = files;
                header->entry[0].offset += base;
                work->free = (char *)((int)size + (int)buffer);
                work->count++;
                return done;
            }
        }
    }
}

/* The same for one already in memory. */
int archive_add_from_memory(int id, int index, ArchiveFile *files, char *source)
{
    ArchiveWork *work = &g_archive_work;
    Archive *archive, *added;
    ArchiveHeader *header;
    ArchiveEntry *entry;
    char *buffer;
    int base, size, slot, count;
    unsigned int length;

    if (!(id >= 0 && work->count > id))
        return -1;
    header = work->header;
    archive = &g_archives[id];
    entry = archive->header->entry;
    base = entry->offset;
    entry += index + 1;
    base += entry->offset;
    mem_copy_aligned(header, source, 16);
    if (header->magic == ARCHIVE_MAGIC) {
        buffer = work->free;
        count = header->count + 2;
        size = count * 8;
        if (buffer + size < work->end) {
            length = size;
            mem_copy_aligned(buffer, source, length);
            slot = work->count;
            added = &g_archives[slot];
            added->file = archive->file;
            added->header = (ArchiveHeader *)buffer;
            added->files = files;
            ((ArchiveHeader *)buffer)->entry[0].offset += base;
            buffer += size;
            work->free = buffer;
            work->count++;
            return slot;
        }
    }
}

/* Read a whole archive, or its first size bytes. */
ArchiveHeader *archive_read_all(int id, int offset, char *buffer, int size, int *done)
{
    Archive *archive = &g_archives[id];
    ArchiveHeader *header = archive->header;
    int *counter;
    int length, left, i;

    if (size <= 0)
        length = header->entry[0].size;
    else
        length = size;
    if (length > 0)
        archive_read_file(id, 0, offset, buffer, length, done);
    else
        for (left = header->count - 1, i = 0; left >= 0; left--, i++) {
            if (left == 0)
                counter = done;
            else
                counter = 0;
            buffer = archive_read_file(id, i, offset, buffer, left, counter);
        }
    return header;
}

void archive_reopen(int id)
{
    Archive *archive;
    ArchiveName *name;
    void *file;

    if (id < 10) {
        archive = &g_archives[id];
        file = archive->file;
        if (!file) {
            name = &g_archive_names[id];
            archive->file = gdFsOpen(name->name, 0);
        }
    }
}

void archive_close(int id)
{
    Archive *archive;
    void *file;

    if (id < 10) {
        archive = &g_archives[id];
        file = archive->file;
        if (file) {
            gdFsClose(file);
            archive->file = 0;
        }
    }
}

ArchiveHeader *archive_get_header(int id)
{
    Archive *archive = &g_archives[id];

    return archive->header;
}

ArchiveEntry *archive_get_first_entry(int id)
{
    Archive *archive = &g_archives[id];
    ArchiveEntry *entry = &archive->header->entry[1];

    return entry;
}

/* Read one file of an archive; without a buffer, allocate one. */
char *archive_read_file(int id, int index, int offset, char *buffer, int size, int *done)
{
    Archive *archive = &g_archives[id];
    ArchiveEntry *entry = archive->header->entry;
    int base = entry->offset;
    ArchiveFile *file = archive->files;
    char *result, *memory;

    entry += index + 1;
    if (file)
        file = &file[index];
    else
        file = &g_archive_empty_file;
    if (!file->loose && entry->size >= 0) {
        if (!size)
            size = entry->size;
        offset += base + entry->offset;
        if (!buffer) {
            memory = syMalloc_default_malloc(size);
            if (memory) {
                result = file_queue_read_bytes(archive->file, offset, memory, size, done, 0);
                if (!result) {
                    syMalloc_default_free(memory);
                    g_file_work.error = -1;
                } else {
                    g_file_work.error = 0;
                    result = memory;
                }
            } else {
                g_file_work.error = -1;
                result = memory;
            }
        } else {
            result = file_queue_read_bytes(archive->file, offset, buffer, size, done, 0);
            if (!result)
                g_file_work.error = -1;
            else
                g_file_work.error = 0;
        }
    } else {
        result = archive_read_loose_file(file, offset, buffer, size, done);
        if (result)
            entry->size = -g_file_work.size;
    }
    return result;
}

/* Size of one file of an archive. */
int archive_get_file_size(int id, int index)
{
    char path[256];
    Archive *archive = &g_archives[id];
    ArchiveEntry *entry = (ArchiveEntry *)archive->header + index + 2;
    ArchiveFile *file = archive->files;
    int handle, size;

    if (file)
        file += index;
    else
        file = &g_archive_empty_file;
    if (!file->loose && entry->size >= 0)
        size = entry->size < 0 ? -entry->size : entry->size;
    else {
        sprintf(path, g_archive_path_fmt, file->dir, file->name);
        if (!g_system_disc_only && (handle = host_file_open(path, 0)) != -1) {
            size = host_file_seek(handle, 0, 2);
            host_file_close(handle);
        } else {
            size = -1;
            g_file_work.error = -1;
        }
    }
    return size;
}

char *archive_read_loose_file(ArchiveFile *file, int offset, char *buffer, int size, int *done)
{
    char path[256];
    int handle, sectors;

    sprintf(path, g_archive_path_fmt, file->dir, file->name);
    if (!g_system_disc_only && (handle = host_file_open(path, 0)) != -1) {
        host_file_seek(handle, offset, 0);
        if (!size) {
            size = host_file_seek(handle, 0, 2);
            host_file_seek(handle, offset, 0);
        }
        g_file_work.size = (size + SC_ALIGN_32) & ~SC_ALIGN_32;
        sectors = (size + SECTOR_MASK) >> 11;
        g_file_work.sectors = sectors;
        g_file_work.rounded_size = sectors << 11;
        if (!buffer) {
            buffer = syMalloc_default_malloc(size);
            if (buffer) {
                host_file_read(handle, buffer, size);
                g_file_work.error = 0;
                (*done)++;
            } else
                g_file_work.error = -1;
        } else {
            host_file_read(handle, buffer, size);
            g_file_work.error = 0;
            (*done)++;
            buffer += g_file_work.size;
        }
        host_file_close(handle);
    } else {
        buffer = 0;
        g_file_work.error = -1;
    }
    return buffer;
}

/* Queue a read of any byte range: unaligned head, whole sectors, tail. */
char *file_queue_read_bytes(void *file, int offset, char *buffer, int length, int *done, int flags)
{
    int size;
    int last;
    int *count;
    int sectors;
    char *end;
    int rest;
    int head = offset & SECTOR_MASK;

    if (head) {
        if (length > 2048) {
            size = 2048 - head;
            count = 0;
            last = 0;
        } else {
            size = length;
            count = done;
            last = 1;
        }
        end = file_queue_add(file, offset, buffer, size, done, count, flags | 1, head);
        buffer += size;
        offset += size;
        g_file_work.size = length;
        length -= size;
        rest = (length + SECTOR_MASK) >> 11;
        sectors = rest;
        sectors += (size + SECTOR_MASK) >> 11;
        g_file_work.sectors = sectors;
        sectors <<= 11;
        g_file_work.rounded_size = sectors;
        if (last)
            return end;
    } else {
        sectors = (length + SECTOR_MASK) >> 11;
        g_file_work.size = length;
        g_file_work.sectors = sectors;
        sectors <<= 11;
        g_file_work.rounded_size = sectors;
    }
    size = length & SECTOR_MASK;
    length -= size;
    if (length > 0) {
        if (size > 0) {
            count = 0;
            last = 0;
        } else {
            count = done;
            last = 1;
        }
        end = file_queue_add(file, offset, buffer, length, done, count, flags, 0);
        if (last)
            return end;
        offset += length;
        buffer += length;
    }
    if (size > 0)
        end = file_queue_add(file, offset, buffer, size, done, done, flags | 1, 0);
    return end;
}

/* Empty both queues. */
void file_queue_clear(void)
{
    int i;
    FileWork *work = &g_file_work;
    FileQueue *queue = g_file_queues;
    FileRequest *request;

    queue->count = 0;
    queue->read = 0;
    queue->write = 0;
    queue->idle = 1;
    queue->sectors = 0;
    request = queue->request;
    for (i = 0; i < FILE_REQUESTS; i++) {
        request->file = 0;
        request++;
    }
    queue++;
    queue->count = 0;
    queue->read = 0;
    queue->write = 0;
    queue->idle = 1;
    queue->sectors = 0;
    request = queue->request;
    for (i = 0; i < FILE_REQUESTS; i++) {
        request->file = 0;
        request++;
    }
    work->bgm_start_pending = 0;
    work->read_limit = -1;
}

/* Swap the queues; the interrupted request is read again later. */
void file_queue_swap_for_stream(void)
{
    int last;
    FileRequest *request;
    FileWork *work = &g_file_work;
    FileQueue *queue = work->queue;
    FileQueue *paused = work->paused_queue;

    gdFsStopRd(queue->file);
    last = (queue->read - 1) & (FILE_REQUESTS - 1);
    request = &queue->request[last];
    if (request->file)
        queue->read = last;
    paused->idle = queue->idle = 1;
    work->queue = paused;
    work->paused_queue = queue;
}

/* Put a request in the queue; urgent ones go before the paused ones. */
char *file_queue_add(void *file, int offset, char *buffer, int length, int *seek, int *done,
                     int flags, int source)
{
    FileWork *work = &g_file_work;
    int urgent = work->read_limit == -1 || (flags & 2);
    FileQueue *queue;
    int *ahead;
    FileRequest *request;
    int write;
    int sectors;

    if (urgent)
        queue = work->queue;
    else {
        queue = work->paused_queue;
        if (seek && *seek < 0)
            *seek = -*seek;
    }
    if (queue->count >= FILE_REQUESTS)
        return 0;
    queue->count = 1 + queue->count;
    request = &queue->request[write = queue->write];
    queue->write = (FILE_REQUESTS - 1) & (write + 1);
    request->file = file;
    request->sector = offset / 2048;
    if (flags & 1) {
        request->buffer = g_file_sector_buffer;
        request->sectors = 1;
        queue->sectors++;
    } else {
        request->buffer = buffer;
        sectors = length;
        sectors /= 2048;
        request->sectors = sectors;
        queue->sectors += sectors;
    }
    ahead = seek;
    request->seek = ahead;
    request->done = done;
    request->flags = flags;
    request->source = source + g_file_sector_buffer;
    request->dest = buffer;
    request->length = length;
    if (urgent != 0 && queue->count == 1)
        file_queue_advance(0);
    return buffer + length;
}

/* Finish the last read and start the next one. */
void file_queue_advance(int unused)
{
    FileQueue *queue;
    FileRequest *request;
    void *file;
    int *seek, *done;
    int result;

    if (gdFsGetWorkHn())
        return;
    queue = g_file_work.queue;
    request = &queue->request[(queue->read - 1) & (FILE_REQUESTS - 1)];
    file = request->file;
    if (file) {
        if (request->flags & 1)
            mem_copy_aligned(request->dest, request->source, request->length);
        queue->sectors -= request->sectors;
        done = request->done;
        if (done) {
            ++*done;
            queue->idle = 1;
        } else
            queue->idle = 0;
        request->file = 0;
    }
    if (queue->count > 0) {
        request = &queue->request[queue->read];
        file = request->file;
        seek = request->seek;
        if (seek && *seek < 0) {
            gdFsSeek(file, request->sector, 0);
            *seek = -*seek;
        } else {
            if (queue->idle)
                gdFsSeek(file, request->sector, 0);
            result = gdFsReqRd32(file, request->sectors, request->buffer);
            if (result > 0)
                queue->file = request->file;
            queue->flags = request->flags;
            queue->count--;
            queue->read = (queue->read + 1) & (FILE_REQUESTS - 1);
        }
    }
}

void file_queue_poll(void)
{
    FileQueue *queue;
    FileRequest *request;
    void *file;
    int result;

    if (g_file_work.read_limit == -1 && !gdFsGetWorkHn()) {
        queue = g_file_work.queue;
        if (queue->count > 0) {
            request = &queue->request[queue->read];
            file = request->file;
            result = gdFsReqRd32(file, request->sectors, request->buffer);
            if (result > 0)
                queue->file = request->file;
            queue->count--;
            queue->read = (queue->read + 1) & (FILE_REQUESTS - 1);
        }
    }
}

void file_queue_abort(void)
{
    FileQueue *queue = g_file_work.queue;

    gdFsStopRd(queue->file);
    file_queue_clear();
}

/* Move the ordinary requests back to the paused queue and continue with it. */
void file_queue_resume_paused(void)
{
    FileRequest *to;
    FileWork *work = &g_file_work;
    register FileQueue *queue = work->queue;
    FileRequest *from;
    FileQueue *paused = work->paused_queue;
    int i;
    register int sectors;

    gdFsStopRd(queue->file);
    i = (queue->write - 1) & (FILE_REQUESTS - 1);
    queue->count++;
    while (queue->count > 0) {
        from = &queue->request[i];
        if (!(from->flags & 2) && from->file) {
            paused->count++;
            paused->read = (paused->read - 1) & (FILE_REQUESTS - 1);
            to = &paused->request[paused->read];
            to->file = from->file;
            to->sector = from->sector;
            to->buffer = from->buffer;
            to->sectors = sectors = from->sectors;
            queue->sectors -= sectors;
            paused->sectors += sectors;
            to->seek = from->seek;
            to->done = from->done;
            to->flags = from->flags;
            to->source = from->source;
            to->dest = from->dest;
            to->length = from->length;
        }
        from->file = 0;
        queue->count--;
        i = (i - 1) & (FILE_REQUESTS - 1);
    }
    queue->read = queue->write;
    paused->idle = queue->idle = 1;
    work->queue = paused;
    work->paused_queue = queue;
    work->bgm_start_pending = 0;
    work->read_limit = -1;
    if (paused->count > 0)
        file_queue_advance(0);
}
