/* @unit 8c082420-8c082980 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef union { unsigned all; struct { unsigned char b, g, r, a; } part; } Color;
typedef struct {
    int unk_00[5];
    unsigned sx, sy;
    unsigned color;
} Place;
typedef struct {
    int unk_00[12];
    float depth_scale;
    char ta_list, reload_view, on_ground, flip;
    char wide_uvs, fade_ease;
    short frame;
    void *image;                        /* 0x3C */
    int uvs;
    int ta0, ta1, ta2, ta3;             /* 0x44 */
    int unk_54[5];
    Color color;                        /* 0x68 */
    int unk_6C;
    int seed;                           /* 0x70 */
    float wave, time, step, base_width, base_height;
} Flame;
typedef struct { char unk_00[32]; Vec4 pos; int unk_30[4]; } Task;
typedef struct { int unk_00[12]; int format; } Image;
typedef struct { Image *image; int ta3; int points; } Glow;
typedef struct { char unk_00[0x17afe0]; char table[4]; } Memory;
typedef struct {
    int unk_00[8];
    float depth;
    int unk_24[3];
    Vec4 *positions;                    /* 0x30 */
} Stage;

extern Memory *g_work_ram;
extern Stage g_render_state;
extern Place g_adrian_fortress_torch_places[];
extern char k_task_name_fortress_view[], k_task_name_fortress_torch_flame[], g_stage_adrian_fortress_objects[];
extern void texture_free_stage_pages(void), stage_fortress_view_task(void), stage_torch_flame_update(void), wind_init_rotating_strong(void), task_run_all(void);
extern int task_pool_init(int, int), archive_get_entry(int, int), rand(void), syTmrGenGetCount(void), abs(int);
extern Task *task_create(int, int, void (*)(void), char *);
extern void texture_load_pal4(int, int, int, Glow *, char *);
extern int texture_create_uv_grid(int *, int, int, int, int, int, int, int, int, int, int, int, int);
extern float math_sin_turns(float), math_get_last_cos(void);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);
extern void palette_load(int, int, int, int);
extern int stage_objects_create(int, char *);
extern int starfield_create(int, float, float, float, float, float, float, float, char *, float, float);
extern char *starfield_get_catalog(void);

/* Sets up the stage's 11 pairs of flames, background scroll, and lighting. */
int stage_adrian_fortress_setup(int base, int file)
{
    Task *t, *t2;
    Glow *g;
    Flame *f;
    Place *p;
    Vec4 *pos;
    int i, j, points, end, seed, a, b;
    float s, c, wide;

    texture_free_stage_pages();
    base = task_pool_init(base, 100);
    task_create(8, 1, stage_fortress_view_task, k_task_name_fortress_view);
    g = (Glow *)(t + 1);
    texture_load_pal4(archive_get_entry(file, 0), 1, 19, g, &g_work_ram->table[0]);
    end = texture_create_uv_grid(&g->points, base, 33, 39, 39, 1, 1, 6, 256, 256, 0, 1, 0);
    points = g->points;
    pos = g_render_state.positions;
    p = g_adrian_fortress_torch_places;
    for (i = 0; i < 11; pos++, i++, p++) {
        for (j = 0; j < 2; j++) {
            t2 = task_create(1, 1, stage_torch_flame_update, k_task_name_fortress_torch_flame);
            f = (Flame *)(t2 + 1);
            f->seed = j + i * 2;
            *(Vec4 *)(&t2->pos.x) = *pos;
            t2->pos.w = 1.0f;
            f->image = &f->ta0;
            f->ta0 = 0xa080000d;
            f->ta1 = 0xcc000000;
            f->ta2 = 0x91a0ed;
            f->ta3 = g->ta3;
            f->color.all = p->color;
            wide = (float)(20 - !j) / 32.0f;
            f->step = wide * (float)f->color.part.r / 128.0f;
            if (!j) {
                f->ta2 |= 0x8c000000;
                f->color.part.a = (unsigned char)((float)f->color.part.a * 0.55f);
                f->color.part.r = (unsigned char)((float)f->color.part.r * 1.4f);
                f->color.part.g = (unsigned char)((float)f->color.part.g * 1.4f);
                f->color.part.b = (unsigned char)((float)f->color.part.b * 1.4f);
                f->depth_scale = g_render_state.depth * 0.98f;
                t->pos.y -= f->base_height * 0.07f / 615.0f;
                f->time = (float)(seed = abs(rand() + syTmrGenGetCount()) % 66);
                f->base_width = (float)p->sx * 0.615f / 40.5f;
                f->base_height = (float)p->sx * 0.001f / 51.0f * (float)p->sy / 4096.0f;
            } else {
                f->ta2 |= 0x84000000;
                f->depth_scale = g_render_state.depth * 0.99f;
                f->time = (float)((seed + 33) % 66);
                f->base_width = (float)p->sx * 0.615f / 58.0f;
                f->base_height = (float)p->sx * 0.001f / 58.0f * (float)p->sy / 4096.0f;
            }
            f->on_ground = 1;
            f->uvs = points;
            f->ta_list = 2;
            f->reload_view = 0;
        }
    }
    a = archive_get_entry(file, 1);
    b = archive_get_entry(file, 3);
    s = math_sin_turns(0.5f);
    c = math_get_last_cos();
    s *= 0.003f;
    c *= 0.003f;
    water_create(a, 70, 16, s, c, 0.3f, 0.25f, 0.01f, -0.849f, 0x20000000, 0);
    palette_load(b, 384, 16, 0);
    end = stage_objects_create(end, g_stage_adrian_fortress_objects);
    end = starfield_create(end, 1.0f / 9.0f, 1.0f / 120.0f, 0.49282369f, 0.74999997f, 2.31481463e-05f, -0.015f,
                       0.4f, starfield_get_catalog(), 555555.0f, 178987.0f);
    wind_init_rotating_strong();
    return end;
}

void stage_adrian_fortress_update(void)
{
    task_run_all();
}
