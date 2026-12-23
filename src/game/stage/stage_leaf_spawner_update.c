/* @unit 8c07bb20-8c07c060 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { float m[4][4]; } Matrix;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct { int unk_00; int texture; } Skin;
typedef struct {
    int unk_00[4];
    Skin skins[4];                      /* 0x10 */
    int least, spread, wait, missed;    /* 0x30 */
    int always;                         /* 0x40 */
    int unk_44;
    float chance, height;               /* 0x48 */
    float low[2], high[2];              /* 0x50 */
} Source;
typedef struct {
    float a, b, c;
    short kind; char rotation_mode, fade_ease;
    char point_count, own_uvs, own_points, shadow_alpha;
    Source *source;                     /* 0x14 */
    int color; unsigned offset_color;
    int unk_20[4];
    void *shape;                        /* 0x30 */
    char unk_34[68];
    float x, y, z;                      /* 0x78 */
    char unk_84[16];
    int texture;                        /* 0x94 */
} Drop;
typedef struct { char unk_000[52]; float y; char unk_038[200]; } Part;
typedef struct { Part parts[5]; } Model;
typedef struct { char unk_0000[468]; Matrix *model; char unk_01D8[17412]; } Player;
typedef struct { char unk_000[252]; float rx, ry, rz; char unk_108[52]; Vec3 at; } View;
extern Task *g_task_current;
extern Source *g_task_current_work;
extern unsigned g_task_paused; extern int g_system_paused;
extern Player g_fighter_models[];
extern View g_camera_state;
extern Vec3 g_wind_vector[];
#define g_wind_vector g_wind_vector[0]
extern char g_leaf_quad_points[];
extern char k_task_name_stage_leaf[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void stage_leaf_update(void);
extern int syTmrGenGetCount(void), rand_lfsr(void), rand(void);
extern int syTmrGetCount(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_get_last_cos(void);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);

/* Keeps a rain of drops going around the two players. */
void stage_leaf_spawner_update(void)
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
        made = task_create(4, 1, stage_leaf_update, k_task_name_stage_leaf);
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
                    dist *= 17.0f;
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
                    dist *= 17.0f;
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
                    made->pos.x = rand() * 0.0010986329f + -18.0f;
                    made->pos.z = 0.0010986329f * rand() + -18.0f;
                } while (10.0f < fabsf(made->pos.x) || (fabsf(made->pos.z) > 10.0f && tries-- > 0));
                made->pos.y = rand() * 0.00024414063f + 1.0f;
                made->pos.w = 1.0f;
            }
            d->c = rand_lfsr() * 0.00003051851f;
            d->a = (float)(unsigned)(syTmrGetCount() & 0xffff) * 0.000015259022f;
            d->b = (float)(unsigned)(syTmrGenGetCount() & 0xffff) * 0.000015259022f;
            wind = &g_wind_vector;
            d->x = wind->x * 0.00390625f;
            d->y = (float)(unsigned)(((syTmrGetCount() & 63) + 31) * 16) * 0.001f;
            d->z = 0.00390625f * wind->z;
            d->shape = g_leaf_quad_points;
            d->own_uvs = 0;
            d->kind = 2;
            d->rotation_mode = 1;
            d->point_count = 3;
            d->own_points = 1;
            d->color = 0xff808080;
            d->offset_color = 0;
            d->source = s;
            d->texture = s->skins[rand_lfsr() & 3].texture;
        } else {
            s->wait = 7;
            s->missed += 1;
        }
    }
    s->height = 13.0f - s->missed * 0.5f;
}
