/* @unit 8c0a8ba0-8c0a9ae0 @fill NOP:00 -round=zero -speed */
/* Sound streams from the disc: start, refill, pause, stop, volume, pan and loop points. */
#include "game/stream.h"
#include "game/sc_ui_defs.h"

#define SECTOR_MASK 2047 /* a disc sector has 2048 bytes */

typedef struct {
    int unk[6];
    int flags;
} PstmStat;

extern int g_sound_test_active;
extern void sdPstmStop(void *port);
extern int sdPstmSetBaseVol(void *port, signed char vol);
extern int sdPstmSetVol(void *port, signed char channel, signed char vol, int time);
extern int sdPstmSetPan(void *port, int id, signed char pan, int time);
extern int sdPstmSetFxCh(void *port, signed char channel, signed char level);
extern int sdPstmSetFxLev(void *port, signed char level);
extern int sdPstmSetDrctLev(void *port, signed char level);
extern void sdPstmResetPrm(void *port);
extern void sdMemBlkDestroy(void *block);
extern void syMalloc_default_free(void *p);
extern int syTmrGetCount(void);
extern void file_queue_resume_paused(void);
extern void sound_test_clear_waveform(void);
extern int file_queue_add(void *file, int offset, char *buffer, int size, int *done, int *error,
                          int retries, int arg);
extern void file_queue_feed_paused(void);
extern void stream_on_transfer_done(Stream *s);
extern void sound_test_analyze_samples(char *left, char *right, int samples);
extern int syTmrMicroToCount(int usec);
extern void sdMemBlkSetPrm(void *block, char *src, int size, void (*done)(Stream *s), Stream *s);
extern void sdPstmGetStat(void *port, int channel, PstmStat *stat);
extern void sdPstmIsTransferWaveData(void *port, int channel, int size, int *ready);
extern void sdPstmTransferWaveData(void *port, int channel, void *block);
extern int sdPstmPlay(void *port, int format, int pitch, int time);

void stream_on_transfer_done(Stream *stream)
{
    stream->transfers++;
}

/* Start reading the first two blocks of every channel. */
int stream_start(Stream *stream, int play_time)
{
    int size, total, offset, i, state;
    int result;
    void *file;

    if (stream == 0)
        return 1;
    state = stream->state;
    if (state != SC_STREAM_OPEN && state != SC_STREAM_STOPPED)
        return 7;
    size = stream->block_size;
    if (stream->channel[0].bank_size < size) {
        size = stream->channel[0].bank_size;
        stream->block_size = size;
    }
    sdPstmIsTransferWaveData(stream->port, 0, size, &result);
    if (result != 1)
        return 8;
    stream->play_time = play_time;
    offset = (stream->offset + SECTOR_MASK) & ~SECTOR_MASK;
    total = size * 2;
    if (offset + total >= stream->end) {
        if (stream->loop == 1)
            offset = (stream->start + SECTOR_MASK) & ~SECTOR_MASK;
        else
            offset = 0;
    }
    stream->offset = total + offset;
    stream->position = offset;
    stream->current = 0;
    stream->previous = 0;
    stream->buffer_offset = 0;
    stream->reads[0] = 1;
    stream->reads[1] = stream->channels + 1;
    stream->bank_offset = 0;
    stream->filled[1] = stream->filled[0] = size;
    stream->waiting = 1;
    stream->transfers = stream->channels;
    for (i = 0; i < stream->channels; i++) {
        file = stream->channel[i].file;
        file_queue_add(file, offset, stream->channel[i].buffer, total, stream->reads, stream->reads,
                       2, 0);
    }
    stream->state = SC_STREAM_PLAYING;
}

/* Keeps one stream running; called again and again. There are two buffers of 16 KB per channel: while one is sent
 * to the sound chip in pieces of up to 4 KB, the other is filled from the disc. */
void stream_service(Stream *stream)
{
    PstmStat stat;
    int ready;
    int current, next, size, left, i, format, error, length, offset;

    if (stream->callback_on == 1 && stream->callback)
        stream->callback(stream);
    if (!stream->waiting) {
        sdPstmGetStat(stream->port, 0, &stat);
        if (!(stat.flags & 1))
            return;
    }
    current = stream->current;
    /* The current buffer is read and the last piece is sent. */
    if (stream->reads[current] == stream->channels + 1 && stream->transfers == stream->channels) {
        size = stream->filled[current];
        /* It is used up: change to the other one. */
        if (!size) {
            stream->current ^= 1;
            stream->buffer_offset = (stream->position & SECTOR_MASK) + stream->current * 0x4000;
        } else {
            if (!stream->waiting) {
                left = stream->channel[0].bank_size - stream->bank_offset;
                if (size > 4096)
                    size = 4096;
                if (left < size)
                    size = left;
                sdPstmIsTransferWaveData(stream->port, 0, size, &ready);
                if (ready != 1)
                    return;
            }
            stream->transfers = 0;
            for (i = 0; i < stream->channels; i++) {
                sdMemBlkSetPrm(stream->channel[i].block,
                               stream->channel[i].buffer + stream->buffer_offset, size,
                               stream_on_transfer_done, stream);
                sdPstmTransferWaveData(stream->port, i, stream->channel[i].block);
            }
            if (g_sound_test_active && size == 4096)
                sound_test_analyze_samples(stream->channel[0].buffer + stream->buffer_offset,
                                           stream->channel[1].buffer + stream->buffer_offset, 2048);
            /* The first piece is there: start to play. */
            if (stream->waiting) {
                if (stream->bits == 4)
                    format = 2;
                else if (stream->bits == 8)
                    format = 0;
                else
                    format = 1;
                error = sdPstmPlay(stream->port, format, stream->pitch, stream->play_time);
                if (error)
                    stream->state = SC_STREAM_STOPPED;
                else {
                    stream->waiting = 0;
                    stream->start_time = syTmrGetCount();
                }
            }
            /* Go on, and loop or stop at the end. */
            stream->buffer_offset += size;
            stream->bank_offset += size;
            if (stream->bank_offset == stream->channel[0].bank_size)
                stream->bank_offset = 0;
            stream->position += size;
            if (stream->position == stream->end) {
                if (stream->loop == 1) {
                    stream->position = stream->start;
                    stream->start_time = syTmrGetCount() + syTmrMicroToCount(34000);
                } else
                    stream->state = SC_STREAM_ENDED;
            }
            stream->filled[current] -= size;
            if (current != stream->previous) {
                stream->reads[stream->previous] = 0;
                stream->previous = current;
            }
        }
    }
    /* Fill the other buffer. */
    next = stream->current ^ 1;
    if (!stream->reads[next]) {
        offset = stream->offset;
        length = stream->block_size - (offset & SECTOR_MASK);
        if (offset + length >= stream->end)
            length = stream->end - offset;
        stream->reads[next]++;
        for (i = 0; i < stream->channels; i++)
            file_queue_add(stream->channel[i].file, offset & -2048,
                           stream->channel[i].buffer + next * 0x4000, length + SECTOR_MASK,
                           &stream->reads[next], &stream->reads[next], 2, 0);
        file_queue_feed_paused();
        stream->offset += length;
        if (stream->offset == stream->end && stream->loop == 1)
            stream->offset = stream->start;
        stream->filled[next] = length;
    }
}

void stream_finish(Stream *stream)
{
    stream->state = SC_STREAM_STOPPED;
    sdPstmStop(stream->port);
    stream->offset = 0;
    file_queue_resume_paused();
    if (g_sound_test_active)
        sound_test_clear_waveform();
}

void stream_update_all(void)
{
    int i;

    for (i = 0; i < STREAMS; i++) {
        switch (g_streams[i].state) {
        case SC_STREAM_PLAYING:
            stream_service(&g_streams[i]);
            break;
        case SC_STREAM_ENDED:
            stream_finish(&g_streams[i]);
            break;
        }
    }
}

int stream_pause(Stream *stream)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    stream->state = SC_STREAM_STOPPED;
    sdPstmStop(stream->port);
    file_queue_resume_paused();
    return 0;
}

int stream_stop(Stream *stream)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    stream->state = SC_STREAM_STOPPED;
    sdPstmStop(stream->port);
    stream->offset = 0;
    file_queue_resume_paused();
    if (g_sound_test_active)
        sound_test_clear_waveform();
    return 0;
}

int stream_close(Stream *stream)
{
    int i;

    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (stream->copies > 0)
        return 10;
    for (i = 0; i < stream->channels; i++) {
        if (stream->allocated == 1)
            syMalloc_default_free(stream->channel[i].buffer);
        stream->channel[i].unk_08 = 0;
        stream->channel[i].unk_0C = 0;
        sdMemBlkDestroy(stream->channel[i].block);
    }
    stream->port = 0;
    stream->state = SC_STREAM_FREE;
    stream->channels = 1;
    stream->position = 0;
    stream->volume = 104;
    stream->rate = 44100;
    stream->pitch = 0;
    stream->block_size = 0x1000;
    stream->loop = 0;
    if (stream->owner_copies)
        (*stream->owner_copies)--;
    return 0;
}

int stream_set_base_volume(Stream *stream, int vol)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (vol < 0 || vol > 127)
        return 11;
    stream->volume = vol;
    sdPstmSetBaseVol(stream->port, vol);
    return 0;
}

int stream_set_volume(Stream *stream, int vol, int time)
{
    int i;

    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (vol < -127 || vol > 127)
        return 11;
    if (time < 0 || time > 32767)
        return 12;
    for (i = 0; i < stream->channels; i++)
        sdPstmSetVol(stream->port, i, vol, time);
    return 0;
}

int stream_set_pan(Stream *stream, int pan, int time)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (pan < -127 || pan > 127)
        return 13;
    if (time < 0 || time > 32767)
        return 12;
    sdPstmSetPan(stream->port, stream->channel[0].id, pan, time);
    return 0;
}

int stream_set_fx_send(Stream *stream, int channel, int fx_level, int level)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (channel < 0 || channel > 15)
        return 14;
    if (fx_level < 0)
        fx_level = 0;
    if (fx_level > 127)
        fx_level = 127;
    sdPstmSetFxCh(stream->port, channel, fx_level);
    if (level < -127)
        level = -127;
    if (level > 127)
        level = 127;
    sdPstmSetFxLev(stream->port, level);
    return 0;
}

int stream_set_direct_level(Stream *stream, int level)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (level < -127)
        level = -127;
    if (level > 127)
        level = 127;
    return sdPstmSetDrctLev(stream->port, level);
}

int stream_set_loop(Stream *stream, int loop)
{
    int result;

    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (stream->state != SC_STREAM_PLAYING)
        return 0;
    result = 0;
    if (loop) {
        if (stream->offset < stream->loop_end) {
            stream->start = stream->loop_start;
            stream->end = stream->loop_end;
            stream->loop = loop;
        } else
            result = -1;
    } else {
        stream->start = 0;
        stream->end = stream->size;
        stream->loop = loop;
    }
    return result;
}

int stream_set_block_size(Stream *stream, int size)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    size &= ~0x8ff;
    if (size > stream->channel[0].bank_size)
        return 18;
    stream->block_size = size;
    return 0;
}

int stream_set_position(Stream *stream, int sample)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (sample > stream->size * 8 / stream->bits)
        return 16;
    stream->position = sample * stream->bits / 8 & -32;
    return 0;
}

int stream_set_loop_start(Stream *stream, int sample)
{
    float samples;

    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (sample > stream->size * 8 / stream->bits)
        return 16;
    sample = sample * stream->bits / 8 & -32;
    stream->start = sample;
    samples = (stream->end - sample) * 8 / stream->bits;
    stream->length = (unsigned int)((samples / (float)stream->rate + 0.017f) / 0.00028f);
    return 0;
}

int stream_set_loop_end(Stream *stream, int sample)
{
    float samples;

    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (sample > stream->size * 8 / stream->bits)
        return 16;
    sample = sample * stream->bits / 8 & -32;
    stream->end = sample;
    samples = (sample - stream->start) * 8 / stream->bits;
    stream->length = (unsigned int)((samples / (float)stream->rate + 0.017f) / 0.00028f);
    return 0;
}

int stream_reset_loop_end(Stream *stream)
{
    float samples;

    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    stream->end = stream->size;
    samples = (stream->end - stream->start) * 8 / stream->bits;
    stream->length = (unsigned int)((samples / (float)stream->rate + 0.017f) / 0.00028f);
    return 0;
}

int stream_set_callback(Stream *stream, void (*callback)(Stream *stream))
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    if (callback && stream->callback)
        return 17;
    stream->callback = callback;
    if (!callback) {
        stream->callback_on = 0;
        sdPstmResetPrm(stream->port);
    }
    return 0;
}

int stream_enable_callback(Stream *stream, int mode)
{
    if (!stream)
        return 1;
    if (!stream->state)
        return 3;
    stream->callback_on = mode;
    if (mode == 1)
        stream->time = syTmrGetCount();
    else
        stream->time = 0;
    return 0;
}

int stream_get_state(Stream *stream)
{
    return stream->state;
}
