/* @unit 8c087440-8c087820 -round=zero -speed */
/* Sets up and runs the Silk Road Ruins at night, under a sky of stars. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char *name;
    float value[9];
} Effect;

extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern void starfield_update(void);
extern void task_run_all(void);
extern void texture_free_stage_pages(void);
extern void *task_pool_init(void *mem, int size);
extern void wind_init_storm(void);
extern int rand_lfsr(void); /* random, 16 bits */
extern int rand(void);
extern char k_task_name_starfield[], g_star_catalog[];

#define NOTES 499

#define WAIT 180

void *starfield_create(void *caller, float a, float b, float c, float d, float e, float f, float g,
                       char *name, float h, float i)
{
    Effect *work;
    char *label;
    Task *task;

    label = name;
    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, starfield_update, k_task_name_starfield);
    work = (Effect *)(task + 1);
    if (name == 0)
        label = g_star_catalog;
    work->name = label;
    work->value[0] = a;
    work->value[1] = b;
    work->value[2] = c;
    work->value[3] = d;
    work->value[4] = e;
    work->value[5] = f;
    work->value[6] = g;
    work->value[7] = h;
    work->value[8] = i;
    task->wait = WAIT;
    return caller;
}

void stage_silk_road_night_update(void)
{
    task_run_all();
}

#define TASK_POOL_SIZE 10

void *stage_silk_road_night_setup(void *mem)
{
    void *caller;
    short *list, *note;
    int i, j;

    texture_free_stage_pages();
    caller = task_pool_init(mem, TASK_POOL_SIZE);
    wind_init_storm();
    for (i = 0; i < 2; i++) {
        if (i == 0)
            list = (short *)g_star_catalog;
        else {
            list = (short *)(((int)caller + 31) & -32);
            note = list;
            for (j = 0; j < NOTES; j++) {
                note[0] = ((rand_lfsr() & SC_ROLL_128) + 433) |
                          ((rand_lfsr() & SC_ROLL_64) == 19 ? 0x4000 : 0);
                note[1] = rand_lfsr() << 1;
                note[2] = rand() * 0.29f + 1024.0f;
                note += 3;
            }
            note[0] = note[1] = note[2] = -1;
            caller = (char *)list + 3000;
        }
        caller =
            starfield_create(caller, 0.138888881f, 0.291666657f, 0.602340043f, 0.104166657f,
                             2.31481463e-05f, -0.015f, 0.6f, (char *)list, 145000.0f, 40000.0f);
    }
    return caller;
}

char *starfield_get_catalog(void)
{
    return g_star_catalog;
}

void *starfield_create_pair(void *caller, int count)
{
    short *list;
    short *note;
    int i, j;
    int notes = count - 1;

    for (i = 0; i < 2; i++) {
        if (i == 0)
            list = (short *)g_star_catalog;
        else {
            list = (short *)(((int)caller + 31) & -32);
            note = list;
            for (j = 0; j < notes; j++) {
                note[0] = ((unsigned int)rand_lfsr() % 128 + 433) |
                          ((unsigned int)rand_lfsr() % 64 == 19 ? 0x4000 : 0);
                note[1] = rand_lfsr() << 1;
                note[2] = 1024.0f + rand() * 0.29f;
                note += 3;
            }
            note[0] = note[1] = note[2] = -1;
            caller = (char *)list + 3000;
        }
        caller = starfield_create(caller, 90.0f, 0, 0.602340043f, 0.104166657f, 0.00040509255f,
                                  -0.015f, 0.6f, (char *)list, 145000.0f, 40000.0f);
    }
    return caller;
}
