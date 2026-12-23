/* @unit 8c056b00-8c056dc0 -round=zero -speed */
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
typedef struct { char pad_00000[0xD8A58]; int slide_index; int leaving; short slide_order[1]; } Work;
typedef struct { char pad_000000[0x2C8000]; char work[1]; } Net;
typedef struct { unsigned short unk_00; volatile unsigned short trigger; } Pad;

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

void gallery_state_slideshow(void)
{
    register int n;

    if (g_mode_work.timer == 0) {
        if (g_mode_work.want == 0) {
            gallery_upload_current_picture();
            scroll_fit_image(g_mode_work.width, g_mode_work.height, g_mode_work.picture_tile);
            g_scroll_plane_depth = 100.0f;
            bgm_fade_in(0);
            bgm_play(50);
            fade_start(5, 96);
            g_mode_work.step = 0;
            g_mode_work.count = 0;
            WORK->leaving = 0;
        } else {
            g_mode_work.timer--;
            return;
        }
    }
    if (g_mode_work.timer > 60)
        g_mode_work.timer = 60;
    n = g_mode_work.count++;
    switch (g_mode_work.step) {
    case 0:
        if (g_mode_work.timer >= 60) {
            int k = WORK->slide_order[++WORK->slide_index];
            if (k < 0) {
                k = WORK->slide_order[WORK->slide_index = 0];
            }
            g_mode_work.step = 1;
            g_mode_work.want = k;
        }
        break;
    case 1:
        if (g_mode_work.want == 0 && n >= 480) {
            g_mode_work.step = 2;
            fade_start(6, 96);
            g_mode_work.count = 0;
        }
        break;
    case 2:
        if (n > 96) {
            gallery_upload_current_picture();
            scroll_fit_image(g_mode_work.width, g_mode_work.height, g_mode_work.picture_tile);
            g_scroll_plane_depth = 100.0f;
            g_mode_work.step = 0;
            fade_start(5, 96);
            g_mode_work.count = 0;
        }
        break;
    case 3:
        if (n > 48) {
            file_queue_abort();
            bgm_stop();
            midi_start_song(0);
            g_mode_work.loaded = -1;
            g_mode_work.want = 0;
            g_mode_work.state = 1;
            return;
        }
        break;
    }
    if (WORK->leaving == 0 && (g_match_pads[0]->trigger & 0x20)) {
        WORK->leaving = 1;
        bgm_fade_out(0x300);
        g_mode_work.count = 0;
        g_mode_work.step = 3;
        g_task_current = g_mode_work.task;
        task_create(8, 1, gallery_blackout_task, k_task_name_gallery_blackout);
    }
    scroll_draw();
}
