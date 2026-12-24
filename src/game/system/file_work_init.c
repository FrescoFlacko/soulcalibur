/* @unit 8c0a5b00-8c0a5bc0 @fill NOP:00 -round=zero -speed */
/* Start values of the file reader. */
#include "game/file.h"

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    char unk_000[1088];
    Vec4 vectors[2]; /* 0x440 */
    char unk_460[8];
    int color; /* 0x468 */
    float unk_46C;
} Screen;
typedef struct {
    char unk_00000[0x7AFE0];
    char file_buffer[4];
} Stage;

extern Stage *g_work_ram;
extern Screen g_system;
extern char g_file_init_label[];

/* Set up the file work with its two read queues, and the screen colour. */
void file_work_init(void)
{
    Vec4 *vector;
    FileQueue *queue;

    g_file_work.memory = g_work_ram->file_buffer;
    vector = g_system.vectors;
    vector->x = 0.0f;
    vector->y = 8.0f;
    vector->z = 0.1f;
    vector->w = 10.0f;
    vector++;
    vector->x = 0.0f;
    vector->y = 0.0f;
    vector->z = 0.1f;
    vector->w = 10.0f;
    queue = g_file_queues;
    g_file_work.queue = queue++;
    g_file_work.paused_queue = queue;
    g_file_work.track_name = g_file_init_label;
    g_file_work.track = -1;
    g_file_work.sound_test_active = 0;
    g_system.unk_46C = 0.0f;
    g_system.color = 0xE4E1C0;
}
