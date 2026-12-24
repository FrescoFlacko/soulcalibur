/* @unit 8c08df60-8c08e0a0 @fill NOP:00 -round=zero -speed */
/* Textures for the Japanese font. */
#include "game/sc_ui_defs.h"

typedef struct {
    int unk_00[12];
    int size;
    int unk_34[3];
} Surface; /* 0x40 bytes */
typedef struct {
    int unk_00;
    int state;
    int unk_08[6];
    Surface surface[15];
} Textures;

extern Textures g_text_layout;
extern char k_msg_kanji_already_reserved[], k_msg_kanji_reserve_memory[],
    k_fmt_kanji_reserve_flag_log[], k_msg_kanji_free_unavailable[];
extern void debug_log_stub(char *format, ...);
extern void debug_print_stub(char *format, ...);
extern int texture_get_size_code(int size);
extern int kmCreateTextureSurface(Surface *surface, int width, int height, int type);
extern int kmFreeTexture(Surface *surface);

/* Create the fifteen work textures. */
int kanji_reserve_textures(void)
{
    Textures *work = &g_text_layout;
    Surface *surface;
    int i, failed;

    if (work->state == 222) {
        debug_log_stub(k_msg_kanji_already_reserved);
        return 1;
    }
    debug_log_stub(k_msg_kanji_reserve_memory);
    surface = work->surface;
    failed = 0;
    for (i = 0; i < 15; i++) {
        if (kmCreateTextureSurface(surface, 128, 128, SC_TEXTURE_PALETTE_4BIT) == 3)
            failed = 1;
        surface->size = texture_get_size_code(128) << 3 | texture_get_size_code(128);
        surface++;
    }
    if (failed) {
        surface--;
        for (i = 0; i < 15; i++) {
            kmFreeTexture(surface);
            surface--;
        }
        return -1;
    }
    work->state = 222;
    debug_log_stub(k_fmt_kanji_reserve_flag_log, &work->state, work->state);
    return 0;
}

void kanji_free_textures_unavailable(void)
{
    debug_print_stub(k_msg_kanji_free_unavailable);
}
