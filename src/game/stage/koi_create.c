/* @unit 8c079100-8c079400 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[48]; unsigned address; } Texture;
typedef struct { Texture *texture; unsigned mode; } Skin;
typedef struct { unsigned parameter, isp, tsp, texture; } Packet;
typedef struct { unsigned char b, g, r, a; } Color;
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
    union { Color part; unsigned all; } color;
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
typedef struct { char unk_00[32]; float x, y, z, w; char unk_30[16]; } Task;
typedef struct { Vec3 at; float w; } Spot;
extern Vec4 g_koi_start_points[3];
extern char g_koi_body_points[], g_koi_strip_indices[], g_koi_uvs[], k_task_name_koi[];
typedef struct { unsigned mode; int unk_04; } Mode;
extern Mode g_koi_splash_texture_word;
typedef struct { char unk_00[0x17afe0]; char table[32]; } Stage;
extern Stage *g_work_ram;
extern float g_stage_effect_depth;
extern void *archive_get_entry(int, int);
extern void texture_load_pal4(void *, int, int, Skin *, char *);
extern int texture_create_uv_grid();
extern Task *task_create(int, int, void (*)(void), void *);
extern void koi_update(void);
extern int rand(void);
extern float rand_lfsr_unit(void);

/* Lights the three flames of a stage. */
int koi_create(int arg, int file)
{
    Skin first, second;
    int result, shared;

    int i;
    Task *t;
    Flame *f;
    texture_load_pal4(archive_get_entry(file, 4), 1, 19, &first, g_work_ram->table);
    texture_load_pal4(archive_get_entry(file, 5), 1, 20, &second, g_work_ram->table);
    g_koi_splash_texture_word.mode = first.mode | 0x2a600000;
    result = texture_create_uv_grid(&shared, arg, 32, 63, 31, 1, 1, 4, 256, 256, 1, 1, 0);
    for (i = 0; i < 3; i++) {
        t = task_create(5, 1, koi_update, k_task_name_koi);
        f = (Flame *)(t + 1);
        t->x = f->pos.x = g_koi_start_points[i].x;
        t->y = f->pos.y = g_koi_start_points[i].y;
        t->z = f->pos.z = g_koi_start_points[i].z;
        t->w = 1.0f;
        f->min_view_dot = 0.8f;
        f->radius = g_koi_start_points[i].w;
        f->shared = shared;
        f->rot_z = 0.0f;
        f->rot_x = 0.0f;
        f->packet = &f->own;
        f->own.parameter = 0x80840008;
        f->own.isp = 0xc8000000;
        f->own.tsp = second.texture->address | 0x9491a0c0;
        f->own.texture = second.mode;
        f->point_count = 8;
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
        f->scale.x = rand_lfsr_unit() * 0.25f + 1.0f;
        f->scale.y = rand_lfsr_unit() * 0.25f + 1.0f;
        f->scale.z = rand_lfsr_unit() * 0.25f + 1.0f;
        f->color.part.r = (int)(((float)(rand() & 0x7fff) * 4.577776191e-06f + 0.85f) * 150.0f);
        f->color.part.g = (int)((rand_lfsr_unit() * 0.15f + 0.85f) * 215.0f);
        f->color.part.b = (int)(((float)(rand() & 0x7fff) * 4.577776191e-06f + 0.85f) * 175.0f);
        f->color0 = f->color.all;
        f->rot_y = rand_lfsr_unit();
        f->state = 0.0f;
    }
    return result;
}
