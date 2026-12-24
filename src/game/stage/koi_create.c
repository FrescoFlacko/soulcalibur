/* @unit 8c079100-8c079400 @fill NOP:00 -round=zero -speed */
/* Creates the koi. */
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
    unsigned char b, g, r, a;
} Color;
typedef struct {
    char unk_00[12];
    float min_view_dot, rot_x, rot_y, rot_z;
    Packet *packet;
    unsigned char point_count, ta_list, color_mode, strip_flags;
    void *vertices;
    int colors;
    void *uvs, *strip;
    float scroll_u, scroll_v, depth_scale;
    Vec3 scale;
    union {
        Color part;
        unsigned all;
    } color;
    Vec3 pos;
    char unk_5C[12];
    float radius;
    char unk_6C[16];
    float state;
    char unk_80[12];
    int shared;
    Packet own;
    char unk_A0[16];
    unsigned color0;
} Flame;
typedef struct {
    char unk_00[32];
    float x, y, z, w;
    char unk_30[16];
} Task;
typedef struct {
    Vec3 at;
    float w;
} Spot;
extern Vec4 g_koi_start_points[3];
extern char g_koi_body_points[], g_koi_strip_indices[], g_koi_uvs[], k_task_name_koi[];
typedef struct {
    unsigned mode;
    int unk_04;
} Mode;
extern Mode g_koi_splash_texture_word;
typedef struct {
    char unk_00[0x17afe0];
    char table[32];
} Stage;
extern Stage *g_work_ram;
extern float g_stage_effect_depth;
extern void *archive_get_entry(int, int);
extern void texture_load_pal4(void *, int, int, Skin *, char *);
extern int texture_create_uv_grid();
extern Task *task_create(int, int, void (*)(void), void *);
extern void koi_update(void);
extern int rand(void);
extern float rand_lfsr_unit(void);

#define FIRST_BANK 19
#define SECOND_BANK 20
#define SHARED_COUNT 32
#define SHARED_CELL_WIDTH 63
#define SHARED_CELL_HEIGHT 31
#define SHARED_COLUMNS 4
#define SHARED_SHEET_WIDTH 256
#define SHARED_SHEET_HEIGHT 256
#define KOI_START_POINTS 3
#define MIN_VIEW_DOT 0.8f
#define PVR_PARAMETER 0x80840008
#define POINT_COUNT 8
#define SCALE_X_RANGE 0.25f
#define SCALE_Y_RANGE 0.25f
#define SCALE_Z_RANGE 0.25f
#define RED_RANGE 4.577776191e-06f
#define RED_LEAST 0.85f
#define RED_SCALE 150.0f
#define GREEN_RANGE 0.15f
#define GREEN_LEAST 0.85f
#define GREEN_SCALE 215.0f
#define BLUE_RANGE 4.577776191e-06f
#define BLUE_LEAST 0.85f
#define BLUE_SCALE 175.0f

/* Puts the three koi in the water; returns the end of the memory used. */
int koi_create(int arg, int file)
{
    Skin first, second;
    int result, shared;

    int i;
    Task *task;
    Flame *f;
    texture_load_pal4(archive_get_entry(file, 4), 1, FIRST_BANK, &first, g_work_ram->table);
    texture_load_pal4(archive_get_entry(file, 5), 1, SECOND_BANK, &second, g_work_ram->table);
    g_koi_splash_texture_word.mode = first.mode | 0x2a600000;
    result =
        texture_create_uv_grid(&shared, arg, SHARED_COUNT, SHARED_CELL_WIDTH, SHARED_CELL_HEIGHT, 1,
                               1, SHARED_COLUMNS, SHARED_SHEET_WIDTH, SHARED_SHEET_HEIGHT, 1, 1, 0);
    for (i = 0; i < KOI_START_POINTS; i++) {
        task = task_create(SC_TASK_KIND_MESH, 1, koi_update, k_task_name_koi);
        f = (Flame *)(task + 1);
        task->x = f->pos.x = g_koi_start_points[i].x;
        task->y = f->pos.y = g_koi_start_points[i].y;
        task->z = f->pos.z = g_koi_start_points[i].z;
        task->w = 1.0f;
        f->min_view_dot = MIN_VIEW_DOT;
        f->radius = g_koi_start_points[i].w;
        f->shared = shared;
        f->rot_z = 0.0f;
        f->rot_x = 0.0f;
        f->packet = &f->own;
        f->own.parameter = PVR_PARAMETER;
        f->own.isp = SC_PVR_ISP_NEAREST;
        f->own.tsp = second.texture->address | SC_PVR_TSP_BLEND;
        f->own.texture = second.mode;
        f->point_count = POINT_COUNT;
        f->ta_list = 2;
        f->color_mode = 2;
        f->strip_flags = 0;
        f->vertices = g_koi_body_points;
        f->colors = 0;
        f->uvs = g_koi_uvs;
        f->strip = g_koi_strip_indices;
        f->scroll_u = 0.0f;
        f->scroll_v = 0.0f;
        f->depth_scale = g_stage_effect_depth;
        f->scale.x = rand_lfsr_unit() * SCALE_X_RANGE + 1.0f;
        f->scale.y = rand_lfsr_unit() * SCALE_Y_RANGE + 1.0f;
        f->scale.z = rand_lfsr_unit() * SCALE_Z_RANGE + 1.0f;
        f->color.part.r =
            (int)(((float)(rand() & SC_RAND_MAX) * RED_RANGE + RED_LEAST) * RED_SCALE);
        f->color.part.g = (int)((rand_lfsr_unit() * GREEN_RANGE + GREEN_LEAST) * GREEN_SCALE);
        f->color.part.b =
            (int)(((float)(rand() & SC_RAND_MAX) * BLUE_RANGE + BLUE_LEAST) * BLUE_SCALE);
        f->color0 = f->color.all;
        f->rot_y = rand_lfsr_unit();
        f->state = 0.0f;
    }
    return result;
}
