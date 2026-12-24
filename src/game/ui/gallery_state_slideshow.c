/* @unit 8c056b00-8c056dc0 -round=zero -speed */
/* Art gallery: shows the cards one after the other. */
#include "game/sc_ui_defs.h"

#define SHOW_REQUEST 0 /* step: ask for the next picture */
#define SHOW_WAIT 1 /* until it is loaded and eight seconds have passed */
#define SHOW_CHANGE 2 /* the picture changes behind a fade */
#define SHOW_LEAVE 3 /* for the list of sets */

typedef struct {
    int state;
    int timer;
    char pad_08[0xC];
    int count;
    char pad_18[0x10];
    int step;
    char pad_2C[8];
    int task;
    int want;
    char pad_3C[8];
    int loaded;
    char pad_48[0xBC];
    int picture_tile;
    int width;
    int height;
} Menu;
typedef struct {
    char pad_00000[0xD8A58];
    int slide_index;
    int leaving;
    short slide_order[1];
} Work;
typedef struct {
    char pad_000000[0x2C8000];
    char work[1];
} Net;
typedef struct {
    unsigned short unk_00;
    volatile unsigned short trigger;
} Pad;

extern Menu g_mode_work;
extern Net *g_work_ram;
extern Pad *g_match_pads[2];
extern float g_scroll_plane_depth;
extern int g_task_current;
extern char k_task_name_gallery_blackout[];
extern void gallery_upload_current_picture(void);
extern void scroll_fit_image(int, int, int);
extern void bgm_fade_in(int);
extern void bgm_play(int);
extern void fade_start(int, int);
extern void file_queue_abort(void);
extern void bgm_stop(void);
extern void midi_start_song(int);
extern void bgm_fade_out(int);
extern int task_create(int, int, void (*)(void), char *);
extern void gallery_blackout_task(void);
extern void scroll_draw(void);

#define WORK ((Work *)(g_work_ram->work + 0x262000))

/* Shows the owned cards one after the other, with music, until B is pressed. */
void gallery_state_slideshow(void)
{
    register int frames;

    if (g_mode_work.timer == 0) {
        if (g_mode_work.want == 0) {
            gallery_upload_current_picture();
            scroll_fit_image(g_mode_work.width, g_mode_work.height, g_mode_work.picture_tile);
            g_scroll_plane_depth = 100.0f;
            bgm_fade_in(0);
            bgm_play(SC_BGM_GALLERY_SLIDESHOW);
            fade_start(SC_FADE_FROM_BLACK, 96);
            g_mode_work.step = SHOW_REQUEST;
            g_mode_work.count = 0;
            WORK->leaving = 0;
        } else {
            g_mode_work.timer--;
            return;
        }
    }
    if (g_mode_work.timer > 60)
        g_mode_work.timer = 60;
    frames = g_mode_work.count++;
    switch (g_mode_work.step) {
    case SHOW_REQUEST:
        if (g_mode_work.timer >= 60) {
            /* The order ends with -1: start again. */
            int card = WORK->slide_order[++WORK->slide_index];
            if (card < 0) {
                card = WORK->slide_order[WORK->slide_index = 0];
            }
            g_mode_work.step = SHOW_WAIT;
            g_mode_work.want = card;
        }
        break;
    case SHOW_WAIT:
        if (g_mode_work.want == 0 && frames >= 480) {
            g_mode_work.step = SHOW_CHANGE;
            fade_start(SC_FADE_TO_BLACK, 96);
            g_mode_work.count = 0;
        }
        break;
    case SHOW_CHANGE:
        if (frames > 96) {
            gallery_upload_current_picture();
            scroll_fit_image(g_mode_work.width, g_mode_work.height, g_mode_work.picture_tile);
            g_scroll_plane_depth = 100.0f;
            g_mode_work.step = SHOW_REQUEST;
            fade_start(SC_FADE_FROM_BLACK, 96);
            g_mode_work.count = 0;
        }
        break;
    case SHOW_LEAVE:
        if (frames > 48) {
            file_queue_abort();
            bgm_stop();
            midi_start_song(0);
            g_mode_work.loaded = -1;
            g_mode_work.want = 0;
            g_mode_work.state = SC_GALLERY_CATEGORY_LIST;
            return;
        }
        break;
    }
    if (WORK->leaving == 0 && (g_match_pads[0]->trigger & SC_PAD_CANCEL)) {
        WORK->leaving = 1;
        bgm_fade_out(0x300);
        g_mode_work.count = 0;
        g_mode_work.step = SHOW_LEAVE;
        g_task_current = g_mode_work.task;
        task_create(SC_TASK_KIND_SELF_DRAWN, 1, gallery_blackout_task,
                    k_task_name_gallery_blackout);
    }
    scroll_draw();
}
