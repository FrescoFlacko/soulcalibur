/* @unit 8c074fe0-8c075320 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, sway_angle_a, sway_angle_b;
} Task;
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern float rand_lfsr_unit(void);
extern int rand(void);

typedef struct { int word[8]; } Block;
typedef struct { Vec4 x, y, z, at; } Place;
typedef struct { char unk_00[40]; float ground[2]; } Table;
typedef struct {
    int unk_00[3];
    int image;                          /* 0x0C */
    int ta0, ta1, ta2, ta3;             /* 0x10 */
    int unk_20[4];
    Place place;                        /* 0x30 */
    Table *table;                       /* 0x70 */
    int angle;                          /* 0x74 */
} Shower;
typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    Block *draw;                        /* 0x3C */
    int image;
    int unk_44[8];
    float *ground, time, rate, sway;    /* 0x64 */
} Drop;
extern Task *g_task_current;
extern Shower *g_task_current_work;
extern int *g_task_sq_ptr;
extern int g_task_paused, g_task_prewarming;
extern float g_stage_effect_depth, g_camera_sway_pitch;
extern char k_task_name_lava_small_bubble[], g_ground_view_matrix[], g_vec4_origin[];
extern void lava_small_bubble_update(void);
extern int rand_lfsr(void);
extern float math_sin_angle16(int);
extern void math_mtx_rot_zyx(void *, float, float, float), render_set_ground_matrix(void *);
extern int math_load_matrix_and_translate(char *, char *);

/* Drops falling around the middle of the stage; the whole of it sways. */
void lava_bubble_spawner_update(void)
{
    Task *t = g_task_current;
    Place *place;
    float a, b, c;
    Shower *w = g_task_current_work;
    Task *self = t;
    if (!g_task_paused) {
        Task *n = task_create(1, 1, lava_small_bubble_update, k_task_name_lava_small_bubble);
        if (n) {
            Drop *d = (Drop *)(n + 1);
            float x, z, size;
            for (;;) {
                x = -100.0f + rand_lfsr_unit() * 200.0f;
                z = (rand() & 0x7fff) * 0.0061037019f + -100.0f;
                if (!(x * x + z * z < 484.0f)) break;
            }
            n->x = x;
            n->z = z;
            n->w = 1.0f;
            d->ground = w->table->ground;
            d->time = 0.0f;
            d->rate = rand_lfsr_unit() * 0.15f + 0.425f;
            size = (rand() & 0x7fff) * 0.0076296274f + 600.0f;
            d->sx = size * 0.615f;
            d->sy = size * (rand_lfsr_unit() * 0.1f + 0.9f) * 0.001f;
            d->stretch_y = 1.0f; d->stretch_x = 1.0f;
            d->depth_scale = g_stage_effect_depth * 1.1f;
            d->kind = 2;
            d->reload_view = 0;
            d->on_ground = 0;
            d->turn = rand_lfsr() & 1;
            d->wide_uvs = 0;
            d->frame = 0;
            d->draw = 0;
            d->image = w->image;
            d->sway = (rand() & 0x7fff) * 0.00003051851f;
        }
    }
    place = &w->place;
    if (!g_task_paused) {
        t->sway_angle_a += rand_lfsr() & 7;
        t->sway_angle_b += rand_lfsr() & 127;
        w->angle += (rand() & 7) + 50;
    }
    place->at.z = place->at.x = 0.0f;
    place->at.y = math_sin_angle16(w->angle) * 0.6f + 0.49999995f;
    a = math_sin_angle16(t->sway_angle_b) * 0.0081f;
    b = math_sin_angle16(self->sway_angle_a) * 0.00165f;
    { int k = t->sway_angle_b; k -= t->sway_angle_a; c = math_sin_angle16(k) * 0.001f; }
    math_mtx_rot_zyx(place, a, c, b);
    render_set_ground_matrix(place);
    g_camera_sway_pitch = -(a * 0.68f);
    math_load_matrix_and_translate(g_ground_view_matrix, g_vec4_origin);
    if (!g_task_prewarming) {
        int *from = &w->ta0;
        int *to = g_task_sq_ptr;
        to[0] = from[0];
        to[1] = from[1];
        to[2] = from[2];
        to[3] = from[3];
        to[4] = 0xccffffff;
        to[5] = 0xff372214;
        prefetch(to);
        to += 8;
        g_task_sq_ptr = to;
    }
}
