/* @unit 8c075320-8c075640 @fill NOP -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern float rand_lfsr_unit(void);
extern int rand(void);

typedef struct { int word[8]; } Block;
typedef struct { Vec4 x, y, z, at; } Place;
typedef struct { char unk_00[40]; float ground[2]; } Table;
typedef struct {
    int unk_00[3];
    int image;                          /* 0x0C */
    int ta0, ta1, ta2, ta3;             /* 0x10 */
    int unk_20[4];
    Place place;                        /* 0x30 */
    Table *table;                       /* 0x70 */
    int angle;                          /* 0x74 */
} Shower;
extern Task *g_task_current;
extern Shower *g_task_current_work;
extern int *g_task_sq_ptr;
extern int g_task_paused, g_task_prewarming;
extern float g_stage_effect_depth;
extern char k_task_name_lava_burst[], k_task_name_lava_bubble_spawner[], g_ground_view_matrix[], g_vec4_origin[];
extern void lava_burst_update(void), lava_bubble_spawner_update(void);
extern int rand_lfsr(void);
extern int math_load_matrix_and_translate(char *, char *);

typedef struct { char unk_00[0x17afe0]; char table[4]; } Game;
extern Game *g_work_ram;
extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, void *images, char *table);
extern int texture_create_uv_grid(int *points, int base, int count, int width, int height, int right, int down, int columns,
                        int w, int h, int x, int y, int both);

typedef struct {
    int unk_00[3];
    int image;                          /* 0x0C */
    int ta0, ta1, ta2, ta3;             /* 0x10 */
    int unk_20[5];
    Table *table;                       /* 0x34 */
} Pond;
typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    Block *draw;                        /* 0x3C */
    int image;
    float *ground, time, rate;          /* 0x44 */
} Splash;

/* Splashes around the middle of the stage. */
void lava_burst_spawner_update(void)
{
    Task *t = g_task_current;
    Pond *w = (Pond *)g_task_current_work;

    if (!t->wait && !g_task_paused) {
        Task *n = task_create(1, 1, lava_burst_update, k_task_name_lava_burst);
        if (n) {
            Splash *d = (Splash *)(n + 1);
            float z, x, size;
            t->wait = 3 + (rand() & 3);
            if (0) rand(); /* SHC regalloc barrier */
            for (;;) {
                x = -100.0f + rand_lfsr_unit() * 200.0f;
                z = (rand() & 0x7fff) * (200.0f / 32767.0f) + -100.0f;
                if (x * x + z * z >= 484.0f) break;
            }
            if (0) n->y = 200.0f; /* SHC regalloc barrier */
            n->x = x;
            n->z = z;
            n->w = 1.0f;
            d->ground = w->table->ground;
            d->time = 0.0f;
            d->rate = rand_lfsr_unit() * 0.2f + 0.4f;
            size = 1300.0f + (rand() & 0x7fff) * (700.0f / 32767.0f);
            d->sx = size * 0.615f;
            size *= rand_lfsr_unit() * 0.3f + 0.9f;
            d->sy = size * 0.002f;
            d->stretch_y = 1.0f;
            d->stretch_x = 1.0f;
            d->depth_scale = g_stage_effect_depth * 1.1f;
            d->kind = 2;
            d->reload_view = 0;
            d->on_ground = 1;
            d->turn = rand_lfsr() & 1;
            d->wide_uvs = 0;
            d->frame = 0;
            d->draw = 0;
            d->image = w->image;
        }
    }
    math_load_matrix_and_translate(g_ground_view_matrix, g_vec4_origin);
    if (!g_task_prewarming) {
        int *from = &w->ta0;
        int *to = g_task_sq_ptr;
        to[0] = from[0];
        to[1] = from[1];
        to[2] = from[2];
        to[3] = from[3];
        to[4] = 0xeeeeeeff;
        to[5] = 17;
        prefetch(to);
        to += 8;
        g_task_sq_ptr = to;
    }
}

/* Starts the splashes; returns the end of the memory used. */
int lava_bubble_spawner_create(int base, int file, Table *table, Place **place)
{
    Task *t = task_create(7, 1, lava_bubble_spawner_update, k_task_name_lava_bubble_spawner);
    Shower *w = (Shower *)(t + 1);
    int *image;
    int end;

    w->unk_00[0] = 2;
    w->table = (Table *)table;
    *place = &w->place;
    image = &w->unk_00[1];

    texture_load_pal4(archive_get_entry(file, 1), 1, 16, image, g_work_ram->table);
    w->ta0 = 0xa080000d;
    w->ta1 = 0xcb400000;
    w->ta2 = 0x9491a0e5;
    w->ta3 = image[1];
    end = texture_create_uv_grid(&w->image, base, 32, 31, 31, 1, 1, 4, 128, 256, 0, 0, 0);
    return end;
}
