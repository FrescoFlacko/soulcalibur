/* @unit 8c072ea0-8c0731c0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[48]; unsigned address; } Texture;
typedef struct { unsigned parameter, isp, tsp, texture; } Packet;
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

/* Joins the scene of its parent, with a glow of its own when they are on. */
void stage_creature_init(void)
{
    Task *t = g_task_current, *n;
    Fighter *f = g_task_current_work;
    Task *parent = t->parent;
    int count = 0;
    Scene *s;
    Glow *g;
    int *p;
    Task **tasks;
    float y, z, x;
    f->seed = rand();
    s = (Scene *)(parent + 1);
    if (mission_has_deadly_rats()) {
        n = task_create(2, 1, stage_flame33_flicker_update, k_task_name_stage_flame_flicker);
        if (n) {
            g = (Glow *)(n + 1);
            n->unk_38 = 1;
            x = t->x;
            y = t->y;
            z = t->z;
            g->x = n->x = x;
            g->y = n->y = y;
            g->z = n->z = z;
            if (0) { *(float *)12 = y; *(float *)16 = y; *(float *)20 = z; } /* SHC regalloc barrier */
            g->w = n->w = 1.0f;
            y = 184.49999f;
            g->u = y;
            g->v = y;
            g->sx = (float)(rand() & 0x7fff) * 3.0518507e-06f + 0.9f;
            g->sy = (float)(rand() & 0x7fff) * 3.0518507e-06f + 0.9f;
            g->sz = g_stage_effect_depth * 1.1f;
            g->ta_list = 2;
            g->reload_view = 1;
            g->on_ground = 1;
            g->flip = rand() & 1;
            g->wide_uvs = 0;
            g->frame = 0;
            g->packet = &g->own;
            g->uvs = s->uvs;
            g->fade_ease = 1;
            g->own.parameter = 0xa0840009;
            g->own.isp = 0xca400000;
            g->own.tsp = s->texture->address | 0x8491a0c0;
            g->own.texture = s->mode;
            g->color = g->color0 = 0xc0ffe8e8;
            g->offset_color = 0;
            g->rate = (float)(rand() & 0x7fff) * 3.0518507e-06f + 0.45f;
            g->time = rand_lfsr_unit() * 66.0f;
            g->depth = 0.05f;
            g->flicker = rand_lfsr_unit();
        }
    }
    f->unk_50 = 0;
    for (p = s->models; *p; p++, count = count + 1) ;
    *p = f->model[1];
    s->motions[count] = f->model[0];
    tasks = s->tasks;
    tasks += count;
    f->slot = count;
    *tasks = t;
    s->kinds[count] = f->kind;
    f->steps = g_creature_walk_steps;
    f->buffer = (s->heap + 31) & ~31;
    s->heap = f->buffer + 0x640;
    t->x = (float)(rand() & 0x7fff) * 3.051851e-05f;
    t->y = 0.03f;
    t->z = rand_lfsr_unit() * 1.0f;
    t->w = 1.0f;
    f->unk_58 = (float)(rand() & 0x7fff) * 3.051851e-05f;
    f->unk_88 = 0.14166667f;
    f->unk_84 = rand_lfsr_unit() * 0.05f + 0.005f;
    f->unk_64 = rand_lfsr_unit() * 0.05f - 0.025f;
    t->phase = 12;
    t->state = 1;
    t->run = stage_creature_update;
    /* SHC regalloc barrier */
    if (0) { rand(); rand_lfsr_unit(); rand_lfsr_unit(); *(int *)4 = 0; *(int *)8 = 0; }
}

void stage_fire_cavern_update(void)
{
    task_run_all();
}
