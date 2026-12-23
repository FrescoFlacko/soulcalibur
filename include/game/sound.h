#ifndef SOUND_H
#define SOUND_H

/* Sound driver state of the game code at 8C0A6DC0-8C0ABxxx. */

typedef struct ShotNode {
    struct ShotNode *prev;
    struct ShotNode *next;
    int id;
    void *port;
    int age;
} ShotNode;

typedef struct {
    ShotNode *free;
    ShotNode *head;
    ShotNode *tail;
    ShotNode node[8];
    ShotNode *playing[8];           /* 0xAC */
    int delay;                      /* 0xCC */
    int next;                       /* 0xD0 */
} ShotList;

typedef struct {
    char buffer[2][0x8000];
    void *stream;                   /* 0x10000 */
    char *stream_buffer[2];
    ShotList shot;                  /* 0x1000C */
    int heap;                       /* 0x100E0 */
    void *mem;                      /* 0x100E4 */
    void *midi[8];                  /* 0x100E8 */
    int song;                       /* 0x10108 */
    int voice;                      /* 0x1010C */
    int note[16];                   /* 0x10110 */
} SoundWork;

typedef struct {
    char pad_00[0x64];
    int bgm_start_pending;
    int read_limit;
    char pad_6C[0x80 - 0x6C];
    int volume;                     /* 0x80 */
    int track;                      /* 0x84 */
    int track_name;
} StreamWork;

typedef struct {
    int file;
    int pad_04;
    int loop_start;
    int loop_end;
    int volume;
    int fx_program;
    int volume_offset;
    int sample_bits;
    int name;
} StreamTrack;                      /* 0x24 bytes */

typedef struct {
    int level[5];                   /* master, midi, stream, effects, shot */
} VolumeWork;

extern SoundWork g_sound_work;
extern StreamWork g_file_work;
extern VolumeWork g_sound_volumes;

#endif
