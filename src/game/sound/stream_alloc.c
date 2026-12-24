/* @unit 8c0a8540-8c0a8600 -round=zero -speed */
/* Takes a free stream from the pool. */
#include "game/stream.h"
#include "game/sc_ui_defs.h"

void stream_init_all(void)
{
    int i, j;

    for (i = 0; i < STREAMS; i++) {
        g_streams[i].port = 0;
        g_streams[i].state = SC_STREAM_FREE;
        g_streams[i].channels = 1;
        g_streams[i].position = 0;
        g_streams[i].volume = 104;
        g_streams[i].rate = 44100;
        g_streams[i].pitch = 0;
        g_streams[i].block_size = 0x1000;
        g_streams[i].loop = 0;
        for (j = 0; j < 2; j++) {
            g_streams[i].channel[j].buffer = 0;
            g_streams[i].channel[j].unk_08 = 0;
            g_streams[i].channel[j].unk_0C = 0;
            g_streams[i].channel[j].file = 0;
        }
    }
}

Stream *stream_alloc(void)
{
    int i;
    Stream *stream = g_streams;

    for (i = 0; i < STREAMS; stream++, i++)
        if (!stream->state)
            break;
    if (i == STREAMS)
        stream = 0;
    else
        stream->state = SC_STREAM_ALLOCATED;
    return stream;
}
