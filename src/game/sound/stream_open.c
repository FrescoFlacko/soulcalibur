/* @unit 8c0a8600-8c0a8a80 -round=zero -speed */
/* Opens sound streams and finds the format of their files. */
#include "game/stream.h"
#include "game/sc_ui_defs.h"

extern void sdMemBlkCreate(void *block);
extern int sdSndMemGetBankStat(int kind, int bank, int *address, int *size);
extern int sdPstmOpenPort(void **port, int count, ...);
extern int sdPstmSetUseCh(void *port, char channels);
extern int sdPstmSetBaseVol(void *port, char volume);
extern int sdPstmSetPan(void *port, int id, int pan, int time);
extern float logf(float x);
extern float powf(float x, float y);
extern void *gdFsOpen(char *name, void *dir);
extern void gdFsClose(void *file);
extern void gdFsEntryRdEndFunc(void *file, void (*func)(int arg), int arg);
extern void gdFsGetFileSize(void *file, int *size);
extern void file_queue_advance(int unused);

int stream_open(Stream *stream, int *banks, char **buffers, int channels)
{
    int i, result;

    if (stream == 0)
        return 1;
    if (stream->state == SC_STREAM_FREE)
        return 3;
    if (channels > 2)
        channels = 2;
    for (i = 0; i < channels; i++) {
        sdMemBlkCreate(&stream->channel[i].block);
        result = sdSndMemGetBankStat(0x52535053, *banks, &stream->channel[i].bank_address,
                                     &stream->channel[i].bank_size);
        if (result == 0x9000001)
            return 4;
        if (stream->channel[i].bank_size != stream->channel[0].bank_size)
            return 5;
        stream->channel[i].id = *banks++;
        stream->channel[i].buffer = buffers[i];
    }
    if (channels == 1) {
        result = sdPstmOpenPort(&stream->port, 1, stream->channel[0].id);
        if (stream->port == 0)
            return result;
    } else if (channels == 2) {
        result = sdPstmOpenPort(&stream->port, 2, stream->channel[0].id, stream->channel[1].id);
        if (stream->port == 0)
            return result;
    } else
        return 2;
    sdPstmSetUseCh(stream->port, channels);
    sdPstmSetBaseVol(stream->port, stream->volume);
    stream->state = SC_STREAM_OPEN;
    stream->allocated = 0;
    stream->channels = channels;
    return 0;
}

int stream_set_format(Stream *stream, int rate, int bits)
{
    int octaves, octave;
    float speed, ratio;

    if (stream == 0)
        return 1;
    if (stream->state == SC_STREAM_FREE)
        return 3;
    speed = rate;
    ratio = speed / 44100.0f;
    octaves = (int)(logf(ratio) / logf(2.0f));
    if (octaves >= 1)
        octave = 1;
    else if (octaves >= 0)
        octave = 0;
    else if (octaves >= -1)
        octave = -1;
    else if (octaves >= -2)
        octave = -2;
    else if (octaves >= -3)
        octave = -3;
    stream->pitch = powf(2.0f, (float)-octave) * speed * 1024.0f / 44100.0f - 1024.0f;
    stream->pitch += octave << 11;
    if (bits == 4 || bits == 8 || bits == 16)
        stream->bits = bits;
    else
        return 6;
    stream->rate = rate;
    stream->volume = 104;
    stream->block_size = 0x4000;
    return 0;
}

/* Opens the one or two files of a stream, one per channel, and works out the size and the loop. start and end are
 * the loop points in samples; a loop under 16 KB plays the whole file once. offset is where to begin. Returns 0, 1
 * without a stream, 3 if it is not ready, or 19 if no file opened. */
int stream_open_files(Stream *stream, char **names, int start, int end, int offset)
{
    int i;
    int bits;
    int size;
    void *file;
    float seconds;

    if (stream == 0)
        return 1;
    if (stream->state == SC_STREAM_FREE)
        return 3;
    for (i = 0; *names;) {
        file = stream->channel[i].file;
        if (file)
            gdFsClose(file);
        if ((file = gdFsOpen(*names++, 0)) != 0) {
            gdFsGetFileSize(file, &size);
            stream->channel[i].file = file;
            gdFsEntryRdEndFunc(file, file_queue_advance, 0);
            i++;
            if (i >= 2)
                break;
        }
    }
    if (i == 0)
        return 19;
    size &= ~31;
    stream->size = size;
    stream->channels = i;
    if (i == 1)
        sdPstmSetPan(stream->port, stream->channel[0].id, 0, 0);
    else {
        sdPstmSetPan(stream->port, stream->channel[0].id, -127, 0);
        sdPstmSetPan(stream->port, stream->channel[1].id, 127, 0);
    }
    /* The loop points in bytes. */
    bits = stream->bits;
    start = start * bits / 8;
    start &= ~31;
    end = end * bits / 8 & ~31;
    if (start >= 0 && end - start >= 0x4000) {
        stream->loop = 1;
        if (start > size)
            start = 0;
        if (end > size)
            end = size;
    } else {
        stream->loop = 0;
        start = 0;
        end = size;
    }
    stream->start = start;
    stream->end = end;
    stream->loop_start = start;
    stream->loop_end = end;
    size = size * 8 / bits;
    size &= ~31;
    /* The length in samples and in ticks of the timer (0.28 ms). */
    stream->samples = size;
    seconds = size;
    seconds /= stream->rate;
    seconds += 0.017f;
    seconds /= 0.00028f;
    stream->length = (int)seconds;
    stream->offset = offset;
    return 0;
}
