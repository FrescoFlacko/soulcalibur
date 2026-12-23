/* @unit 8c07c060-8c07c2a0 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[48]; unsigned address; } Texture;
typedef struct { Texture *texture; unsigned mode; } Skin;
typedef struct { unsigned parameter, isp, tsp, texture; } Packet;
typedef struct { char unk_00[64]; } Task;
typedef struct { char unk_00[0x17afe0]; char table[32]; } Stage;
extern Stage *g_work_ram;
extern Task *task_create(int, int, void (*)(void), char *);
extern int archive_get_entry(int, int);
extern void texture_load_pal4(int, int, int, Skin *, char *);
typedef struct {
    Packet head; Skin skins[4]; int first, last; char unk_38[8]; int busy, unk_44; float chance;
    char unk_4C[20]; int kind; float height;
} Crowd;
extern char k_task_name_stage_leaf_spawner[];
extern int g_system_demo_kind, g_task_run_count, g_task_prewarming;
extern void stage_leaf_spawner_update(void), wind_update_turning(void), task_run_all(void);

/* Starts the crowd and lets it run until it has settled. */
int stage_leaves_create(int arg, int file, int kind, int bank, float height)
{
    Task *t = task_create(8, 1, stage_leaf_spawner_update, k_task_name_stage_leaf_spawner);
    Crowd *c = (Crowd *)(t + 1);
    int i, n;
    c->kind = kind;
    c->height = height;
    for (i = 0; i < 4; i++) {
        n = bank + i;
        if (n > 23) n = n + bank - 24;
        texture_load_pal4(archive_get_entry(file, i), 1, n, &c->skins[i], g_work_ram->table);
    }
    c->head.parameter = 0x8080008d;
    c->head.isp = 0xcf400000;
    c->head.tsp = 0x9491a0d2;
    wind_update_turning();
    if (0) { /* SHC regalloc barrier */
        archive_get_entry(1, 1);
        archive_get_entry(1, 1);
        *(void **)16 = g_work_ram;
        *(int *)4 = 0;
        *(int *)8 = 0;
    }
    c->busy = 1;
    g_task_prewarming = 1;
    if (g_system_demo_kind < 0) {
        c->first = 0;
        c->last = 6;
        c->unk_44 = 300;
        c->chance = 0.65f;
        n = 123;
    } else {
        c->first = 9;
        c->last = 31;
        c->unk_44 = 45;
        c->chance = 0.4f;
        n = 59;
    }
    for (i = n; i > 0; i--) {
        g_task_run_count = 0;
        task_run_all();
    }
    g_task_prewarming = 0;
    c->busy = 0;
    return arg;
}
