/* @unit 8c075640-8c0758c0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[48]; unsigned address; } Texture;
typedef struct { Texture *texture; unsigned mode; } Skin;
typedef struct { char unk_00[64]; } Task;
typedef struct { char unk_000000[0x17afe0]; char table[32]; } Stage;
typedef struct {
    int kind; Skin skin; unsigned table; unsigned parameter, isp, tsp, texture;
    char unk_20[16]; int unk_30; int file;
} Mist;
typedef struct { short unk_00; short x; } Point;
typedef struct {
    int unk_00, unk_04; float y, x; float a0, r0, a1, r1; int unk_20; short *from; short *to; int unk_2C; Point *point;
} Sway;
extern Stage *g_work_ram;
extern Sway *g_task_current_work;
extern char k_task_name_lava_burst_spawner[];
extern Task *task_create(int, int, void (*)(void), char *);
extern int archive_get_entry(int, int), rand(void);
extern void texture_load_pal4(int, int, int, Skin *, char *), lava_burst_spawner_update(void);
extern float math_sin_turns(float), rand_lfsr_unit(void), math_floor(float);
extern unsigned texture_create_uv_grid(unsigned *, unsigned, int, int, int, int, int, int, int, int, int, int, int);

unsigned lava_burst_spawner_create(unsigned base, int file, int id, int unk_30)
{
    Skin *skin;
    int kind = 17;
    unsigned end;
    Task *t = task_create(7, 1, lava_burst_spawner_update, k_task_name_lava_burst_spawner);
    Mist *m = (Mist *)(t + 1);
    m->kind = 2;
    m->file = id;
    m->unk_30 = unk_30;
    skin = &m->skin;
    texture_load_pal4(archive_get_entry(file, 2), 1, kind, skin, g_work_ram->table);
    m->parameter = 0xa080000d;
    m->isp = 0x8b400000;
    m->tsp = 0x8491a0ed;
    m->texture = skin->mode;
    end = texture_create_uv_grid(&m->table, base, 45, 24, 48, 0, 4, 9, 256, 256, 0, 0, 0);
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
        w->a0 -= (float)(rand() & 0x7fff) * 1.5259254e-6f;
    } else {
        w->a0 = rand_lfsr_unit();
        w->r0 = (float)(rand() & 0x7fff) * 5.4933315e-6f + -0.085f;
    }
    a -= math_floor(a);
    w->x = a;
    q = w->point;
    q->x = (int)(a * 4096.0f);
    a = w->y;
    if (w->a1 > 0.0f) {
        a += w->r1 * math_sin_turns(w->a1 * 0.25f + 0.25f);
        w->a1 -= (float)(rand() & 0x7fff) * 1.5259254e-6f;
    } else {
        w->a1 = rand_lfsr_unit();
        w->r1 = (float)(rand() & 0x7fff) * 5.4933315e-6f + -0.085f;
    }
    a -= math_floor(a);
    w->y = a;
    from = w->from;
    to = w->to;
    *to = (int)(((float)*from * 0.00024414063f + math_sin_turns(a) * 0.01f) * 4096.0f);
}
