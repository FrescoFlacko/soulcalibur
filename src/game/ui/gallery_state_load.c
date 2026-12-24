/* @unit 8c053e00-8c054000 -round=zero -speed */
/* Art gallery: waits for its data, turns the offsets in it into pointers and starts the music. */
#include "game/sc_ui_defs.h"
typedef struct {
    char unk_00[200];
    int part[4];
} Model;
typedef struct {
    short count;
    char unk_02[262];
    int model[1];
} Set;
typedef struct {
    int count, size, tex;
    int set[1];
} Pack;
typedef struct {
    char c[0xda338];
} Buf;
typedef struct {
    char unk_00000[0xd4000];
    char heap[0x421c];
    int unk_D821C;
} Work;
typedef struct {
    char unk_000000[0x2c8000];
    char sub[1];
} Net;
typedef struct {
    int unk_00;
} Save;
extern struct {
    int state;
    char unk_04[0x18];
    int work_buffer, midi_pack;
    Pack *pack;
    char unk_28[12];
    int task;
    char unk_38[44];
    int unk_64;
} g_mode_work;
extern struct {
    char unk_000[576];
    int load_done;
} g_system;
extern Net *g_work_ram;
#define SUB ((Work *)((int)(*n)->sub + ofs))
extern Save g_mission_save;
extern char k_task_name_gallery_screen_dimmer[];
extern void sound_read_midi_pack(int, int, int *), jpeg_decode(int, int, void *, void *);
extern void scroll_reset(void), task_pool_init(void *, int), gallery_screen_dimmer_task(void),
    game_exit_if_requested(void), sound_download_midi_pack(int), file_queue_abort(void),
    bgm_stop(void), midi_start_song(int);
extern const char gallery_set_category_open;
extern int task_create(int, int, void (*)(void), char *);
#define align32(p) ((int)((char *)(p) + 31) & -32)
void gallery_state_load(void)
{
    int done;
    int texture[7];
    int v, i, j, k, *part_link;
    int ofs;
    Net **n;
    Pack *pack;
    Set *set;
    Model *model;
    if (!g_system.load_done)
        return;
    done = 0;
    g_system.load_done = 0;
    g_mode_work.state = SC_GALLERY_CATEGORY_LIST;
    pack = g_mode_work.pack;
    g_mode_work.work_buffer = align32(pack->size + (int)pack);
    g_mode_work.midi_pack = align32(g_mode_work.work_buffer + 0xda338);
    sound_read_midi_pack(g_mode_work.midi_pack, 0, &done);
    for (i = 0; i < pack->count; i++) {
        set = (Set *)pack->set[i];
        set = (Set *)((int)set + (int)pack);
        pack->set[i] = (int)set;
        for (j = 0; j < set->count; j++) {
            model = (Model *)(set->model[j] + (int)pack);
            set->model[j] = (int)model;
            if (model->part)
                for (k = 0, part_link = model->part; k < 4; k++, part_link++) {
                    v = *part_link + (int)pack;
                    *part_link = v;
                }
        }
    }
    for (i = pack->count; i < 17; i++) {
        char *w = (char *)&g_mission_save;
        ((void (*)(char *, int, int)) & gallery_set_category_open)(w, i, 0);
    }
    ofs = 0x262000;
    n = &g_work_ram;
    if (pack->tex) {
        int *w = texture;
        v = (int)pack + pack->tex;
        jpeg_decode(v, 0x96000, SUB, w);
    }
    scroll_reset();
    g_mode_work.unk_64 = 4;
    task_pool_init(SUB->heap, 64);
    g_mode_work.task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, gallery_screen_dimmer_task,
                                   k_task_name_gallery_screen_dimmer);
    SUB->unk_D821C = 0;
    while (!done)
        game_exit_if_requested();
    sound_download_midi_pack(g_mode_work.midi_pack);
    file_queue_abort();
    bgm_stop();
    midi_start_song(0);
}
