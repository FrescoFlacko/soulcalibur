/* @unit 8c07c2a0-8c07ca60 @fill NOP:00 -round=zero -speed */
/* Sets up and runs Ostrheinsburg Castle: torches, lights and view. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    short unk_00[4];
    short a;
    short unk_0A[4];
    short b;
    short unk_14[7];
    short c;
} Mesh;
typedef union {
    unsigned all;
    struct {
        unsigned char b, g, r, a;
    } part;
} Color;
typedef struct Place {
    Vec3 pos;
    int unk_0C, time, sx, sy;
    unsigned color;
} Place;
typedef struct {
    int unk_00, unk_04;
    float p0, p1;
    Mesh *src1, *dst1, *src0, *dst0;
    float width, height, sx, sy;
    float depth_scale;
    char ta_list, reload_view, on_ground;
    unsigned char half;
    char wide_uvs, fade_ease;
    short frame;
    void *image;
    int uvs, ta0, ta1, ta2, ta3;
    unsigned c0, c1;
    char unk_5C[8];
    struct Place *place;
    Color color;
    unsigned dimmed;
    int seed;
    float wave, time, step, base_width, base_height;
} Flame;
typedef struct {
    char unk_00[32];
    Vec4 pos;
    int unk_30[4];
} Task;
typedef struct {
    int unk_00[7];
    unsigned address;
    int unk_20[8];
} Image;
typedef struct {
    int unk_00[5];
    int palette[10];
    short width, height;
    int pixels[8];
} Picture;
typedef struct {
    Image *image;
    int ta3;
    int end;
} Glow;
typedef struct {
    short unk_00[11];
    short palette[8][44];
} Palettes;
typedef struct {
    int unk_00[112];
    Palettes *colours;
    short palette[8][44];
} Game;
extern Flame *g_task_current_work;
extern Game g_match;
extern Image g_texture_table[];
extern int g_system_demo_kind, g_castle_torch_uv_sheet, g_castle_torch_uv_sheet_count;
extern Vec4 g_stage_effect_depth;
extern Place g_castle_torch_places[];
extern char k_task_name_castle_light_blur[], k_task_name_castle_view[],
    k_task_name_castle_torch_flame[];
extern Task *task_create(int, int, void (*)(void), char *);
extern int task_pool_init(int, int), archive_get_entry(int, int), lz_decompress(int, Picture *);
extern unsigned short scroll_load_texture(int, int, int, int, int *);
extern void palette_load(int *, int, int, int), texture_build_glyph_uvs(int *, float, float);
extern int texture_get_size_code(int), rand(void), syTmrGenGetCount(void);
extern int starfield_create(int, float, float, float, float, float, float, float, char *, float,
                            float);
extern char *starfield_get_catalog(void);
extern int stage_leaves_create(int, int, int, float, int);
extern void texture_free_stage_pages(Task *), wind_init_rotating_strongest(void),
    task_run_all(void);
extern float g_task_light_level;
extern char g_view_matrix[], g_vec4_origin[];
extern int rand_lfsr(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_floor(float);
extern unsigned color_scale_saturate(unsigned, float);
extern void color_split_over_range(unsigned, unsigned *, unsigned *),
    math_load_matrix_and_translate(void *, void *);

#define TORCH_FRAMES 66
#define TORCH_HALF_FRAMES 33
#define LIGHT_SWAY_A 16.0f
#define LIGHT_SWAY_B 63.0f
#define ENBU_POOL 84
#define STAGE_POOL 42
#define TORCHES 9
#define STEP_PER_RED 128.0f
#define WIDTH_SCALE 0.615f
#define HEIGHT_SCALE 0.001f
#define TIME_WRAP 66.0f
#define WAVE 0.000244140625f

/* A flame of 66 frames in two halves, with a flicker now and then. */
void stage_torch_flame_update(void)
{
    Flame *f = g_task_current_work;
    unsigned n;
    float a, b, k;
    f->width = f->base_width;
    f->height = f->base_height;
    f->sy = f->sx = 1.0f;
    n = (unsigned)(f->time = f->time + f->step + rand_lfsr_unit() * 0.21875f - 0.09375f);
    if (n >= TORCH_FRAMES) {
        n -= TORCH_FRAMES;
        f->time -= TIME_WRAP;
        f->half = 0;
    } else if (n >= TORCH_HALF_FRAMES) {
        f->half = 1;
        n -= TORCH_HALF_FRAMES;
    }
    f->frame = n;
    a = f->wave;
    b = g_task_light_level;
    if (a == 0.0f && (rand_lfsr() & SC_ROLL_256) == f->seed)
        f->wave = WAVE;
    k = math_sin_turns(a);
    a += rand_lfsr_unit() * 0.0017089844f + 0.0026855469f;
    if (a > 0.5f)
        a = 0.0f;
    f->wave = a;
    if (b >= 1.0f)
        b += k * 0.125f;
    f->dimmed = color_scale_saturate(f->color.all, b);
    color_split_over_range(f->dimmed, &f->c0, &f->c1);
    if (!(f->seed & 1))
        f->c1 = 0;
}

void stage_castle_view_task(void)
{
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

/* Slides the corners of two meshes on two waves. */
void stage_castle_light_blur_update(void)
{
    Flame *f = g_task_current_work;
    float a, b;
    Mesh *mesh, *dst;
    int u;
    a = f->p0;
    b = f->p1;
    a += rand_lfsr_unit() * 0.124755859375f + 0.07006836f;
    b += rand_lfsr_unit() * 0.216796875f + 0.004150391f;
    a -= math_floor(a);
    b -= math_floor(b);
    f->p0 = a;
    f->p1 = b;
    mesh = f->src0;
    dst = f->dst0;
    u = (int)(math_sin_turns(a) * LIGHT_SWAY_A);
    dst->a = mesh->a + u;
    mesh = f->src1;
    dst = f->dst1;
    u = (int)(math_sin_turns(b) * LIGHT_SWAY_B);
    dst->b = mesh->b + u;
    dst->c = mesh->c + (u >> 4);
}

/* Starts the task that slides the palettes' colours. */
int stage_castle_light_blur_create(int base)
{
    Flame *f = (Flame *)(task_create(SC_TASK_KIND_NO_DRAW, 1, stage_castle_light_blur_update,
                                     k_task_name_castle_light_blur) +
                         1);
    Palettes *colours = g_match.colours;
    f->unk_00 = 0;
    f->unk_04 = 1;
    f->src1 = (Mesh *)colours->palette[1];
    f->dst1 = (Mesh *)g_match.palette[1];
    f->src0 = (Mesh *)colours->palette[0];
    f->dst0 = (Mesh *)g_match.palette[0];
    return base;
}

#define PVR_TEXTURE_WORD 0x2a000000
#define PALETTE_START 256
#define PALETTE_COLORS 16
#define CASTLE_TORCH_UV_SHEET_COUNT 33
#define PVR_TSP_WORD 0x91a0c0
#define LEAVES_BANK 20
#define LEAVES_HEIGHT (-2.5f)

/* Loads the flame's picture and starts nine flames, each with its reflection. */
int stage_castle_setup(int base, int file)
{
    char name[256]; /* never used, but the original's frame has room for it */
    Task *task;
    Glow *glow;
    Picture *to;
    Image *image;
    Flame *f;
    Place *p;
    int i, j, n, end, ta2, points, mem, next;
    float z, wide;
    int size;

    points = g_system_demo_kind < 0 ? ENBU_POOL : STAGE_POOL;
    mem = task_pool_init(base, points);
    mem = stage_castle_light_blur_create(mem);
    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, stage_castle_view_task, k_task_name_castle_view);
    glow = (Glow *)(task + 1);
    texture_free_stage_pages(task);
    to = (Picture *)((mem & ~31) - ((int)&((Picture *)0)->pixels & 31) + 64);
    {
        int length = lz_decompress(archive_get_entry(file, 4), to);
        end = length + (int)to;
    }
    n = (short)to->height;
    {
        unsigned short id = scroll_load_texture(n, n, 1280, 1, to->pixels);
        points = id;
    }
    glow->image = image = &g_texture_table[points];
    glow->ta3 = image->address >> 3 & SC_PVR_TEXTURE_ADDRESS | PVR_TEXTURE_WORD;
    palette_load(to->palette, PALETTE_START, PALETTE_COLORS, 0);
    end = (end + SC_ALIGN_32) & ~SC_ALIGN_32;
    next = end + 528;
    glow->end = end;
    g_castle_torch_uv_sheet_count = CASTLE_TORCH_UV_SHEET_COUNT;
    g_castle_torch_uv_sheet = end;
    texture_build_glyph_uvs(&g_castle_torch_uv_sheet, (unsigned)n, (unsigned)n);
    size = texture_get_size_code(n);
    size = size | size << 3;
    i = 0;
    ta2 = size | PVR_TSP_WORD;
start: /* SHC regalloc barrier */
    for (; i < TORCHES; i++) {
        p = &g_castle_torch_places[i];
        for (j = 0; j < 2; j++) {
            task = task_create(SC_TASK_KIND_SPRITE, 1, stage_torch_flame_update,
                               k_task_name_castle_torch_flame);
            f = (Flame *)(task + 1);
            f->seed = j + i * 2;
            f->image = &f->ta0;
            f->ta0 = SC_PVR_TA_SPRITE_OFFSET;
            f->ta1 = SC_PVR_ISP_NO_DEPTH_WRITE;
            f->ta2 = ta2;
            f->ta3 = glow->ta3;
            f->color.all = p->color;
            f->fade_ease = 1;
            f->time = (unsigned)(!j * 1056 + p->time) / 32.0f;
            wide = 20 - !j * 4;
            f->step = wide / 32.0f * f->color.part.r / STEP_PER_RED;
            f->place = p;
            f->base_width = (unsigned)p->sx * WIDTH_SCALE / (wide = 58.0f - 9.0f * !j);
            f->base_height =
                (unsigned)p->sx * HEIGHT_SCALE / wide * (float)(unsigned)p->sy / SC_FIXED_ONE;
            z = g_stage_effect_depth.x;
            if (!j)
                z *= 0.999f;
            f->depth_scale = z;
            task->pos.x = p->pos.x;
            task->pos.y = p->pos.y;
            task->pos.z = p->pos.z;
            task->pos.w = 1;
            if (!j) {
                task->pos.y -= f->base_height * 0.07f / 615.0f;
                f->color.part.a = f->color.part.a >> 1;
                f->ta2 |= 0x8c000000;
            } else
                f->ta2 |= SC_PVR_BLEND_ADD;
            f->on_ground = 1;
            f->uvs = end;
            f->frame = (rand() + syTmrGenGetCount()) % 33u;
            f->ta_list = 2;
            f->reload_view = 0;
        }
    }
    end = starfield_create(next, 0.13888889f, 0.025f, 0.8213728f, 0.20833332f, 0.000011574074f,
                           -0.015f, 0.2f, starfield_get_catalog(), 380000.0f, 100000.0f);
    mem = stage_leaves_create(end, file, 1, LEAVES_HEIGHT, LEAVES_BANK);
    wind_init_rotating_strongest();
    return mem;
}

void stage_castle_update(void)
{
    task_run_all();
}
