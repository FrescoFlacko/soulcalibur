#ifndef STREAM_H
#define STREAM_H

/* Streamed music of the game code at 8C0A8540-8C0A9AE0. */

typedef struct {
    int id;
    char *buffer;
    int unk_08;
    int unk_0C;
    int bank_address;
    int bank_size;
    void *block;
    void *file;
} StreamChannel;                    /* 0x20 bytes */

typedef struct Stream {
    StreamChannel channel[2];
    void *port;                     /* 0x40 */
    int state;
    int channels;
    int size;
    int samples;                    /* 0x50 */
    int position;
    int pitch;
    int rate;
    int length;                     /* 0x60 */
    int start_time;
    int bits;
    int volume;
    int unk_70;
    int block_size;
    int play_time;
    int start;
    int end;                        /* 0x80 */
    int copies;
    int *owner_copies;
    int bank_offset;
    int time;                       /* 0x90 */
    void (*callback)(struct Stream *s);
    int callback_on;
    int loop;
    int allocated;                  /* 0xA0 */
    int reads[2];
    int filled[2];
    int current;
    int previous;
    int offset;
    int buffer_offset;              /* 0xC0 */
    int waiting;
    int pad_C8;
    int loop_start;
    int loop_end;                   /* 0xD0 */
    int transfers;
} Stream;                           /* 0xD8 bytes */

#define STREAMS 1

extern Stream g_streams[STREAMS];

#endif
