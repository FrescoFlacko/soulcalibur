/* @unit 8c035380-8c035620 -round=zero -speed */
/* Loads the data every mode needs while the Namco logo shows. */
#include "game/combat.h"
#include "game/sc_gameplay_defs.h"

extern System g_system;

typedef struct {
    int offset;
    int size;
} FilePart;
typedef struct {
    int level;
    int step;
    int unk_8;
} Fade;
extern Fade g_mode_work;
extern int g_common_data_buffer;
extern float mode_time_get_ramp(int time, int len);
extern void fade_set_level(int kind, float x);
extern void title_draw_logo_sprite(float x, float y, float w, float h, int color, int mode);
#define ALIGN32(x) ((x) + 31 & -32)
extern int archive_read_all();
extern void title_draw();
extern void motion_setup_common_pack();
extern void effect_init();
extern void sound_init();
extern void select_unpack_portraits();
extern void camera_load_round_intro_tracks();
extern void title_load_picture();
extern void face_load_common_scripts();
extern void archive_close();
extern void game_common_data_noop_stub(void);
extern void menu_copyright_noop_stub(void);
extern void fade_start();

#define ABS(x) ((x) < 0 ? -(x) : (x))
void game_load_common_data_start(void)
{
    System *sys;

    g_mode_work.level = g_mode_work.unk_8 = 0;
    sys = &g_system;
    g_mode_work.step = 2;
    sys->busy[0] = 0;
    sys->load_end = archive_read_all(0, 0, ALIGN32(g_common_data_buffer), 0, &sys->busy[0]);
    title_draw(0, 0);
}

static int part_size(FilePart *part)
{
    int size = part->size;

    if (size < 0)
        size = -size;
    return size;
}

static int size_a(FilePart *p)
{
    int n = (*&p)->size;
    if (n < 0)
        n = -n;
    return n;
}
static int size_b(FilePart *p)
{
    FilePart **q = &p;
    int n = (*q)->size;
    if (n < 0)
        n = -n;
    return n;
}
static int size_c(FilePart *p)
{
    int n;
    p = (FilePart *)p->size;
    n = (int)p;
    if (n < 0)
        n = -n;
    return n;
}
static int size_d(FilePart *p)
{
    int n = p->size;
    p = 0;
    if (n < 0)
        n = -n;
    return n;
}
static int size_e(volatile FilePart *volatile p)
{
    int n = p->size;
    if (n < 0)
        n = -n;
    return n;
}
static int size_f(int p)
{
    int n = ((FilePart *)p)->size;
    if (n < 0)
        n = -n;
    return n;
}
static int size_g(FilePart *p)
{
    int n = p->size;
    if (p->size < 0)
        n = -p->size;
    return n;
}
static int size_h(FilePart *p, int i)
{
    int n;
    p += i;
    n = p->size;
    if (n < 0)
        n = -n;
    return n;
}

static int s1(FilePart *volatile p)
{
    int n = p->size;
    if (n < 0)
        n = -n;
    return n;
}
static int s2(FilePart *volatile p)
{
    FilePart *file_part = p;
    int n = file_part->size;
    if (n < 0)
        n = -n;
    return n;
}
static int s3(FilePart *volatile p)
{
    return p->size < 0 ? -p->size : p->size;
}
static int s4(volatile FilePart *p)
{
    int n = p->size;
    if (n < 0)
        n = -n;
    return n;
}
static int s5(FilePart *volatile p)
{
    int n;
    n = p->size;
    if (n < 0)
        return -n;
    return n;
}
static int s6(FilePart *volatile p)
{
    int n;
    n = p[1].size;
    if (n < 0)
        n = -n;
    return n;
}
static int s7(volatile FilePart *volatile p)
{
    volatile FilePart *file_part = p;
    int n = file_part->size;
    if (n < 0)
        n = -n;
    return n;
}

#define FULL_FADE 255
#define FADE_IN_STEP (-4)
#define LOGO_FADE_FRAMES 40
#define LOGO_FRAMES 300
#define LOGO_COLOR 0xffe80000

int game_load_common_data_update(void)
{
    Fade *fade = &g_mode_work;
    int buf = ALIGN32(g_common_data_buffer);
    FilePart *part = *(FilePart **)((char *)&g_system + 0x280);
    int grey = fade->level < 0 ? 0 : fade->level;
    int end;

    grey |= grey << 24 | grey << 16 | grey << 8;
    title_draw(1, grey);
    fade->level += fade->step;
    if (fade->step > 0) {
        if (fade->level > FULL_FADE) {
            fade->level = FULL_FADE;
            fade->step = 0;
        }
    } else if (fade->step == 0) {
        switch (*(int *)((char *)&g_system + 0x240)) {
        case 1: {
            FilePart *file_part = part + 1;
            end = size_e(file_part);
            end += buf;
        }
            part += 2;
            motion_setup_common_pack(buf, end);
            buf += ABS(part->size);
            part++;
            effect_init(buf, end);
            buf += ABS(part->size);
            part++;
            sound_init(buf, end);
            buf += ABS(part->size);
            part++;
            select_unpack_portraits(buf, end);
            buf += ABS(part->size);
            part++;
            camera_load_round_intro_tracks(buf, end, ABS(part->size));
            buf += ABS(part->size);
            part++;
            title_load_picture(buf, end);
            buf += ABS(part->size);
            part++;
            face_load_common_scripts(buf);
            buf += ABS(part->size);
            g_system.sound_ready = 1;
            archive_close(0);
            game_common_data_noop_stub();
            menu_copyright_noop_stub();
            fade->step = FADE_IN_STEP;
        }
    }
    return fade->level < 0 ? 1 : 0;
}

void mode_namco_logo_start(void)
{
    fade_start(SC_FADE_FROM_BLACK, LOGO_FADE_FRAMES);
}

int mode_namco_logo_update(void)
{
    float scale;
    float x = mode_time_get_ramp(LOGO_FRAMES, LOGO_FADE_FRAMES);
    fade_set_level(SC_FADE_TO_BLACK, x);
    scale = 1.0f;
    title_draw_logo_sprite(SC_VIEW_CENTER_X, SC_VIEW_CENTER_Y, 1.0f, scale, LOGO_COLOR, 0);
    return (x >= 1.0f) ? (1) : (0);
}
