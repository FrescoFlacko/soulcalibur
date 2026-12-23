/* @unit 8c0a8600-8c0a8a80 -round=zero -speed */
#include "game/stream.h"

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

int stream_open(Stream *s, int *banks, char **buffers, int channels)
{
    int i, result;

    if (s == 0)
        return 1;
    if (s->state == 0)
        return 3;
    if (channels > 2)
        channels = 2;
    for (i = 0; i < channels; i++) {
        sdMemBlkCreate(&s->channel[i].block);
        result = sdSndMemGetBankStat(0x52535053, *banks, &s->channel[i].bank_address, &s->channel[i].bank_size);
        if (result == 0x9000001)
            return 4;
        if (s->channel[i].bank_size != s->channel[0].bank_size)
            return 5;
        s->channel[i].id = *banks++;
        s->channel[i].buffer = buffers[i];
    }
    if (channels == 1) {
        result = sdPstmOpenPort(&s->port, 1, s->channel[0].id);
        if (s->port == 0)
            return result;
    } else if (channels == 2) {
        result = sdPstmOpenPort(&s->port, 2, s->channel[0].id, s->channel[1].id);
        if (s->port == 0)
            return result;
    } else
        return 2;
    sdPstmSetUseCh(s->port, channels);
    sdPstmSetBaseVol(s->port, s->volume);
    s->state = 2;
    s->allocated = 0;
    s->channels = channels;
    return 0;
}

int stream_set_format(Stream *s, int rate, int bits)
{
    int octaves, octave;
    float speed, ratio;

    if (s == 0)
        return 1;
    if (s->state == 0)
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
    s->pitch = powf(2.0f, (float)-octave) * speed * 1024.0f / 44100.0f - 1024.0f;
    s->pitch += octave << 11;
    if (bits == 4 || bits == 8 || bits == 16)
        s->bits = bits;
    else
        return 6;
    s->rate = rate;
    s->volume = 104;
    s->block_size = 0x4000;
    return 0;
}

int stream_open_files(Stream *s, char **names, int start, int end, int offset)
{
    int i;
    int bits;
    int size;
    void *file;
    float seconds;

    if (s == 0)
        return 1;
    if (s->state == 0)
        return 3;
    for (i = 0; *names; ) {
        file = s->channel[i].file;
        if (file)
            gdFsClose(file);
        if ((file = gdFsOpen(*names++, 0)) != 0) {
            gdFsGetFileSize(file, &size);
            s->channel[i].file = file;
            gdFsEntryRdEndFunc(file, file_queue_advance, 0);
            i++;
            if (i >= 2)
                break;
        }
    }
    if (i == 0)
        return 19;
    size &= ~31;
    s->size = size;
    s->channels = i;
    if (i == 1)
        sdPstmSetPan(s->port, s->channel[0].id, 0, 0);
    else {
        sdPstmSetPan(s->port, s->channel[0].id, -127, 0);
        sdPstmSetPan(s->port, s->channel[1].id, 127, 0);
    }
    bits = s->bits;
    start = start * bits / 8;
    start &= ~31;
    end = end * bits / 8 & ~31;
    if (start >= 0 && end - start >= 0x4000) {
        s->loop = 1;
        if (start > size)
            start = 0;
        if (end > size)
            end = size;
    } else {
        s->loop = 0;
        start = 0;
        end = size;
    }
    s->start = start;
    s->end = end;
    s->loop_start = start;
    s->loop_end = end;
    size = size * 8 / bits;
    size &= ~31;
    s->samples = size;
    seconds = size;
    seconds /= s->rate;
    seconds += 0.017f;
    seconds /= 0.00028f;
    s->length = (int)seconds;
    s->offset = offset;
    return 0;
}
