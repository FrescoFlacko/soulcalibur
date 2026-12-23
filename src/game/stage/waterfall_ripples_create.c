/* @unit 8c07aca0-8c07afa0 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct { int unk_00[12]; int format; } Image;
typedef struct { Image *image; int second; } Pair;
typedef struct { char unk_00[0x17afe0]; char table[4]; } Game;
typedef struct {
    int unk_00[3];
    float min_view_dot, rot_x, lift, rot_z;
    int *ta;                            /* 0x1C */
    char count, ta_list, color_mode, strip_flags;
    Vec4 *points;
    int colors;
    char *uvs, *strip;
    int part[2];                        /* 0x34 */
    float size, sx, sy, sz;             /* 0x3C */
    int color;                          /* 0x4C */
    int own0, own1, own2, own3;         /* 0x50 */
    int unk_60[4];
    Vec4 home;                          /* 0x70 */
    int frames;                         /* 0x80 */
    float time, rate, glow, wave, turn, grow, way;     /* 0x84 */
} Flame;
extern Vec4 g_waterfall_basin_positions[];
extern Game *g_work_ram;
extern char k_task_name_waterfall_ripple[], g_waterfall_ripple_strip[], g_waterfall_ripple_uvs[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, Pair *image, char *table);
extern int texture_create_uv_grid(int *points, int base, int count, int width, int height, int right, int down, int columns,
                        int w, int h, int x, int y, int both);
extern float rand_lfsr_unit(void);
extern int rand(void);
extern void waterfall_ripple_update(void);

/* Starts the glows of the four flames, two each; returns the end of the memory used. */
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

    texture_load_pal4(archive_get_entry(file, 7), 1, 21, &image, g_work_ram->table);
    end = texture_create_uv_grid(&frames, base, 16, 32, 32, 0, 0, 4, 128, 128, 0, 0, 1);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            task = task_create(5, 1, waterfall_ripple_update, k_task_name_waterfall_ripple);
            f = (Flame *)(task + 1);
            f->min_view_dot = 0.7f;
            f->way = j == 0 ? 1.0f : -1.0f;
            f->home = g_waterfall_basin_positions[i];
            f->home.y -= 0.55f;
            task->pos.w = 1.0f;
            f->frames = frames;
            f->rot_x = 0.007f;
            f->rot_z = (rand() & 0x7fff) * 0.00000021362955f;
            f->lift = rand_lfsr_unit();
            if (i == 0) {
                ta = &f->own0;
                ta[0] = 0x80800008;
                ta[1] = 0xc8000000;
                ta[2] = image.image->format | 0x8491a0c0;
                ta[3] = image.second;
            }
            f->ta = ta;
            f->count = 9;
            f->ta_list = 2;
            f->color_mode = 0;
            f->strip_flags = 0;
            f->points = (Vec4 *)end; end = end + 10 * sizeof(Vec4); p = f->points;
            p->x = 0.0f;
            p->y = 0.33f;
            p->z = 0.0f;
            for (n = 0; n < 9; n++) {
                p->w = 1.0f;
                p++;
            }
            f->colors = 0;
            f->uvs = g_waterfall_ripple_uvs;
            f->strip = g_waterfall_ripple_strip;
            f->size = 1.05f;
            if (j == 0) {
                f->sx = f->sz = 0.35f;
            } else {
                f->sx = f->sz = 2.5f;
            }
            f->sy = 1.0f;
            f->color = -1;
            f->turn = (rand() & 0x7fff) * 0.00003051851f;
            f->time = (j == 0 ? 0.0f : (rand_lfsr_unit() * 0.25f + 0.34f) * 16.0f) + (float)i * 2.0f;
            f->rate = 0.283f;
            f->grow = 0.17f;
        }
    }
    return end;
}
