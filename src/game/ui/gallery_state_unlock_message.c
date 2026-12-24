/* @unit 8c056900-8c056b00 -round=zero -speed */
/* Art gallery: the message about a new unlock. */
#include "game/sc_ui_defs.h"

typedef struct {
    char lines[0xe80];
    char unk_E80[64];
} Names;
typedef struct {
    short count;
    char unk_02[6];
    char names[1][64];
} List;
typedef struct {
    int mode;
    int timer;
    char unk_08[12];
    int count;
    char unk_18[8];
    int midi_pack;
    char unk_24[28];
    int picture;
    int loaded;
    char unk_48[36];
    List *entry;
    int unk_70;
    int texture[36];
    int picture_tile;
} State;
typedef struct {
    char unk_00000[0x96000];
    char tex[33][0x2000];
    char pad[0x224];
    int kind;
    int no;
} Sub;
extern State g_mode_work;
typedef struct {
    char unk_000000[0x2c8000];
    char sub[0x33b238];
    Names names;
} Work;
extern Work *g_work_ram;
extern int g_match_pads[];
extern int g_system_language;
extern short g_scroll_plane;
extern void unlock_notice_init(int, int, int, int);
extern int unlock_notice_update(void);
extern void fade_start(int, int);
extern void file_queue_abort(void);
extern void bgm_stop(void);
extern void texture_reset_human_page(void);
extern void midi_fade_in(int);
extern unsigned short scroll_load_texture(int, int, int, unsigned, void *);

#define SUB ((Sub *)(g_work_ram->sub + ofs))

/* Runs the sub-state until it finishes, then uploads the textures and moves on. */
void gallery_state_unlock_message(void)
{
    int flag;
    int i;
    int ofs = 0x262000;
    List *list;
    int line_offset;

    if (g_mode_work.timer == 0) {
        unlock_notice_init(SUB->kind, SUB->no, g_mode_work.midi_pack, g_match_pads[0]);
    }
    flag = unlock_notice_update();
    if (g_mode_work.count == 0) {
        if (flag) {
            g_mode_work.count++;
            fade_start(SC_FADE_TO_BLACK, 16);
        }
    } else if (g_mode_work.count++ > 16) {
        list = g_mode_work.entry;
        file_queue_abort();
        bgm_stop();
        texture_reset_human_page();
        g_scroll_plane = 80;
        for (i = 0; i < list->count; i++)
            g_mode_work.texture[i] =
                scroll_load_texture(64, 48, SC_TEXTURE_YUV, 0x80000000, SUB->tex[i]);
        g_mode_work.picture_tile = 112;
        g_mode_work.loaded = 0;
        g_mode_work.unk_70 = 1;
        line_offset = 0xe80;
        _builtin_strcpy(g_work_ram->names.lines + line_offset, list->names[g_system_language - 1]);
        g_mode_work.picture = -1;
        g_mode_work.mode = 2;
        midi_fade_in(768);
        fade_start(SC_FADE_FROM_BLACK, 48);
    }
}
