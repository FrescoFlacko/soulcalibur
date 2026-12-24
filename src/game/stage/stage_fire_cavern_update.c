/* @unit 8c072ea0-8c0731c0 -round=zero -speed */
/* Per-frame update of the fire cavern, and the start of its creature. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[48];
    unsigned address;
} Texture;
typedef struct {
    unsigned parameter, isp, tsp, texture;
} Packet;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, phase;
    int state;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    int unk_00;
    int models[4], motions[4];
    Task *tasks[4];
    int kinds[4];
    unsigned heap;
    Texture *texture;
    unsigned mode;
    char unk_50[16];
    int uvs;
} Scene;
typedef struct {
    int kind;
    char unk_04[68];
    int *model;
    int unk_4C;
    short unk_50, unk_52;
    int unk_54;
    float unk_58;
    char unk_5C[8];
    float unk_64;
    char unk_68[24];
    int slot;
    float unk_84, unk_88;
    char unk_8C[16];
    void *steps;
    int unk_A0;
    unsigned buffer;
    char unk_A8[20];
    int seed;
} Fighter;
typedef struct {
    char unk_00[32];
    float u, v, sx, sy, sz;
    unsigned char ta_list, reload_view, on_ground, flip, wide_uvs, fade_ease;
    short frame;
    Packet *packet;
    int uvs;
    Packet own;
    unsigned color;
    int offset_color;
    char unk_5C[8];
    float x, y, z, w;
    unsigned color0;
    float time, rate;
    char unk_80[12];
    float flicker, depth;
} Glow;
extern Task *g_task_current;
extern Fighter *g_task_current_work;
extern char g_creature_walk_steps[], k_task_name_stage_flame_flicker[];
extern float g_stage_effect_depth;
extern int mission_has_deadly_rats(void), rand(void);
extern Task *task_create(int, int, void (*)(void), void *);
extern void stage_flame33_flicker_update(void), stage_creature_update(void), task_run_all(void);
extern float rand_lfsr_unit(void);

#define WIDTH_RANGE 3.0518507e-06f
#define WIDTH_LEAST 0.9f
#define HEIGHT_RANGE 3.0518507e-06f
#define HEIGHT_LEAST 0.9f
#define COLOR 0xc0ffe8e8
#define TIME_RANGE 66.0f
#define DEPTH 0.05f

/* Joins the scene of its parent, with a glow of its own when they are on. */
void stage_creature_init(void)
{
    Task *task = g_task_current, *flame_task;
    Fighter *rat = g_task_current_work;
    Task *parent = task->parent;
    int count = 0;
    Scene *scene;
    Glow *flame;
    int *model_slot;
    Task **tasks;
    float y, z, x;
    rat->seed = rand();
    scene = (Scene *)(parent + 1);
    if (mission_has_deadly_rats()) {
        flame_task = task_create(SC_TASK_KIND_SPRITE_FACING, 1, stage_flame33_flicker_update,
                                 k_task_name_stage_flame_flicker);
        if (flame_task) {
            flame = (Glow *)(flame_task + 1);
            flame_task->unk_38 = 1;
            x = task->x;
            y = task->y;
            z = task->z;
            flame->x = flame_task->x = x;
            flame->y = flame_task->y = y;
            flame->z = flame_task->z = z;
            if (0) {
                *(float *)12 = y;
                *(float *)16 = y;
                *(float *)20 = z;
            } /* SHC regalloc barrier */
            flame->w = flame_task->w = 1.0f;
            y = 184.49999f;
            flame->u = y;
            flame->v = y;
            flame->sx = (float)(rand() & SC_RAND_MAX) * WIDTH_RANGE + WIDTH_LEAST;
            flame->sy = (float)(rand() & SC_RAND_MAX) * HEIGHT_RANGE + HEIGHT_LEAST;
            flame->sz = g_stage_effect_depth * 1.1f;
            flame->ta_list = 2;
            flame->reload_view = 1;
            flame->on_ground = 1;
            flame->flip = rand() & 1;
            flame->wide_uvs = 0;
            flame->frame = 0;
            flame->packet = &flame->own;
            flame->uvs = scene->uvs;
            flame->fade_ease = 1;
            flame->own.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
            flame->own.isp = SC_PVR_ISP_SPRITE;
            flame->own.tsp = scene->texture->address | SC_PVR_TSP_ADD;
            flame->own.texture = scene->mode;
            flame->color = flame->color0 = COLOR;
            flame->offset_color = 0;
            flame->rate = (float)(rand() & SC_RAND_MAX) * 3.0518507e-06f + 0.45f;
            flame->time = rand_lfsr_unit() * TIME_RANGE;
            flame->depth = DEPTH;
            flame->flicker = rand_lfsr_unit();
        }
    }
    rat->unk_50 = 0;
    for (model_slot = scene->models; *model_slot; model_slot++, count = count + 1)
        ;
    *model_slot = rat->model[1];
    scene->motions[count] = rat->model[0];
    tasks = scene->tasks;
    tasks += count;
    rat->slot = count;
    *tasks = task;
    scene->kinds[count] = rat->kind;
    rat->steps = g_creature_walk_steps;
    rat->buffer = (scene->heap + SC_ALIGN_32) & ~SC_ALIGN_32;
    scene->heap = rat->buffer + 0x640;
    task->x = (float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    task->y = 0.03f;
    task->z = rand_lfsr_unit() * 1.0f;
    task->w = 1.0f;
    rat->unk_58 = (float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    rat->unk_88 = 0.14166667f;
    rat->unk_84 = rand_lfsr_unit() * 0.05f + 0.005f;
    rat->unk_64 = rand_lfsr_unit() * 0.05f - 0.025f;
    task->phase = 12;
    task->state = 1;
    task->run = stage_creature_update;
    /* SHC regalloc barrier */
    if (0) {
        rand();
        rand_lfsr_unit();
        rand_lfsr_unit();
        *(int *)4 = 0;
        *(int *)8 = 0;
    } /* SHC regalloc barrier */
}

void stage_fire_cavern_update(void)
{
    task_run_all();
}
