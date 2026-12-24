/* @unit 8c07aca0-8c07afa0 @fill NOP:00 -round=zero -speed */
/* Creates the ripples under the waterfalls. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    int unk_00[12];
    int format;
} Image;
typedef struct {
    Image *image;
    int second;
} Pair;
typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Game;
typedef struct {
    int unk_00[3];
    float min_view_dot, rot_x, lift, rot_z;
    int *ta; /* 0x1C */
    char count, ta_list, color_mode, strip_flags;
    Vec4 *points;
    int colors;
    char *uvs, *strip;
    int part[2]; /* 0x34 */
    float size, sx, sy, sz; /* 0x3C */
    int color; /* 0x4C */
    int own0, own1, own2, own3; /* 0x50 */
    int unk_60[4];
    Vec4 home; /* 0x70 */
    int frames; /* 0x80 */
    float time, rate, glow, wave, turn, grow, way; /* 0x84 */
} Flame;
extern Vec4 g_waterfall_basin_positions[];
extern Game *g_work_ram;
extern char k_task_name_waterfall_ripple[], g_waterfall_ripple_strip[], g_waterfall_ripple_uvs[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, Pair *image, char *table);
extern int texture_create_uv_grid(int *points, int base, int count, int width, int height,
                                  int right, int down, int columns, int w, int h, int x, int y,
                                  int both);
extern float rand_lfsr_unit(void);
extern int rand(void);
extern void waterfall_ripple_update(void);

#define RIPPLE_RATE 0.283f
#define RIPPLE_CENTERS 9
#define IMAGE_BANK 21
#define FRAMES_COUNT 16
#define FRAMES_CELL_WIDTH 32
#define FRAMES_CELL_HEIGHT 32
#define FRAMES_COLUMNS 4
#define FRAMES_SHEET_WIDTH 128
#define FRAMES_SHEET_HEIGHT 128
#define WATERFALL_BASIN_POSITIONS 4
#define MIN_VIEW_DOT 0.7f
#define HOME_Y_STEP 0.55f
#define ROT_Z_RANGE 0.00000021362955f
#define SIZE 1.05f
#define TIME_RANGE 0.25f
#define TIME_LEAST 0.34f
#define TIME_SCALE 16.0f
#define GROW 0.17f

/* Starts the ripples under the four waterfalls, two each; returns the end of the memory used. */
int waterfall_ripples_create(int base, int file)
{
    int frames;
    Pair image;
    int i, j, n, end;
    int *ta;
    Task *task;
    Flame *f;
    Vec4 *p;
    float time;

    texture_load_pal4(archive_get_entry(file, 7), 1, IMAGE_BANK, &image, g_work_ram->table);
    end = texture_create_uv_grid(&frames, base, FRAMES_COUNT, FRAMES_CELL_WIDTH, FRAMES_CELL_HEIGHT,
                                 0, 0, FRAMES_COLUMNS, FRAMES_SHEET_WIDTH, FRAMES_SHEET_HEIGHT, 0,
                                 0, 1);
    for (i = 0; i < WATERFALL_BASIN_POSITIONS; i++) {
        for (j = 0; j < 2; j++) {
            task = task_create(SC_TASK_KIND_MESH, 1, waterfall_ripple_update,
                               k_task_name_waterfall_ripple);
            f = (Flame *)(task + 1);
            f->min_view_dot = MIN_VIEW_DOT;
            f->way = j == 0 ? 1.0f : -1.0f;
            f->home = g_waterfall_basin_positions[i];
            f->home.y -= HOME_Y_STEP;
            task->pos.w = 1.0f;
            f->frames = frames;
            f->rot_x = 0.007f;
            f->rot_z = (rand() & SC_RAND_MAX) * ROT_Z_RANGE;
            f->lift = rand_lfsr_unit();
            if (i == 0) {
                ta = &f->own0;
                ta[0] = 0x80800008;
                ta[1] = SC_PVR_ISP_NEAREST;
                ta[2] = image.image->format | SC_PVR_TSP_ADD;
                ta[3] = image.second;
            }
            f->ta = ta;
            f->count = RIPPLE_CENTERS;
            f->ta_list = 2;
            f->color_mode = 0;
            f->strip_flags = 0;
            f->points = (Vec4 *)end;
            end = end + 10 * sizeof(Vec4);
            p = f->points;
            p->x = 0.0f;
            p->y = 0.33f;
            p->z = 0.0f;
            for (n = 0; n < RIPPLE_CENTERS; n++) {
                p->w = 1.0f;
                p++;
            }
            f->colors = 0;
            f->uvs = g_waterfall_ripple_uvs;
            f->strip = g_waterfall_ripple_strip;
            f->size = SIZE;
            if (j == 0) {
                f->sx = f->sz = 0.35f;
            } else {
                f->sx = f->sz = 2.5f;
            }
            f->sy = 1.0f;
            f->color = -1;
            f->turn = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
            f->time = (j == 0 ? 0.0f : (rand_lfsr_unit() * TIME_RANGE + TIME_LEAST) * TIME_SCALE) +
                      (float)i * 2.0f;
            f->rate = RIPPLE_RATE;
            f->grow = GROW;
        }
    }
    return end;
}
