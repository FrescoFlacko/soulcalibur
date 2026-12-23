/* @unit 8c081620-8c081cc0 -round=zero -speed */
#include "game/stage_task.h"

typedef struct { float x, y, z, w; } Vec4;
typedef struct { float f[4]; } Place;
typedef struct { char unk_00[0x17afe0]; char table[4]; } Mem;
typedef struct { int unk_00[2]; } Cell;
typedef struct { int unk_00[12]; int format; } Image;
typedef struct {
    int unk_000[3];
    float unk_00C, sway_x;
    int unk_014;
    float sway_z;
    void *draw;                 /* 0x1C */
    char mode, sides, unk_022, unk_023;
    void *points;
    Cell *cell;                 /* 0x28 */
    void *uv, *index;
    int uv_rect;
    int unk_038;
    float unk_03C, unk_040, pulse, unk_048;
    int color;                  /* 0x4C */
    int frames;
    float frame_time;
    float frame_rate;
    float unk_05C;
    int ta0, ta1, ta2, ta3;     /* 0x60 */
    Image *front, *back;        /* 0x70 */
    int cell_index;
    float sway_x_phase;
    float sway_z_phase;
    float pulse_phase;
    float base_pulse;
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern void render_unpack_uv16(int source, int *target);
extern Cell g_sacred_flame_color_cells[];

#define FRAMES 32
#define CELLS  12

extern void palette_shift_from_color(unsigned y, unsigned height, float shade, int mode);
extern int g_palette_dirty_banks;
typedef struct { float phase0, phase1; } Wave;

void stage_colosseum_palette_blink(void)
{
    Wave *work = (Wave *)g_task_current_work;
    float angle, shade;
    int height;

    angle = work->phase0;
    angle += 0.0f + (rand() & 0x7FFF) * 2.4414806e-6f;
    angle -= math_floor(angle);
    work->phase0 = angle;
    shade = math_sin_turns(angle) + 1.0f;
    shade *= 0.57f;
    shade -= 0.43f;
    angle = work->phase1;
    angle -= rand_lfsr_unit() * 0.01f;
    angle -= math_floor(angle);
    work->phase1 = angle;
    height = (math_sin_turns(angle) + 1.0f) * 1.05f;
    { unsigned y = 8 - height; height += 392; palette_shift_from_color(height, y, shade, 0); }
    g_palette_dirty_banks |= 0x1000;
}

void sacred_flame_update(void)
{
    int k858 = 16;
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float start;
    float frame;
    float angle;
    int last;
    int next;
    int cell;

    start = work->frame_time;
    last = start;
    frame = start;
    frame += work->frame_rate + rand_lfsr_unit() * 0.03f;
    if ((int)frame >= FRAMES)
        frame -= 32.0f;
    next = frame;
    work->frame_time = frame;
    render_unpack_uv16(work->frames + next * k858, &work->uv_rect);
    if (last != next) {
        cell = work->cell_index;
        if (task->frames) {
            work->sway_z_phase += RANDOM(0.011f);
            work->sway_x_phase -= 0.009f * rand_lfsr_unit();
            work->sway_z = math_sin_turns(work->sway_z_phase) * 0.005f;
            work->sway_x = math_sin_turns(work->sway_x_phase) * 0.003f;
            cell++;
            if (cell >= CELLS)
                cell = 0;
        } else {
            work->sway_z_phase -= RANDOM(0.006f);
            work->sway_x_phase += rand_lfsr_unit() * 0.013f;
            work->sway_z = math_sin_turns(work->sway_z_phase) * 0.008f;
            work->sway_x = math_sin_turns(work->sway_x_phase) * 0.01f;
            if (!cell)
                cell = CELLS - 1;
            cell--;
        }
        work->cell_index = cell;
        work->cell = &g_sacred_flame_color_cells[cell];
    }
    angle = work->pulse_phase;
    angle += rand_lfsr_unit() * (task->frames ? 0.009f : 0.015f);
    angle -= math_floor(angle);
    work->pulse_phase = angle;
    work->pulse = work->base_pulse * (0.9f + math_sin_turns(angle) * 0.1f);
}

extern int g_work_ram, g_sacred_flame_uv_sheet, g_sacred_flame_uv_sheet_count;
extern char k_task_name_sacred_flame[], k_task_name_colosseum_palette_blink[];
extern char g_sacred_flame_uvs_second[], g_sacred_flame_uvs_first[], g_sacred_flame_points[], g_sacred_flame_strip_indices[];
extern Vec4 g_sacred_flame_positions[];
extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, Image **out, char *work);
extern void palette_set_brightness(int width, int from, int to);
extern void texture_build_glyph_uvs(int *table, float width, float height);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);

/* Starts the two sheets of water; returns the end of the memory used. */
int sacred_flame_create(int base, int file)
{
    float size;
    Image *image[2]; int i; Effect *work; Task *task;

    texture_load_pal4(archive_get_entry(file, 2), 1, 21, image, ((Mem *)g_work_ram)->table);
    palette_set_brightness(336, 16, 280);
    base = (base + 31) & ~31;
    file = base + 512;
    g_sacred_flame_uv_sheet_count = 32;
    g_sacred_flame_uv_sheet = base;
    size = 256.0f;
    texture_build_glyph_uvs(&g_sacred_flame_uv_sheet, size, size);
    for (i = 0; i < 2; i++) {
        task = task_create(5, 1, sacred_flame_update, k_task_name_sacred_flame);
        work = (Effect *)(task + 1);
        work->front = image[0];
        work->back = image[1];
        work->frames = base;
        work->unk_00C = 0.8f;
        work->draw = &work->ta0;
        work->ta0 = 0x8080000a;
        work->ta1 = 0xcc000000;
        work->ta2 = work->front->format | 0x8491a0c0;
        work->ta3 = (int)work->back;
        if (i) {
            work->uv = g_sacred_flame_uvs_second;
            work->frame_rate = 0.6f;
            work->base_pulse = work->pulse = 1.0f;
            work->unk_040 = 1.0f;
            work->unk_048 = 1.0f;
        } else {
            work->uv = g_sacred_flame_uvs_first;
            work->frame_rate = 0.33f;
            work->pulse = work->base_pulse = 1.4f;
            work->unk_040 = 0.9f;
            work->unk_048 = 0.9f;
        }
        work->sway_z_phase = rand_lfsr_unit();
        task->frames = i;
        *(Vec4 *)&task->pos.x = *(g_sacred_flame_positions + i);
        work->cell = g_sacred_flame_color_cells;
        work->mode = 12;
        work->sides = 2;
        work->unk_022 = 1;
        work->unk_023 = 1;
        work->points = g_sacred_flame_points;
        work->index = g_sacred_flame_strip_indices;
        work->unk_03C = 0.8f;
        work->color = 0xffe8e8e8;
        work->unk_05C = 255.0f;
        work->frame_time = 0.0f;
    }
    return file;
}

extern int texture_free_stage_pages(int), task_adjust_pool_count(int), task_pool_init(int, int), fountains_create(int, int);
extern void palette_load(int, int, int, int), wind_init_diagonal(void);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);
extern float math_get_last_cos(void);
extern char k_task_name_colosseum_palette_blink[];

/* Sets up everything of a stage; returns the end of the space it takes at `base`. */
int stage_colosseum_setup(int base, int file)
{
    int n;
    float s;
    register float c;
    float k;
    Task *task;
    Wave *wave;
    texture_free_stage_pages(base);
    n = task_adjust_pool_count(128);
    base = sacred_flame_create(fountains_create(task_pool_init(base, n), file), file);
    n = archive_get_entry(file, 0);
    s = math_sin_turns(0.25f);
    c = math_get_last_cos();
    k = 0.0023579f;
    s *= k;
    c *= k;
    water_create(n, 70, 16, s, c, 0.46f, 0.05f, 0.01f, -0.05f, 0x20000000, 0);
    palette_load(archive_get_entry(file, 4), 384, 16, 0);
    task = task_create(0, 1, stage_colosseum_palette_blink, k_task_name_colosseum_palette_blink);
    wave = (Wave *)(task + 1);
    wave->phase0 = (rand() & 0x7fff) * 0.00003051851f;
    wave->phase1 = (rand() & 0x7fff) * 0.00003051851f;
    wind_init_diagonal();
    return base;
}
