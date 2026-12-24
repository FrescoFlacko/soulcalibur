/* @unit 8c075640-8c0758c0 -round=zero -speed */
/* Creates the lava burst spawner, and moves the light over the lava. */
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
    char unk_00[64];
} Task;
typedef struct {
    char unk_000000[0x17afe0];
    char table[32];
} Stage;
typedef struct {
    int kind;
    Skin skin;
    unsigned table;
    unsigned parameter, isp, tsp, texture;
    char unk_20[16];
    int unk_30;
    int file;
} Mist;
typedef struct {
    short unk_00;
    short x;
} Point;
typedef struct {
    int unk_00, unk_04;
    float y, x;
    float a0, r0, a1, r1;
    int unk_20;
    short *from;
    short *to;
    int unk_2C;
    Point *point;
} Sway;
extern Stage *g_work_ram;
extern Sway *g_task_current_work;
extern char k_task_name_lava_burst_spawner[];
extern Task *task_create(int, int, void (*)(void), char *);
extern int archive_get_entry(int, int), rand(void);
extern void texture_load_pal4(int, int, int, Skin *, char *), lava_burst_spawner_update(void);
extern float math_sin_turns(float), rand_lfsr_unit(void), math_floor(float);
extern unsigned texture_create_uv_grid(unsigned *, unsigned, int, int, int, int, int, int, int, int,
                                       int, int, int);

#define PVR_ISP_WORD 0x8b400000
#define PVR_TSP_WORD 0x8491a0ed
#define TABLE_COUNT 45
#define TABLE_CELL_WIDTH 24
#define TABLE_CELL_HEIGHT 48
#define TABLE_DOWN 4
#define TABLE_COLUMNS 9
#define TABLE_SHEET_WIDTH 256
#define TABLE_SHEET_HEIGHT 256

unsigned lava_burst_spawner_create(unsigned base, int file, int id, int unk_30)
{
    Skin *skin;
    int kind = 17;
    unsigned end;
    Task *task = task_create(SC_TASK_KIND_PRIMITIVES, 1, lava_burst_spawner_update,
                             k_task_name_lava_burst_spawner);
    Mist *mist = (Mist *)(task + 1);
    mist->kind = 2;
    mist->file = id;
    mist->unk_30 = unk_30;
    skin = &mist->skin;
    texture_load_pal4(archive_get_entry(file, 2), 1, kind, skin, g_work_ram->table);
    mist->parameter = SC_PVR_TA_SPRITE_OFFSET;
    mist->isp = PVR_ISP_WORD;
    mist->tsp = PVR_TSP_WORD;
    mist->texture = skin->mode;
    end = texture_create_uv_grid(&mist->table, base, TABLE_COUNT, TABLE_CELL_WIDTH,
                                 TABLE_CELL_HEIGHT, 0, TABLE_DOWN, TABLE_COLUMNS, TABLE_SHEET_WIDTH,
                                 TABLE_SHEET_HEIGHT, 0, 0, 0);
    return end;
}

/* Moves two waves on; each speeds up and slows down at random. */
void lava_light_blur_update(void)
{
    Sway *w = g_task_current_work;
    float a = w->x;
    short *from, *to;
    Point *q;
    if (w->a0 > 0.0f) {
        a += w->r0 * math_sin_turns(w->a0 * 0.25f + 0.25f);
        w->a0 -= (float)(rand() & SC_RAND_MAX) * 1.5259254e-6f;
    } else {
        w->a0 = rand_lfsr_unit();
        w->r0 = (float)(rand() & SC_RAND_MAX) * 5.4933315e-6f + -0.085f;
    }
    a -= math_floor(a);
    w->x = a;
    q = w->point;
    q->x = (int)(a * SC_FIXED_ONE);
    a = w->y;
    if (w->a1 > 0.0f) {
        a += w->r1 * math_sin_turns(w->a1 * 0.25f + 0.25f);
        w->a1 -= (float)(rand() & SC_RAND_MAX) * 1.5259254e-6f;
    } else {
        w->a1 = rand_lfsr_unit();
        w->r1 = (float)(rand() & SC_RAND_MAX) * 5.4933315e-6f + -0.085f;
    }
    a -= math_floor(a);
    w->y = a;
    from = w->from;
    to = w->to;
    *to = (int)(((float)*from * 0.00024414063f + math_sin_turns(a) * 0.01f) * SC_FIXED_ONE);
}
