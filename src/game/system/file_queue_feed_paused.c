/* @unit 8c0ad040-8c0ad160 @fill NOP:00 -round=zero -speed */
/* Goes on with a disc read that was paused for a sound stream. */
#include "game/file.h"

extern int g_file_queue_dummy_done;

/* Hand the next piece of a paused request to the active queue. */
void file_queue_feed_paused(void)
{
    FileWork *work = &g_file_work;
    int count;
    FileQueue *queue = work->queue;
    FileQueue *paused = work->paused_queue;
    FileRequest *from;
    int write;
    FileRequest *to;
    int rest;
    register int sectors;
    register int *done;
    int size;

    if (paused->count > 0 && queue->sectors <= 16) {
        queue->count += 1;
        write = queue->write;
        to = &queue->request[write];
        queue->write = (FILE_REQUESTS - 1) & (write + 1);
        from = &paused->request[paused->read];
        rest = from->sectors * 2048;
        size = work->read_limit;
        if (rest < size)
            size = rest;
        to->file = from->file;
        to->sector = from->sector;
        to->buffer = from->buffer;
        sectors = size / 2048;
        count = sectors;
        to->sectors = count;
        queue->sectors += sectors;
        paused->sectors -= sectors;
        to->seek = from->seek;
        done = from->done;
        if (done == 0)
            done = &g_file_queue_dummy_done;
        to->done = done;
        to->flags = from->flags;
        to->source = from->source;
        to->dest = from->dest;
        to->length = from->length;
        rest -= size;
        if (rest == 0) {
            paused->count--;
            paused->read = (paused->read + 1) & (FILE_REQUESTS - 1);
            from->file = 0;
        } else {
            from->sector += sectors;
            from->buffer += size;
            from->sectors = rest / 2048;
        }
    }
}
