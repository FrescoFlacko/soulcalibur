/* @unit 8c0a8ba0-8c0a9ae0 @fill NOP:00 -round=zero -speed */
#include "game/stream.h"

typedef struct { int unk[6]; int flags; } PstmStat;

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
extern int file_queue_add(void *file, int offset, char *buffer, int size, int *done, int *error, int retries, int arg);
extern void file_queue_feed_paused(void);
extern void stream_on_transfer_done(Stream *s);
extern void sound_test_analyze_samples(char *left, char *right, int samples);
extern int syTmrMicroToCount(int usec);
extern void sdMemBlkSetPrm(void *block, char *src, int size, void (*done)(Stream *s), Stream *s);
extern void sdPstmGetStat(void *port, int channel, PstmStat *stat);
extern void sdPstmIsTransferWaveData(void *port, int channel, int size, int *ready);
extern void sdPstmTransferWaveData(void *port, int channel, void *block);
extern int sdPstmPlay(void *port, int format, int pitch, int time);

void stream_on_transfer_done(Stream *s)
{
    s->transfers++;
}

/* Start reading the first two blocks of every channel. */
int stream_start(Stream *s, int play_time)
{
    int size, total, offset, i, state;
    int result;
    void *file;

    if (s == 0)
        return 1;
    state = s->state;
    if (state != 2 && state != 5)
        return 7;
    size = s->block_size;
    if (s->channel[0].bank_size < size) {
        size = s->channel[0].bank_size;
        s->block_size = size;
    }
    sdPstmIsTransferWaveData(s->port, 0, size, &result);
    if (result != 1)
        return 8;
    s->play_time = play_time;
    offset = (s->offset + 2047) & ~2047;
    total = size * 2;
    if (offset + total >= s->end) {
        if (s->loop == 1)
            offset = (s->start + 2047) & ~2047;
        else
            offset = 0;
    }
    s->offset = total + offset;
    s->position = offset;
    s->current = 0;
    s->previous = 0;
    s->buffer_offset = 0;
    s->reads[0] = 1;
    s->reads[1] = s->channels + 1;
    s->bank_offset = 0;
    s->filled[1] = s->filled[0] = size;
    s->waiting = 1;
    s->transfers = s->channels;
    for (i = 0; i < s->channels; i++) {
        file = s->channel[i].file;
        file_queue_add(file, offset, s->channel[i].buffer, total, s->reads, s->reads, 2, 0);
    }
    s->state = 3;
}

void stream_service(Stream *s)
{
    PstmStat stat;
    int ready;
    int current, next, size, left, i, format, error, length, offset;

    if (s->callback_on == 1 && s->callback)
        s->callback(s);
    if (!s->waiting) {
        sdPstmGetStat(s->port, 0, &stat);
        if (!(stat.flags & 1))
            return;
    }
    current = s->current;
    if (s->reads[current] == s->channels + 1 && s->transfers == s->channels) {
        size = s->filled[current];
        if (!size) {
            s->current ^= 1;
            s->buffer_offset = (s->position & 2047) + s->current * 0x4000;
        } else {
            if (!s->waiting) {
                left = s->channel[0].bank_size - s->bank_offset;
                if (size > 4096)
                    size = 4096;
                if (left < size)
                    size = left;
                sdPstmIsTransferWaveData(s->port, 0, size, &ready);
                if (ready != 1)
                    return;
            }
            s->transfers = 0;
            for (i = 0; i < s->channels; i++) {
                sdMemBlkSetPrm(s->channel[i].block, s->channel[i].buffer + s->buffer_offset, size, stream_on_transfer_done, s);
                sdPstmTransferWaveData(s->port, i, s->channel[i].block);
            }
            if (g_sound_test_active && size == 4096)
                sound_test_analyze_samples(s->channel[0].buffer + s->buffer_offset, s->channel[1].buffer + s->buffer_offset, 2048);
            if (s->waiting) {
                if (s->bits == 4)
                    format = 2;
                else if (s->bits == 8)
                    format = 0;
                else
                    format = 1;
                error = sdPstmPlay(s->port, format, s->pitch, s->play_time);
                if (error)
                    s->state = 5;
                else {
                    s->waiting = 0;
                    s->start_time = syTmrGetCount();
                }
            }
            s->buffer_offset += size;
            s->bank_offset += size;
            if (s->bank_offset == s->channel[0].bank_size)
                s->bank_offset = 0;
            s->position += size;
            if (s->position == s->end) {
                if (s->loop == 1) {
                    s->position = s->start;
                    s->start_time = syTmrGetCount() + syTmrMicroToCount(34000);
                } else
                    s->state = 6;
            }
            s->filled[current] -= size;
            if (current != s->previous) {
                s->reads[s->previous] = 0;
                s->previous = current;
            }
        }
    }
    next = s->current ^ 1;
    if (!s->reads[next]) {
        offset = s->offset;
        length = s->block_size - (offset & 2047);
        if (offset + length >= s->end)
            length = s->end - offset;
        s->reads[next]++;
        for (i = 0; i < s->channels; i++)
            file_queue_add(s->channel[i].file, offset & -2048, s->channel[i].buffer + next * 0x4000, length + 2047,
                         &s->reads[next], &s->reads[next], 2, 0);
        file_queue_feed_paused();
        s->offset += length;
        if (s->offset == s->end && s->loop == 1)
            s->offset = s->start;
        s->filled[next] = length;
    }
}

void stream_finish(Stream *s)
{
    s->state = 5;
    sdPstmStop(s->port);
    s->offset = 0;
    file_queue_resume_paused();
    if (g_sound_test_active)
        sound_test_clear_waveform();
}

void stream_update_all(void)
{
    int i;

    for (i = 0; i < STREAMS; i++) {
        switch (g_streams[i].state) {
        case 3:
            stream_service(&g_streams[i]);
            break;
        case 6:
            stream_finish(&g_streams[i]);
            break;
        }
    }
}

int stream_pause(Stream *s)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    s->state = 5;
    sdPstmStop(s->port);
    file_queue_resume_paused();
    return 0;
}

int stream_stop(Stream *s)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    s->state = 5;
    sdPstmStop(s->port);
    s->offset = 0;
    file_queue_resume_paused();
    if (g_sound_test_active)
        sound_test_clear_waveform();
    return 0;
}

int stream_close(Stream *s)
{
    int i;

    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (s->copies > 0)
        return 10;
    for (i = 0; i < s->channels; i++) {
        if (s->allocated == 1)
            syMalloc_default_free(s->channel[i].buffer);
        s->channel[i].unk_08 = 0;
        s->channel[i].unk_0C = 0;
        sdMemBlkDestroy(s->channel[i].block);
    }
    s->port = 0;
    s->state = 0;
    s->channels = 1;
    s->position = 0;
    s->volume = 104;
    s->rate = 44100;
    s->pitch = 0;
    s->block_size = 0x1000;
    s->loop = 0;
    if (s->owner_copies)
        (*s->owner_copies)--;
    return 0;
}

int stream_set_base_volume(Stream *s, int vol)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (vol < 0 || vol > 127)
        return 11;
    s->volume = vol;
    sdPstmSetBaseVol(s->port, vol);
    return 0;
}

int stream_set_volume(Stream *s, int vol, int time)
{
    int i;

    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (vol < -127 || vol > 127)
        return 11;
    if (time < 0 || time > 32767)
        return 12;
    for (i = 0; i < s->channels; i++)
        sdPstmSetVol(s->port, i, vol, time);
    return 0;
}

int stream_set_pan(Stream *s, int pan, int time)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (pan < -127 || pan > 127)
        return 13;
    if (time < 0 || time > 32767)
        return 12;
    sdPstmSetPan(s->port, s->channel[0].id, pan, time);
    return 0;
}

int stream_set_fx_send(Stream *s, int channel, int fx_level, int level)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (channel < 0 || channel > 15)
        return 14;
    if (fx_level < 0)
        fx_level = 0;
    if (fx_level > 127)
        fx_level = 127;
    sdPstmSetFxCh(s->port, channel, fx_level);
    if (level < -127)
        level = -127;
    if (level > 127)
        level = 127;
    sdPstmSetFxLev(s->port, level);
    return 0;
}

int stream_set_direct_level(Stream *s, int level)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (level < -127)
        level = -127;
    if (level > 127)
        level = 127;
    return sdPstmSetDrctLev(s->port, level);
}

int stream_set_loop(Stream *s, int loop)
{
    int result;

    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (s->state != 3)
        return 0;
    result = 0;
    if (loop) {
        if (s->offset < s->loop_end) {
            s->start = s->loop_start;
            s->end = s->loop_end;
            s->loop = loop;
        } else
            result = -1;
    } else {
        s->start = 0;
        s->end = s->size;
        s->loop = loop;
    }
    return result;
}

int stream_set_block_size(Stream *s, int size)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    size &= ~0x8ff;
    if (size > s->channel[0].bank_size)
        return 18;
    s->block_size = size;
    return 0;
}

int stream_set_position(Stream *s, int sample)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (sample > s->size * 8 / s->bits)
        return 16;
    s->position = sample * s->bits / 8 & -32;
    return 0;
}

int stream_set_loop_start(Stream *s, int sample)
{
    float samples;

    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (sample > s->size * 8 / s->bits)
        return 16;
    sample = sample * s->bits / 8 & -32;
    s->start = sample;
    samples = (s->end - sample) * 8 / s->bits;
    s->length = (unsigned int)((samples / (float)s->rate + 0.017f) / 0.00028f);
    return 0;
}

int stream_set_loop_end(Stream *s, int sample)
{
    float samples;

    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (sample > s->size * 8 / s->bits)
        return 16;
    sample = sample * s->bits / 8 & -32;
    s->end = sample;
    samples = (sample - s->start) * 8 / s->bits;
    s->length = (unsigned int)((samples / (float)s->rate + 0.017f) / 0.00028f);
    return 0;
}

int stream_reset_loop_end(Stream *s)
{
    float samples;

    if (!s)
        return 1;
    if (!s->state)
        return 3;
    s->end = s->size;
    samples = (s->end - s->start) * 8 / s->bits;
    s->length = (unsigned int)((samples / (float)s->rate + 0.017f) / 0.00028f);
    return 0;
}

int stream_set_callback(Stream *s, void (*callback)(Stream *s))
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    if (callback && s->callback)
        return 17;
    s->callback = callback;
    if (!callback) {
        s->callback_on = 0;
        sdPstmResetPrm(s->port);
    }
    return 0;
}

int stream_enable_callback(Stream *s, int mode)
{
    if (!s)
        return 1;
    if (!s->state)
        return 3;
    s->callback_on = mode;
    if (mode == 1)
        s->time = syTmrGetCount();
    else
        s->time = 0;
    return 0;
}

int stream_get_state(Stream *s)
{
    return s->state;
}
