/* @unit 8c07d520-8c07dd20 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    unsigned base;
    int count;
    short cell_width, cell_height, width, height;
    unsigned char columns, right, down, flags;
} Setup;

typedef struct {
    char unk_00[48];
    unsigned format;
} Tex;

typedef struct {
    Tex *texture;
    unsigned mode;
} Skin;

typedef struct {
    char unk_00[16];
    short id, phase;
    int state;
    char unk_18[8];
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;

typedef struct {
    Skin skin0;                         /* 0x00 */
    unsigned frames;                    /* 0x08 */
    short min1, min0, max0, max1;       /* 0x0C */
    int count;                          /* 0x14 */
    int unk_18[5];
    Skin skin1;                         /* 0x2C */
    unsigned ta0, ta1, ta2, ta3;        /* 0x34 */
    int unk_44[4];
    unsigned uv_sheet;                    /* 0x54 */
} Water;

typedef struct {
    char unk_00[16];
    float f10, f14;
    int unk_18[4];
} Seg;

typedef struct {
    char unk_00[60];
    short count;
} Stage;

typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Memory;

typedef struct {
    char unk_00[12];
    float min_view_dot;                       /* 0x0C */
    float f10, height, f18;             /* 0x10 */
    unsigned *ta_ptr;                   /* 0x1C */
    unsigned char b20, b21, b22, b23;   /* 0x20 */
    void *p24, *p28, *p2C, *p30;        /* 0x24 */
    char part[12];                      /* 0x34 */
    Vec3 scale;                         /* 0x40 */
    int color;                         /* 0x4C */
    unsigned ta0, ta1, ta2, mode;       /* 0x50 */
    char unk_60[16];
    Vec4 *frames;                       /* 0x70 */
    float time, rate;                   /* 0x74 */
    Skin skins[6];                      /* 0x7C */
} Boat;

extern Stage g_render_state;
extern Memory *g_work_ram;
extern unsigned g_sand_uv_sheet;
extern int g_sand_uv_sheet_count;
extern char k_task_name_sand_spawner[], k_task_name_sand_pillar[];
extern char g_sand_pillar_points[], g_sand_pillar_colors[], g_sand_pillar_strip_indices[], g_sand_pillar_uvs[];
extern Task *g_task_current;
extern Boat *g_task_current_work;

extern Task *task_create(int group, int prio, void (*fn)(void), char *name);
extern void sand_spawner_update(void);
extern Seg *ring_get_edges(void);
extern int archive_get_entry(int file, int idx);
extern void texture_load_pal4(int data, int comp, int pal, Skin *out, char *work);
extern int kmQueryFinishLastTextureDMA(void);
extern void texture_build_glyph_uvs(void *, float, float);
extern int rand(void), rand_lfsr(void);
extern float rand_lfsr_unit(void);
extern void render_unpack_uv16(void *, void *);
extern void texture_free_stage_pages(void);
extern unsigned task_pool_init(unsigned base, int count);
extern void wind_init_rotating_strong(void);
extern void task_run_all(void);
extern unsigned syTmrGetCount(void);

unsigned texture_create_uv_grid(unsigned *out, unsigned base, int count, int a, int b, int c, int d, int e, int w, int h,
                      int x, int y, int both);

unsigned sand_spawner_create(unsigned base, int file)
{
    Water *w;
    Seg *p;
    int i, n, count;
    int min0, min1, max0, max1;
    int wrapped, prev;
    int idx, d;

    if (0U) { ((volatile int*)base)[1] = file; } /* SHC regalloc barrier */
    w = (Water *)((Task *)task_create(8, 1, sand_spawner_update, k_task_name_sand_spawner) + 1);
    if (0U) { ((volatile int*)w)[0] = 0; } /* SHC regalloc barrier */
    min1 = 99;
    min0 = 99;
    max1 = 0;
    max0 = 0;
    p = ring_get_edges();
    w->count = count = g_render_state.count;
    i = 0;
    /* SHC regalloc barrier */
    if (0U) { ((volatile int*)w)[0] = 1; ((volatile int*)w)[1] = 1; ((volatile int*)w)[2] = 77; ((volatile int*)w)[3] = 77; ((volatile int*)w)[4] = 77; }
    prev = 1;
    wrapped = 0;
    n = g_render_state.count;
    while (n > 0) {
        float v = p->f14 - p->f10 * 0.5f;
        if ((v > 150.0f / 360.0f && v < 350.0f / 360.0f) || (v < 150.0f / 360.0f && v < 350.0f / 360.0f - 1.0f)) {
            d = i - count;
            if ((v > 150.0f / 360.0f && v < 350.0f / 360.0f) || (v < 150.0f / 360.0f && v < 350.0f / 360.0f - 1.0f)) {
                if (!wrapped && (prev || min0 == 99)) {
                    idx = i;
                    if (min0 > i) min0 = i;
                } else {
                    idx = d;
                    if (min0 > idx) {
                        min0 = idx;
                        wrapped = 1;
                    }
                }
                if (!wrapped && max0 < idx && prev) {
                    max0 = idx;
                }
            }
            if (prev || min1 == 99) {
                if (min1 > i) min1 = i;
                idx = i;
            } else {
                idx = d;
                if (min1 > idx) {
                    min1 = idx;
                    wrapped = 1;
                }
            }
            if (!wrapped && prev && max1 < idx) {
                max1 = idx;
            }
            prev = 1;
        } else {
            prev = 0;
        }
        n--; i++; p++;
    }
    if (0U) { ((volatile int*)w)[15] = max0; ((volatile int*)w)[18] = min1; } /* SHC regalloc barrier */
    w->min1 = min1;
    w->min0 = min0;
    w->max1 = max1;
    w->max0 = max0;
    texture_load_pal4(archive_get_entry(file, 0), 1, 19, &w->skin0, g_work_ram->table);
    while (kmQueryFinishLastTextureDMA()) {}
    texture_load_pal4(archive_get_entry(file, 1), 1, 20, &w->skin1, g_work_ram->table);
    {
        unsigned p2;
        p2 = texture_create_uv_grid(&w->frames, base, 24, 63, 63, 1, 1, 4, 256, 512, 0, 0, 0);
        p2 = (p2 + 31) & ~31;
        base = p2 + 0x200;
        g_sand_uv_sheet_count = 32;
        g_sand_uv_sheet = p2;
        w->uv_sheet = p2;
        texture_build_glyph_uvs(&g_sand_uv_sheet, 256.0f, 256.0f);
    }
    w->ta0 = 0x80840009;
    w->ta1 = 0xc8000000;
    w->ta2 = w->skin1.texture->format | 0x849180c0;
    w->ta3 = w->skin1.mode;
    return base;
}

unsigned task_adjust_pool_count(unsigned base)
{
    return base;
}

unsigned texture_create_uv_grid(unsigned *out, unsigned base, int count, int a, int b, int c, int d, int e, int w, int h,
                      int x, int y, int both)
{
    Setup s;
    unsigned end;
    base = (base + 31) & ~31;
    s.base = base;
    *out = base;
    end = s.base + count * 16;
    s.count = count;
    s.cell_width = a;
    s.cell_height = b;
    s.width = x;
    s.height = y;
    s.columns = e;
    s.right = c;
    s.down = d;
    s.flags = (both ? 0xf0 : 0) | 1;
    texture_build_glyph_uvs(&s, (float)w, (float)h);
    return end;
}

void sand_pillar_update(void)
{
    Task *t = g_task_current;
    Boat *b = g_task_current_work;
    float a, step;
    int n;
    t->id = 5;
    a = b->time;
    t->y = 18.0f;
    step = b->rate * (rand_lfsr_unit() * 0.15f + 0.9f);
    if (a < 16.0f) {
        step += (a - 16.0f) * 0.015f;
        a += step;
        b->scale.y = (a - 16.0f) * 0.03125f + 1.0f;
    } else if (a < 80.0f) {
        a += step;
        b->scale.y = 1.0f;
    } else {
        step -= (a - 80.0f) * 0.02f;
        a += step;
        b->scale.y = 1.0f - (a - 80.0f) * 0.02f;
        t->y = 18.0f - (a - 80.0f) * (0.35f / b->scale.y);
    }
    n = (int)a;
    if (n >= 96) {
        n = 0;
        a -= 96.0f;
        t->phase = (rand_lfsr() & 0x1ff) + 89;
        t->state = 1;
        t->id = n;
        b->rate = rand_lfsr_unit() * 0.15f + 0.38f;
        t->x = -44.7f - rand_lfsr_unit() * 0.6f;
        t->z = 1.2f - (float)(rand() & 0x7fff) * 1.8311105e-05f;
        b->scale.x = b->scale.z = (float)(rand() & 0x7fff) * 1.0071107e-05f + 0.75f;
    }
    b->time = a;
    render_unpack_uv16(&b->frames[n & 15], b->part);
    b->mode = b->skins[n >> 4].mode;
    b->height = a * 0.0020833333f + 0.15f;
}

unsigned sand_pillar_create(unsigned base, int file)
{
    Task *t;
    Boat *b;
    Skin *s;
    int i;
    unsigned end;

    t = task_create(5, 1, sand_pillar_update, k_task_name_sand_pillar);
    b = (Boat *)(t + 1);
    b->min_view_dot = 0.7f;
    s = b->skins;
    for (i = 2; s < &b->skins[6]; s++, i++) {
        texture_load_pal4(archive_get_entry(file, i), 1, 21, s, g_work_ram->table);
        i++;
        s++;
        texture_load_pal4(archive_get_entry(file, i), 1, 21, s, g_work_ram->table);
        i++;
        s++;
        texture_load_pal4(archive_get_entry(file, i), 1, 21, s, g_work_ram->table);
    }
    /* SHC regalloc barrier */
    if (0U) { ((volatile void **)b)[0] = (void *)t; ((volatile void **)b)[1] = (void *)t; ((volatile void **)b)[10] = (void *)archive_get_entry; }
    end = texture_create_uv_grid((unsigned *)&b->frames, base, 16, 64, 64, 0, 0, 4, 256, 256, 0, 0, 0);
    t->x = -45.0f;
    t->y = 18.0f;
    t->z = 0.9f;
    t->w = 1.0f;
    b->f10 = 0.0f;
    b->height = 0.0f;
    b->f18 = 0.0f;
    b->ta_ptr = &b->ta0;
    b->b20 = 12;
    b->b21 = 2;
    b->b22 = 0;
    b->b23 = 1;
    b->p24 = g_sand_pillar_points;
    b->p28 = g_sand_pillar_colors;
    b->p2C = g_sand_pillar_uvs;
    b->p30 = g_sand_pillar_strip_indices;
    *(float *)&b->part[0] = 0.0f;
    *(float *)&b->part[4] = 0.0f;
    *(float *)&b->part[8] = 1.0f;
    b->scale.x = 1.0f;
    b->scale.y = 1.0f;
    b->scale.z = 1.0f;
    b->ta0 = 0x808c000a;
    b->ta1 = 0xc8000000;
    b->ta2 = b->skins[0].texture->format | 0x8491a0c0;
    b->mode = b->skins[0].mode;
    b->color = -1;
    b->time = 0.0f;
    b->rate = 0.5f;
    return end;
}

unsigned stage_silk_road_ruins_setup(unsigned base, int file)
{
    unsigned end;
    texture_free_stage_pages();
    end = 25;
    end = sand_pillar_create(sand_spawner_create(task_pool_init(base, end), file), file);
    wind_init_rotating_strong();
    if (0) *(void **)0 = &end; /* SHC regalloc barrier */
    return end;
}

void stage_silk_road_ruins_update(void)
{
    int n;
    task_run_all();
    n = (syTmrGetCount() + rand()) & 127;
    while (n > 0) {
        rand_lfsr();
        n--;
    }
}
