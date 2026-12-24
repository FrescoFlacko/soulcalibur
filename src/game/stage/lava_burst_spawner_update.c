/* @unit 8c075320-8c075640 @fill NOP -round=zero -speed */
/* Creates the lava bursts, and the spawner of the small bubbles. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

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

typedef struct {
    int word[8];
} Block;
typedef struct {
    Vec4 x, y, z, at;
} Place;
typedef struct {
    char unk_00[40];
    float ground[2];
} Table;
typedef struct {
    int unk_00[3];
    int image; /* 0x0C */
    int ta0, ta1, ta2, ta3; /* 0x10 */
    int unk_20[4];
    Place place; /* 0x30 */
    Table *table; /* 0x70 */
    int angle; /* 0x74 */
} Shower;
extern Task *g_task_current;
extern Shower *g_task_current_work;
extern int *g_task_sq_ptr;
extern int g_task_paused, g_task_prewarming;
extern float g_stage_effect_depth;
extern char k_task_name_lava_burst[], k_task_name_lava_bubble_spawner[], g_ground_view_matrix[],
    g_vec4_origin[];
extern void lava_burst_update(void), lava_bubble_spawner_update(void);
extern int rand_lfsr(void);
extern int math_load_matrix_and_translate(char *, char *);

typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Game;
extern Game *g_work_ram;
extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, void *images, char *table);
extern int texture_create_uv_grid(int *points, int base, int count, int width, int height,
                                  int right, int down, int columns, int w, int h, int x, int y,
                                  int both);

typedef struct {
    int unk_00[3];
    int image; /* 0x0C */
    int ta0, ta1, ta2, ta3; /* 0x10 */
    int unk_20[5];
    Table *table; /* 0x34 */
} Pond;
typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    Block *draw; /* 0x3C */
    int image;
    float *ground, time, rate; /* 0x44 */
} Splash;

#define RING_RADIUS_SQ 484.0f /* 22 squared */
#define Z_RANGE (200.0f / 32767.0f)
#define SIZE_RANGE (700.0f / 32767.0f)
#define X_OFFSET (-100.0f)
#define X_RANGE 200.0f
#define Z_OFFSET (-100.0f)
#define SIZE_LEAST 1300.0f
#define WIDTH_SCALE 0.615f
#define SIZE_KEEP_RANGE 0.3f
#define SIZE_KEEP_LEAST 0.9f
#define HEIGHT_SCALE 0.002f
#define DEPTH_FACTOR 1.1f

/* Lava bursts around the middle of the stage. */
void lava_burst_spawner_update(void)
{
    Task *task = g_task_current;
    Pond *w = (Pond *)g_task_current_work;

    if (!task->wait && !g_task_paused) {
        Task *n = task_create(SC_TASK_KIND_SPRITE, 1, lava_burst_update, k_task_name_lava_burst);
        if (n) {
            Splash *splash = (Splash *)(n + 1);
            float z, x, size;
            task->wait = SC_ROLL_4 + (rand() & SC_ROLL_4);
            if (0)
                rand(); /* SHC regalloc barrier */
            for (;;) {
                x = X_OFFSET + rand_lfsr_unit() * X_RANGE;
                z = (rand() & SC_RAND_MAX) * (Z_RANGE) + Z_OFFSET;
                if (x * x + z * z >= RING_RADIUS_SQ)
                    break;
            }
            if (0)
                n->y = 200.0f; /* SHC regalloc barrier */
            n->x = x;
            n->z = z;
            n->w = 1.0f;
            splash->ground = w->table->ground;
            splash->time = 0.0f;
            splash->rate = rand_lfsr_unit() * 0.2f + 0.4f;
            size = SIZE_LEAST + (rand() & SC_RAND_MAX) * (SIZE_RANGE);
            splash->sx = size * WIDTH_SCALE;
            size *= rand_lfsr_unit() * SIZE_KEEP_RANGE + SIZE_KEEP_LEAST;
            splash->sy = size * HEIGHT_SCALE;
            splash->stretch_y = 1.0f;
            splash->stretch_x = 1.0f;
            splash->depth_scale = g_stage_effect_depth * DEPTH_FACTOR;
            splash->kind = 2;
            splash->reload_view = 0;
            splash->on_ground = 1;
            splash->turn = rand_lfsr() & 1;
            splash->wide_uvs = 0;
            splash->frame = 0;
            splash->draw = 0;
            splash->image = w->image;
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

#define IMAGE_BANK 16
#define PVR_TSP_WORD 0x9491a0e5
#define IMAGE_COUNT 32
#define IMAGE_CELL_WIDTH 31
#define IMAGE_CELL_HEIGHT 31
#define IMAGE_COLUMNS 4
#define IMAGE_SHEET_WIDTH 128
#define IMAGE_SHEET_HEIGHT 256

/* Starts the bubbles; returns the end of the memory used. */
int lava_bubble_spawner_create(int base, int file, Table *table, Place **place)
{
    Task *task = task_create(SC_TASK_KIND_PRIMITIVES, 1, lava_bubble_spawner_update,
                             k_task_name_lava_bubble_spawner);
    Shower *w = (Shower *)(task + 1);
    int *image;
    int end;

    w->unk_00[0] = 2;
    w->table = (Table *)table;
    *place = &w->place;
    image = &w->unk_00[1];

    texture_load_pal4(archive_get_entry(file, 1), 1, IMAGE_BANK, image, g_work_ram->table);
    w->ta0 = SC_PVR_TA_SPRITE_OFFSET;
    w->ta1 = SC_PVR_ISP_SPRITE_OFFSET;
    w->ta2 = PVR_TSP_WORD;
    w->ta3 = image[1];
    end =
        texture_create_uv_grid(&w->image, base, IMAGE_COUNT, IMAGE_CELL_WIDTH, IMAGE_CELL_HEIGHT, 1,
                               1, IMAGE_COLUMNS, IMAGE_SHEET_WIDTH, IMAGE_SHEET_HEIGHT, 0, 0, 0);
    return end;
}
