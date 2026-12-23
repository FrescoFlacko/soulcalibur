/* @unit 8c07ea60-8c07f2e0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { float m[4][4]; } Matrix;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, turn_counter, unk_3C;
} Task;
typedef struct { int unk_00[12]; int format; } Image;
typedef struct { Image *image; int second; } Pair;
typedef struct { char unk_00[0x17afe0]; char table[4]; } Game;
typedef struct {
    Pair skin;
    int least, spread, wait, missed;    /* 0x08 */
    int always;                         /* 0x18 */
    int unk_1C;
    float chance, height;               /* 0x20 */
    int unk_28[2];
    float low[2], high[2];              /* 0x30 */
    int uv0, uv1, uv2, uv3;             /* 0x40 */
    int ta0, ta1, ta2, ta3, color, over;    /* 0x50 */
} Source;
typedef struct {
    int unk_00[8];
    float width, height, sx, sy, sz;    /* 0x20 */
    char mode, reload_view, on_ground; unsigned char turn;  /* 0x34 */
    short wide_uvs, frame;
    int *look;                          /* 0x3C */
    int *uv;                            /* 0x40 */
    int unk_44[3];
    float dx, dy, dz;                   /* 0x50 */
    int unk_5C;
    unsigned color;                     /* 0x60 */
    float drift_phase_x, drift_phase_z;
} Drop;
typedef struct { char unk_000[52]; float y; char unk_038[200]; } Part;
typedef struct { Part parts[5]; } Model;
typedef struct { char unk_0000[468]; Matrix *model; char unk_01D8[17412]; } Player;
typedef struct { char unk_000[252]; float rx, ry, rz; char unk_108[52]; Vec3 at; } View;
extern Task *g_task_current;
extern Source *g_task_current_work;
extern unsigned g_task_paused;
extern int g_system_paused;
extern Player g_fighter_models[];
extern View g_camera_state;
extern Vec3 g_wind_vector;
extern char k_task_name_snow_flake[], k_task_name_snow_spawner[];
extern char g_view_matrix[], g_vec4_origin[];
extern Game *g_work_ram;
extern int g_system_demo_kind;                 /* g_system.still */
extern int g_task_prewarming, g_task_run_count;
typedef struct { int unk_00[56]; int still; } Setup;
extern Setup g_system;
extern void math_load_matrix_and_translate(char *, char *);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void snow_flake_update(void);
extern int syTmrGenGetCount(void), rand(void);
extern int syTmrGetCount(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_get_last_cos(void);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);

/* Keeps a rain of drops going around the two players. */
void snow_spawner_update(void)
{
    Drop *d;
    Task *t = g_task_current;
    Source *s = g_task_current_work;
    int stop = g_task_paused | g_system_paused;
    int i;
    Vec3 *wind;
    Task *made;

    for (i = 0; i < 2; i++) {
        Matrix *m = g_fighter_models[i].model;
        float high = m[4].m[3][1] + 0.4f;
        float low = m[16].m[3][1];
        if (high > low) {
            if (low > m[19].m[3][1]) low = m[19].m[3][1];
            low -= 0.15f;
        } else {
            float swap = low;
            low = high;
            high = swap;
            if (m[19].m[3][1] > high) high = m[19].m[3][1];
            high += 0.15f;
        }
        s->low[i] = low;
        s->high[i] = high;
    }
    i = s->wait;
    if (!stop && (s->wait = i - 1, i <= 0 || s->always)) {
        made = task_create(2, 1, snow_flake_update, k_task_name_snow_flake);
        if (made) {
            d = (Drop *)(made + 1);
            s->wait = (syTmrGenGetCount() & s->spread) + s->least;
            if (s->least) s->wait += t->children / 8;
            s->missed = 0;
            if (!s->always) {
                Vec4 v;
                Matrix m;
                View *view = &g_camera_state;
                float dist, turn, sine, cosine;
                dist = rand_lfsr_unit();
                if (dist > s->chance) {
                    dist = rand_lfsr_unit();
                    turn = rand_lfsr_unit();
                    dist *= 12.0f;
                    turn *= 0.22222223f;
                    turn -= 0.111111112f;
                    sine = math_sin_turns(turn);
                    cosine = math_get_last_cos();
                    v.x = dist * sine;
                    v.z = -(dist * cosine);
                    if (0.07777778f > fabsf(turn)) {
                        turn = rand_lfsr_unit() * 2.0f;
                        turn += dist * 0.47f;
                        v.y = turn;
                    }
                    else v.y = 1.0f + rand_lfsr_unit() * 7.0f;
                } else {
                    dist = rand_lfsr_unit();
                    turn = rand_lfsr_unit();
                    dist *= 12.0f;
                    turn *= 0.7777778f;
                    turn -= 0.3888889f;
                    turn += 0.5f;
                    sine = math_sin_turns(turn);
                    cosine = math_get_last_cos();
                    v.x = dist * sine;
                    dist *= cosine; v.z = -dist;
                    v.y = 1.0f + rand_lfsr_unit() * 8.0f;
                }
                v.w = 1.0f;
                math_mtx_rot_zyx(&m, view->rx, view->ry, view->rz);
                m.m[3][0] = view->at.x;
                m.m[3][1] = view->at.y;
                m.m[3][2] = view->at.z;
                ld_ext((void *)&m);
                ftrv((float *)&v, (float *)&made->pos);
            } else {
                int tries = 3;
                do {
                    made->pos.x = rand() * 0.00073242188f + -12.0f;
                    made->pos.z = 0.00073242188f * rand() + -12.0f;
                } while (10.0f < fabsf(made->pos.x) || (fabsf(made->pos.z) > 10.0f && tries-- > 0));
                made->pos.y = rand() * 0.00024414063f + 1.0f;
                made->pos.w = 1.0f;
            }
            wind = &g_wind_vector;
            d->dx = wind->x * 0.018181818f + math_sin_turns(rand_lfsr_unit()) * 0.16f;
            d->dy = (float)(unsigned)(((syTmrGetCount() & 63) + 9) * 16) * 0.001f;
            d->dz = wind->z * 0.018181818f + math_sin_turns((rand() & 0x7fff) * 0.00003051851f) * 0.16f;
            d->width = d->height = 14.759999f - rand_lfsr_unit() * 5.0f;
            d->sy = 1.0f;
            d->sx = 1.0f;
            d->sz = 1.0f;
            d->mode = 2;
            d->reload_view = 0;
            d->on_ground = 0;
            d->turn = rand() & 3;
            t->turn_counter = d->turn * 16;
            d->frame = 0;
            d->look = &s->ta0;
            d->uv = &s->uv0;
            d->drift_phase_x = rand_lfsr_unit();
            d->drift_phase_z = (rand() & 0x7fff) * 0.00003051851f;
            d->color = 0x99999999;
        } else {
            s->wait = 3;
            s->missed += 1;
        }
    }
    s->height = 13.0f - s->missed * 0.5f;
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
    s->color = 0xcc6e7a8e;
}

extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, Pair *image, char *table);
extern void wind_update_turning(void), task_run_all(void);

/* Starts the clouds of drops and lets them run in; returns the end of the memory used. */
int snow_create(int base, int file)
{
    Pair skin;
    Task *t;
    Source *s;
    int i, n;

    texture_load_pal4(archive_get_entry(file, 2), 1, 19, &skin, g_work_ram->table);
    for (i = 0; i < (g_system.still < 0 ? 6 : 1); i++) {
        t = task_create(8, 1, snow_spawner_update, k_task_name_snow_spawner);
        s = (Source *)(t + 1);
        s->skin.image = skin.image;
        s->skin.second = skin.second;
        if (g_system.still < 0) {
            s->least = 0;
            s->spread = 1;
            s->unk_1C = 300;
            s->chance = 0.65f;
            n = 495;
        } else {
            s->least = 0;
            s->spread = 1;
            s->unk_1C = 180;
            s->chance = 0.55f;
            n = 145;
        }
        s->uv0 = 0;
        s->uv1 = 0x3f400000;
        s->uv2 = 0x3f403f40;
        s->uv3 = 0x3f40;
        s->ta0 = 0xa0800009;
        s->ta1 = 0xc8000000;
        s->ta2 = 0x8491a0d2;
        s->ta3 = s->skin.second;
        s->color = 0xff6e7a8e;
        s->over = 0;
    }
    s->always = 1;
    g_task_prewarming = 1;
    for (i = n; i > 0; i--) {
        g_task_run_count = 0;
        if (!(i & 63)) wind_update_turning();
        task_run_all();
    }
    g_task_prewarming = 0;
    s->always = 0;
    return base;
}

extern int texture_free_stage_pages(void), task_adjust_pool_count(int), task_pool_init(int, int);
extern int smoke_texture_create(int base, int file, int *, int *), boats_create_winter(int, int);
extern void breath_emitters_create(int, int), palette_load(int, int, int, int), wind_clear(void), wind_init_snow(void);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);

/* Sets up everything of a stage; returns the end of the space it takes at `base`. */
int stage_takamatsu_winter_setup(int base, int file)
{
    unsigned next;
    int at, size, end, image;

    next = g_system_demo_kind < 0 ? 505 : 155;
    texture_free_stage_pages();
    next = task_adjust_pool_count(next);
    end = task_pool_init(base, next);
    at = (end + 31) & ~31;
    next = at + 8;
    next = smoke_texture_create(next, archive_get_entry(file, 1), &at, &size);
    breath_emitters_create(at, size);
    base = boats_create_winter(next, file);
    next = archive_get_entry(file, 0);
    image = archive_get_entry(file, 3);
    water_create(next, 70, 16, 0.0f, 0.0f, 0.3f, 0.05f, 0.002f, -0.6f, 0x20000000, 0);
    palette_load(image, 384, 16, 0);
    wind_clear();
    wind_init_snow();
    return snow_create(base, file);
}
