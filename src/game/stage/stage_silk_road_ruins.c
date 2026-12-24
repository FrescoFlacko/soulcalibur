/* @unit 8c07d520-8c07dd20 -round=zero -speed */
/* Sets up and runs the Silk Road Ruins: blown sand and pillars of sand. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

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
    Skin skin0; /* 0x00 */
    unsigned frames; /* 0x08 */
    short min1, min0, max0, max1; /* 0x0C */
    int count; /* 0x14 */
    int unk_18[5];
    Skin skin1; /* 0x2C */
    unsigned ta0, ta1, ta2, ta3; /* 0x34 */
    int unk_44[4];
    unsigned uv_sheet; /* 0x54 */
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
    float min_view_dot; /* 0x0C */
    float f10, height, f18; /* 0x10 */
    unsigned *ta_ptr; /* 0x1C */
    unsigned char b20, b21, b22, b23; /* 0x20 */
    void *p24, *p28, *p2C, *p30; /* 0x24 */
    char part[12]; /* 0x34 */
    Vec3 scale; /* 0x40 */
    int color; /* 0x4C */
    unsigned ta0, ta1, ta2, mode; /* 0x50 */
    char unk_60[16];
    Vec4 *frames; /* 0x70 */
    float time, rate; /* 0x74 */
    Skin skins[6]; /* 0x7C */
} Boat;

extern Stage g_render_state;
extern Memory *g_work_ram;
extern unsigned g_sand_uv_sheet;
extern int g_sand_uv_sheet_count;
extern char k_task_name_sand_spawner[], k_task_name_sand_pillar[];
extern char g_sand_pillar_points[], g_sand_pillar_colors[], g_sand_pillar_strip_indices[],
    g_sand_pillar_uvs[];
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

unsigned texture_create_uv_grid(unsigned *out, unsigned base, int count, int a, int b, int c, int d,
                                int e, int w, int h, int x, int y, int both);

#define SKIN0_BANK 19
#define SKIN1_BANK 20
#define SAND_SPAWNER_FRAMES_COUNT 24
#define SAND_SPAWNER_FRAMES_CELL_WIDTH 63
#define SAND_SPAWNER_FRAMES_CELL_HEIGHT 63
#define FRAMES_COLUMNS 4
#define FRAMES_SHEET_WIDTH 256
#define SAND_SPAWNER_FRAMES_SHEET_HEIGHT 512
#define SAND_UV_SHEET_COUNT 32
#define SAND_SPAWNER_PVR_PARAMETER 0x80840009

/* Creates the task that blows sand over the ruins. It looks for the run of ring edges that face the wind, wrapping
 * round the end of the list where needed, then loads the two textures and builds their picture tables. Returns the
 * memory that is still free. */
unsigned sand_spawner_create(unsigned base, int file)
{
    Water *w;
    Seg *edge;
    int i, left, count;
    int first_a, first_b, last_a, last_b;
    int wrapped, prev;
    int idx, wrapped_i;

    if (0U) {
        ((volatile int *)base)[1] = file;
    } /* SHC regalloc barrier */
    w = (Water *)((Task *)task_create(SC_TASK_KIND_SELF_DRAWN, 1, sand_spawner_update,
                                      k_task_name_sand_spawner) +
                  1);
    if (0U) {
        ((volatile int *)w)[0] = 0;
    } /* SHC regalloc barrier */
    first_b = 99;
    first_a = 99;
    last_b = 0;
    last_a = 0;
    edge = ring_get_edges();
    w->count = count = g_render_state.count;
    i = 0;
    /* SHC regalloc barrier */
    if (0U) {
        ((volatile int *)w)[0] = 1;
        ((volatile int *)w)[1] = 1;
        ((volatile int *)w)[2] = 77;
        ((volatile int *)w)[3] = 77;
        ((volatile int *)w)[4] = 77;
    } /* SHC regalloc barrier */
    prev = 1;
    wrapped = 0;
    left = g_render_state.count;
    while (left > 0) {
        float facing = edge->f14 - edge->f10 * 0.5f;
        if ((facing > 150.0f / 360.0f && facing < 350.0f / 360.0f) ||
            (facing < 150.0f / 360.0f && facing < 350.0f / 360.0f - 1.0f)) {
            wrapped_i = i - count;
            if ((facing > 150.0f / 360.0f && facing < 350.0f / 360.0f) ||
                (facing < 150.0f / 360.0f && facing < 350.0f / 360.0f - 1.0f)) {
                if (!wrapped && (prev || first_a == 99)) {
                    idx = i;
                    if (first_a > i)
                        first_a = i;
                } else {
                    idx = wrapped_i;
                    if (first_a > idx) {
                        first_a = idx;
                        wrapped = 1;
                    }
                }
                if (!wrapped && last_a < idx && prev) {
                    last_a = idx;
                }
            }
            if (prev || first_b == 99) {
                if (first_b > i)
                    first_b = i;
                idx = i;
            } else {
                idx = wrapped_i;
                if (first_b > idx) {
                    first_b = idx;
                    wrapped = 1;
                }
            }
            if (!wrapped && prev && last_b < idx) {
                last_b = idx;
            }
            prev = 1;
        } else {
            prev = 0;
        }
        left--;
        i++;
        edge++;
    }
    if (0U) {
        ((volatile int *)w)[15] = last_a;
        ((volatile int *)w)[18] = first_b;
    } /* SHC regalloc barrier */
    w->min1 = first_b;
    w->min0 = first_a;
    w->max1 = last_b;
    w->max0 = last_a;
    texture_load_pal4(archive_get_entry(file, 0), 1, SKIN0_BANK, &w->skin0, g_work_ram->table);
    while (kmQueryFinishLastTextureDMA()) {
    }
    texture_load_pal4(archive_get_entry(file, 1), 1, SKIN1_BANK, &w->skin1, g_work_ram->table);
    {
        unsigned free_mem;
        free_mem = texture_create_uv_grid(
            &w->frames, base, SAND_SPAWNER_FRAMES_COUNT, SAND_SPAWNER_FRAMES_CELL_WIDTH,
            SAND_SPAWNER_FRAMES_CELL_HEIGHT, 1, 1, FRAMES_COLUMNS, FRAMES_SHEET_WIDTH,
            SAND_SPAWNER_FRAMES_SHEET_HEIGHT, 0, 0, 0);
        free_mem = (free_mem + SC_ALIGN_32) & ~SC_ALIGN_32;
        base = free_mem + 0x200;
        g_sand_uv_sheet_count = SAND_UV_SHEET_COUNT;
        g_sand_uv_sheet = free_mem;
        w->uv_sheet = free_mem;
        texture_build_glyph_uvs(&g_sand_uv_sheet, 256.0f, 256.0f);
    }
    w->ta0 = SAND_SPAWNER_PVR_PARAMETER;
    w->ta1 = SC_PVR_ISP_NEAREST;
    w->ta2 = w->skin1.texture->format | SC_PVR_TSP_ADD_UNSMOOTHED;
    w->ta3 = w->skin1.mode;
    return base;
}

unsigned task_adjust_pool_count(unsigned base)
{
    return base;
}

unsigned texture_create_uv_grid(unsigned *out, unsigned base, int count, int a, int b, int c, int d,
                                int e, int w, int h, int x, int y, int both)
{
    Setup s;
    unsigned end;
    base = (base + SC_ALIGN_32) & ~SC_ALIGN_32;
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

/* A pillar of sand grows for 16 frames, stands until frame 80 and falls apart until frame 96. */
#define GROW_FRAMES 16.0f
#define GROW_SPEED_SHARE 0.015f
#define GROW_STEP 0.03125f
#define FALL_START 80.0f
#define PILLAR_FRAMES 96
#define PILLAR_FRAMES_F 96.0f
#define PILLAR_HEIGHT 18.0f
#define FALL_STEP 0.02f

#define STEP_RANGE 0.15f
#define STEP_LEAST 0.9f
#define PHASE_LEAST 89
#define SCALE_X_RANGE 1.0071107e-05f
#define SCALE_X_LEAST 0.75f
#define HEIGHT_OFFSET 0.15f

void sand_pillar_update(void)
{
    Task *task = g_task_current;
    Boat *boat = g_task_current_work;
    float a, step;
    int n;
    task->id = 5;
    a = boat->time;
    task->y = PILLAR_HEIGHT;
    step = boat->rate * (rand_lfsr_unit() * STEP_RANGE + STEP_LEAST);
    if (a < GROW_FRAMES) {
        step += (a - GROW_FRAMES) * GROW_SPEED_SHARE;
        a += step;
        boat->scale.y = (a - GROW_FRAMES) * GROW_STEP + 1.0f;
    } else if (a < FALL_START) {
        a += step;
        boat->scale.y = 1.0f;
    } else {
        step -= (a - FALL_START) * FALL_STEP;
        a += step;
        boat->scale.y = 1.0f - (a - FALL_START) * FALL_STEP;
        task->y = PILLAR_HEIGHT - (a - FALL_START) * (0.35f / boat->scale.y);
    }
    n = (int)a;
    if (n >= PILLAR_FRAMES) {
        n = 0;
        a -= PILLAR_FRAMES_F;
        task->phase = (rand_lfsr() & 0x1ff) + PHASE_LEAST;
        task->state = 1;
        task->id = n;
        boat->rate = rand_lfsr_unit() * 0.15f + 0.38f;
        task->x = -44.7f - rand_lfsr_unit() * 0.6f;
        task->z = 1.2f - (float)(rand() & SC_RAND_MAX) * 1.8311105e-05f;
        boat->scale.x = boat->scale.z =
            (float)(rand() & SC_RAND_MAX) * SCALE_X_RANGE + SCALE_X_LEAST;
    }
    boat->time = a;
    render_unpack_uv16(&boat->frames[n & 15], boat->part);
    boat->mode = boat->skins[n >> 4].mode;
    boat->height = a * 0.0020833333f + HEIGHT_OFFSET;
}

#define MIN_VIEW_DOT 0.7f
#define IMAGE_BANK 21
#define SAND_PILLAR_FRAMES_COUNT 16
#define SAND_PILLAR_FRAMES_CELL_WIDTH 64
#define SAND_PILLAR_FRAMES_CELL_HEIGHT 64
#define SAND_PILLAR_FRAMES_SHEET_HEIGHT 256
#define SAND_PILLAR_PVR_PARAMETER 0x808c000a

unsigned sand_pillar_create(unsigned base, int file)
{
    Task *task;
    Boat *boat;
    Skin *skin;
    int i;
    unsigned end;

    task = task_create(SC_TASK_KIND_MESH, 1, sand_pillar_update, k_task_name_sand_pillar);
    boat = (Boat *)(task + 1);
    boat->min_view_dot = MIN_VIEW_DOT;
    skin = boat->skins;
    for (i = 2; skin < &boat->skins[6]; skin++, i++) {
        texture_load_pal4(archive_get_entry(file, i), 1, IMAGE_BANK, skin, g_work_ram->table);
        i++;
        skin++;
        texture_load_pal4(archive_get_entry(file, i), 1, IMAGE_BANK, skin, g_work_ram->table);
        i++;
        skin++;
        texture_load_pal4(archive_get_entry(file, i), 1, IMAGE_BANK, skin, g_work_ram->table);
    }
    /* SHC regalloc barrier */
    if (0U) {
        ((volatile void **)boat)[0] = (void *)task;
        ((volatile void **)boat)[1] = (void *)task;
        ((volatile void **)boat)[10] = (void *)archive_get_entry;
    } /* SHC regalloc barrier */
    end = texture_create_uv_grid((unsigned *)&boat->frames, base, SAND_PILLAR_FRAMES_COUNT,
                                 SAND_PILLAR_FRAMES_CELL_WIDTH, SAND_PILLAR_FRAMES_CELL_HEIGHT, 0,
                                 0, FRAMES_COLUMNS, FRAMES_SHEET_WIDTH,
                                 SAND_PILLAR_FRAMES_SHEET_HEIGHT, 0, 0, 0);
    task->x = -45.0f;
    task->y = PILLAR_HEIGHT;
    task->z = 0.9f;
    task->w = 1.0f;
    boat->f10 = 0.0f;
    boat->height = 0.0f;
    boat->f18 = 0.0f;
    boat->ta_ptr = &boat->ta0;
    boat->b20 = 12;
    boat->b21 = 2;
    boat->b22 = 0;
    boat->b23 = 1;
    boat->p24 = g_sand_pillar_points;
    boat->p28 = g_sand_pillar_colors;
    boat->p2C = g_sand_pillar_uvs;
    boat->p30 = g_sand_pillar_strip_indices;
    *(float *)&boat->part[0] = 0.0f;
    *(float *)&boat->part[4] = 0.0f;
    *(float *)&boat->part[8] = 1.0f;
    boat->scale.x = 1.0f;
    boat->scale.y = 1.0f;
    boat->scale.z = 1.0f;
    boat->ta0 = SAND_PILLAR_PVR_PARAMETER;
    boat->ta1 = SC_PVR_ISP_NEAREST;
    boat->ta2 = boat->skins[0].texture->format | SC_PVR_TSP_ADD;
    boat->mode = boat->skins[0].mode;
    boat->color = -1;
    boat->time = 0.0f;
    boat->rate = 0.5f;
    return end;
}

unsigned stage_silk_road_ruins_setup(unsigned base, int file)
{
    unsigned end;
    texture_free_stage_pages();
    end = 25;
    end = sand_pillar_create(sand_spawner_create(task_pool_init(base, end), file), file);
    wind_init_rotating_strong();
    if (0)
        *(void **)0 = &end; /* SHC regalloc barrier */
    return end;
}

void stage_silk_road_ruins_update(void)
{
    int n;
    task_run_all();
    n = (syTmrGetCount() + rand()) & SC_ROLL_128;
    while (n > 0) {
        rand_lfsr();
        n--;
    }
}
