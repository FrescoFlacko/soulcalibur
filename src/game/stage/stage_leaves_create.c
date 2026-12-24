/* @unit 8c07c060-8c07c2a0 @fill NOP:00 -round=zero -speed */
/* Creates the leaf spawner. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[48];
    unsigned address;
} Texture;
typedef struct {
    Texture *texture;
    unsigned mode;
} Skin;
typedef struct {
    unsigned parameter, isp, tsp, texture;
} Packet;
typedef struct {
    char unk_00[64];
} Task;
typedef struct {
    char unk_00[0x17afe0];
    char table[32];
} Stage;
extern Stage *g_work_ram;
extern Task *task_create(int, int, void (*)(void), char *);
extern int archive_get_entry(int, int);
extern void texture_load_pal4(int, int, int, Skin *, char *);
typedef struct {
    Packet head;
    Skin skins[4];
    int first, last;
    char unk_38[8];
    int busy, unk_44;
    float chance;
    char unk_4C[20];
    int kind;
    float height;
} Crowd;
extern char k_task_name_stage_leaf_spawner[];
extern int g_system_demo_kind, g_task_run_count, g_task_prewarming;
extern void stage_leaf_spawner_update(void), wind_update_turning(void), task_run_all(void);

#define SKINS 4
#define PVR_PARAMETER 0x8080008d
#define PVR_ISP_WORD 0xcf400000
#define PVR_TSP_WORD 0x9491a0d2

/* Starts the falling leaves and lets them run until they have settled. */
int stage_leaves_create(int arg, int file, int kind, int bank, float height)
{
    Task *task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, stage_leaf_spawner_update,
                             k_task_name_stage_leaf_spawner);
    Crowd *crowd = (Crowd *)(task + 1);
    int i, n;
    crowd->kind = kind;
    crowd->height = height;
    for (i = 0; i < SKINS; i++) {
        n = bank + i;
        if (n > 23)
            n = n + bank - 24;
        texture_load_pal4(archive_get_entry(file, i), 1, n, &crowd->skins[i], g_work_ram->table);
    }
    crowd->head.parameter = PVR_PARAMETER;
    crowd->head.isp = PVR_ISP_WORD;
    crowd->head.tsp = PVR_TSP_WORD;
    wind_update_turning();
    if (0) { /* SHC regalloc barrier */
        archive_get_entry(1, 1);
        archive_get_entry(1, 1);
        *(void **)16 = g_work_ram;
        *(int *)4 = 0;
        *(int *)8 = 0;
    }
    crowd->busy = 1;
    g_task_prewarming = 1;
    if (g_system_demo_kind < 0) {
        crowd->first = 0;
        crowd->last = 6;
        crowd->unk_44 = 300;
        crowd->chance = 0.65f;
        n = 123;
    } else {
        crowd->first = 9;
        crowd->last = 31;
        crowd->unk_44 = 45;
        crowd->chance = 0.4f;
        n = 59;
    }
    for (i = n; i > 0; i--) {
        g_task_run_count = 0;
        task_run_all();
    }
    g_task_prewarming = 0;
    crowd->busy = 0;
    return arg;
}
