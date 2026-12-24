/* @unit 8c087b00-8c088680 @fill NOP:00 -round=zero -speed */
/* Creates the lamps and stars of a night stage. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct {
    unsigned ta0, ta1, ta2, ta3;
    unsigned char b, g, r, a;
    unsigned char c0, c1, c2, c3;
    unsigned pad0, pad1;
} Header;

typedef struct {
    void *image;
    unsigned second;
} Pair;

typedef struct {
    Pair skin;
    Header ta;
    unsigned uv[4];
} Root;

typedef struct {
    int unk_00[8];
    float width, height;
    float stretch_x, stretch_y, depth_scale;
    char ta_list, reload_view, on_ground, flip;
    int wide_uvs;
    Header *ta_ptr;
    unsigned *uv_ptr;
    Header ta;
    int index;
    float phase_a, phase_b;
    Vec4 from;
} Candle;

typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Memory;
typedef struct Star Star;

extern Task *g_task_current;
extern Memory *g_work_ram;
extern Vec4 *g_stage_position_list;
extern char k_task_name_stage_lamp_group[], k_task_name_stage_lamp[];

extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern float rand_lfsr_unit(void);
extern int archive_get_entry(int file, int part);
extern void texture_load_pal4(int data, int count, int kind, Pair *image, char *memory);
extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern void stage_lamp_group_task(void);
extern void stage_lamp_update(void);
extern Star *starfield_generate_random(Star **pool, int count);
extern void *starfield_create(void *caller, float a, float b, float c, float d, float e, float f,
                              float g, Star *stars, float h, float i);
extern void texture_free_stage_pages(void);
extern void wind_clear(void);
extern int task_pool_init(int base, int count);
extern int stage_objects_create_default(int base);

#define SKIN_BANK 20
#define PVR_TSP_WORD 0x849180d2
#define DIMNESS_LEAST 0.68f
#define DIMNESS_RANGE 0.08f
#define SIZE_RANGE 100.0f
#define WIDTH_SCALE 0.615f
#define HEIGHT_SCALE 0.001f

/* Creates the 34 lamps of a night stage. Lamps from number 15 on are smaller and darker, and 13 and 14 use other
 * pictures. Each one starts its flicker at a random point. */
int stage_lamps_create(int base, int file)
{
    Task *parent;
    Task *task;
    Root *root;
    Candle *work;
    Vec4 *pos;
    int i, k;
    float size, dimness;

    parent = task_create(SC_TASK_KIND_SELF_DRAWN, 1, stage_lamp_group_task,
                         k_task_name_stage_lamp_group);
    root = (Root *)(parent + 1);
    texture_load_pal4(archive_get_entry(file, 0), 1, SKIN_BANK, &root->skin, g_work_ram->table);
    root->ta.ta0 = SC_PVR_TA_SPRITE_OFFSET;
    root->ta.ta1 = SC_PVR_ISP_SPRITE_OFFSET;
    root->ta.ta2 = PVR_TSP_WORD;
    root->ta.ta3 = root->skin.second;
    *(unsigned *)&root->ta.b = 0xffffffff;
    *(unsigned *)&root->ta.c0 = 0;
    root->uv[0] = 0;
    root->uv[1] = 0x3f800000;
    root->uv[2] = 0x3f803f80;
    root->uv[3] = 0x00003f80;
    pos = g_stage_position_list;
    g_task_current = parent;
    for (i = 1, k = 34; i <= 34; i++, k = (k + 1) % 34) {
        task = task_create(SC_TASK_KIND_SPRITE, 1, stage_lamp_update, k_task_name_stage_lamp);
        work = (Candle *)(task + 1);
        work->index = k;
        task->pos.x = work->from.x = pos->x;
        task->pos.y = work->from.y = pos->y;
        task->pos.z = work->from.z = pos->z;
        task->pos_w = 1.0f;
        work->ta_list = 2;
        work->stretch_x = 1.0f;
        work->stretch_y = 1.0f;
        work->depth_scale = 1.0f;
        work->flip = rand() & 1;
        work->ta_ptr = &work->ta;
        work->ta = root->ta;
        work->ta.c2 = rand() & SC_ROLL_8;
        work->ta.c1 = (work->ta.c2 + (rand() & SC_ROLL_4) + 255) & 7;
        work->ta.c0 = rand() & SC_ROLL_4;
        if (k >= 15) {
            dimness = DIMNESS_LEAST + rand_lfsr_unit() * DIMNESS_RANGE;
            work->ta.r = work->ta.r * dimness;
            work->ta.g = work->ta.g * dimness;
            work->ta.b = work->ta.b * dimness;
            size = 750.0f + rand_lfsr_unit() * SIZE_RANGE;
        } else {
            size = 850.0f + rand_lfsr_unit() * SIZE_RANGE;
        }
        work->width = size * WIDTH_SCALE;
        work->height = size * HEIGHT_SCALE;
        if (k == 13 || k == 14) {
            work->ta.c2 += 8;
            work->ta.c1 += 8;
            work->ta.c0 += 4;
        }
        work->uv_ptr = root->uv;
        work->phase_a = RANDOM(1.0f);
        work->phase_b = RANDOM(1.0f);
        pos++;
    }
    g_task_current = 0;
    /* SHC regalloc barrier */
    if (0) {
        *(float *)1000 = (1.0f / SC_RAND_MAX_F);
        *(float *)1000 = (1.0f / SC_RAND_MAX_F);
    } /* SHC regalloc barrier */
    return base;
}

void *starfield_create_random(void *pool, int count)
{
    Star *stars = starfield_generate_random((Star **)&pool, count);
    pool = starfield_create(pool, 0.20833333f, 0.0f, 0.32854912f, 0.9791666f, 1.1574074e-05f, 0.0f,
                            -0.185f, stars, 600000.0f, 150000.0f);
    if (0)
        *(void **)1000 = stars; /* SHC regalloc barrier */
    return pool;
}

#define TASK_POOL_SIZE 150
#define STARFIELD_RANDOM_COUNT 256

void *stage_lamp_night_setup(int base, int file)
{
    void *end;
    texture_free_stage_pages();
    wind_clear();
    end = starfield_create_random(
        (void *)stage_lamps_create(
            stage_objects_create_default(task_pool_init(base, TASK_POOL_SIZE)), file),
        STARFIELD_RANDOM_COUNT);
    if (0)
        *(int *)1000 = file; /* SHC regalloc barrier */
    return end;
}
