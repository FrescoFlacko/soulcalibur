/* @unit 8c0a8a80-8c0a8ba0 -round=zero -speed */
#include "game/stream.h"

extern void sdMemBlkCreate(void *block);

/* Copy a stream so that it can play a second time. */
Stream *stream_duplicate(Stream *source)
{
    int i, j;
    Stream *copy;

    for (i = 0; i < STREAMS; i++)
        if (g_streams[i].state == 0)
            break;
    if (i == STREAMS)
        return 0;
    copy = &g_streams[i];
    copy->size = source->size;
    copy->position = 0;
    copy->channels = source->channels;
    copy->volume = source->volume;
    copy->unk_70 = source->unk_70;
    copy->block_size = source->block_size;
    copy->loop = source->loop;
    copy->start = source->start;
    copy->end = source->end;
    copy->copies = 0;
    source->copies++;
    copy->owner_copies = &source->copies;
    for (j = 0; j < source->channels; j++) {
        copy->channel[j].buffer = source->channel[j].buffer;
        copy->channel[j].unk_08 = source->channel[j].unk_08;
        copy->channel[j].unk_0C = source->channel[j].unk_0C;
        sdMemBlkCreate(&copy->channel[j].block);
    }
    copy = &g_streams[i];
    copy->rate = source->rate;
    copy->pitch = source->pitch;
    copy->bits = source->bits;
    copy->state = 1;
    return copy;
}
