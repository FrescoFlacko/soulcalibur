/* @unit 8c086920-8c086de0 @fill NOP:00 -round=zero -speed */
/* Sets up and runs the City of Water. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    int unk_00[12];
    int format;
} Image;
typedef struct {
    Image *image, *image2;
} Pair;
typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Game;
typedef struct {
    float xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw, x, y, z, w;
} Place;
typedef struct { /* the work of gondola_update */
    int unk_000;
    float unk_004;
    Place place; /* 0x08 */
    int parameter; /* 0x48 */
    int unk_04C[2];
    float x, y, z; /* 0x54 */
    float turn0, turn1, turn2; /* 0x60 */
    int unk_06C;
    float home_x, home_y, home_z; /* 0x70 */
    float mid_x, mid_y, mid_z; /* 0x7C */
    float phase0, phase1, phase2, phase3, phase4, phase5; /* 0x88 */
} Drift;
typedef struct { /* the work of gondola_reflection_update */
    Vec3 scale;
    short unk_00C;
    char unk_00E, unk_00F;
    char unk_010, unk_011, unk_012, unk_013;
    int *draw; /* 0x14 */
    int color, unk_01C;
    int unk_020[4];
    Vec4 *points; /* 0x30 */
    int unk_034;
    float size; /* 0x38 */
    int unk_03C[15];
    int ta0, ta1, ta2, ta3; /* 0x78 */
    int unk_088[4];
    Vec4 *to, *from; /* 0x98 */
    float turn2, turn3, lift2, lift3, turn0; /* 0xA0 */
    float shine; /* 0xB4 */
} Sway;

extern Task *g_task_current;
extern Game *g_work_ram;
extern float *g_stage_position_list;
extern float g_gondola_start_heights[];
extern char k_task_name_gondola[], k_task_name_gondola_reflection[];
extern int rand(void);
extern float rand_lfsr_unit(void), rand_lcg_unit(void);
extern int rand_lfsr(void);
extern int syTmrGetCount(void);
extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, Pair *image, char *table);
extern int task_reserve_model_list(int count, int base);
extern int stage_get_texture(int);
extern void math_mtx_rot_zxy(Place *, float x, float y, float z);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void gondola_update(void), gondola_reflection_update(void);
#define RANDOM() ((rand() & 0x7FFF) * 0.00003051851f)

#define IMAGE_BANK 19
#define GONDOLA_START_HEIGHTS 5
#define SIZE 1.03f
#define COLOR 0x80ffffff

/* Starts the five gondolas, each a boat that drifts and a reflection that sways under it.
 * Returns the end of the memory used. */
int gondolas_create(int base, int file)
{
    Pair image;
    int i, j, seed, format, second, parameter, end;
    Image *first;
    float *place;
    Vec4 *points, *to;
    Task *body, *task;
    Drift *drift;
    Sway *sway;
    float x, y, z;

    texture_load_pal4(archive_get_entry(base, 1), 1, IMAGE_BANK, &image, g_work_ram->table);
    first = image.image;
    format = first->format | 0x0c91a0c0;
    second = (int)image.image2;
    end = task_reserve_model_list(5, file);
    parameter = stage_get_texture(0);
    place = g_stage_position_list;
    points = (Vec4 *)place + 5;
    for (i = 0; i < GONDOLA_START_HEIGHTS; i++) {
        body = task_create(SC_TASK_KIND_MODEL, 1, gondola_update, k_task_name_gondola);
        drift = (Drift *)(body + 1);
        body->frames = i;
        drift->parameter = parameter;
        drift->unk_000 = 0;
        drift->unk_004 = 0.31622777f;
        drift->mid_x = drift->x = 0.0f;
        drift->mid_y = drift->y = g_gondola_start_heights[i];
        drift->mid_z = drift->z = 0.0f;
        drift->home_x = body->pos.x = place[0];
        drift->home_y = body->pos.y = place[1];
        drift->home_z = body->pos.z = place[2];
        body->pos_w = 1.0f;
        math_mtx_rot_zxy(&drift->place, drift->x, drift->y, drift->z);
        drift->place.x = body->pos.x;
        drift->place.y = body->pos.y;
        drift->place.z = body->pos.z;
        drift->turn0 = rand_lfsr_unit();
        drift->turn1 = RANDOM();
        drift->turn2 = rand_lcg_unit();
        drift->phase0 = rand_lfsr_unit();
        drift->phase1 = RANDOM();
        drift->phase2 = rand_lcg_unit();
        drift->phase3 = rand_lfsr_unit();
        drift->phase4 = RANDOM();
        drift->phase5 = rand_lcg_unit();
        for (j = (rand() + syTmrGetCount()) & 127; j > 0; j--) {
            rand();
            rand_lfsr();
        }
        place += 4;
        g_task_current = body;
        task = task_create(SC_TASK_KIND_FACE, 1, gondola_reflection_update,
                           k_task_name_gondola_reflection);
        sway = (Sway *)(task + 1);
        x = points->x;
        y = points->y;
        z = points->z;
        task->pos.x = x;
        task->pos.y = y;
        task->pos.z = z;
        task->pos_w = 1.0f;
        points++;
        sway->unk_012 = 1;
        to = (Vec4 *)end;
        sway->to = to;
        sway->points = to;
        sway->size = SIZE;
        for (j = 0; j < 4; j++) {
            Vec4 *from = to + 4;
            from->x = to->x = points->x - x;
            from->y = to->y = points->y - y;
            from->z = to->z = points->z - z;
            to->w = 1.0f;
            from->w = 1.0f;
            to++;
            points++;
        }
        sway->from = to;
        end = (int)(to + 4);
        sway->unk_00C = 2;
        sway->unk_00E = 4;
        sway->unk_010 = 4;
        sway->draw = &sway->ta0;
        sway->color = COLOR;
        sway->unk_01C = 0;
        sway->ta0 = SC_PVR_TA_POLYGON;
        sway->ta1 = SC_PVR_ISP_SPRITE;
        sway->ta2 = format;
        sway->ta3 = second;
        sway->turn2 = RANDOM();
        sway->turn3 = sway->turn2 + 0.5f;
        sway->lift2 = rand_lfsr_unit();
        sway->lift3 = sway->lift2 + 0.5f;
        sway->shine = rand_lcg_unit();
        g_task_current = 0;
    }
    return end;
}

extern void task_run_all(void);
extern int syTmrGenGetCount(void);
extern void texture_free_stage_pages(void), wind_init_rotating_moderate(void);
extern int task_pool_init(int base, int count);
extern float math_sin_turns(float), math_get_last_cos(void);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);

/* Starts the random numbers somewhere else each time. */
void stage_city_of_water_update(void)
{
    int n;
    task_run_all();
    for (n = (syTmrGetCount() + syTmrGenGetCount()) & SC_ROLL_128; n > 0; n--) {
        rand();
        rand_lfsr();
    }
}

#define TASK_POOL_SIZE 200
#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define WATER_STEP 0.3734f
#define WATER_RANGE 0.1f
#define WATER_RATE 0.005f

/* Starts the stage's effects; returns the end of the memory used. */
int stage_city_of_water_setup(int memory, int file)
{
    int first;
    float sine, c;
    first = archive_get_entry(file, 0);
    texture_free_stage_pages();
    wind_init_rotating_moderate();
    memory = task_pool_init(memory, TASK_POOL_SIZE);
    file = gondolas_create(file, memory);
    sine = math_sin_turns(-0.03f);
    c = math_get_last_cos();
    sine *= 0.0023f;
    c *= 0.0023f;
    water_create(first, WATER_FIRST_TEXTURE, WATER_FRAMES, sine, c, WATER_STEP, WATER_RANGE,
                 WATER_RATE, 0.0f, SC_PVR_BLEND_OPAQUE, 0);
    return file;
}
