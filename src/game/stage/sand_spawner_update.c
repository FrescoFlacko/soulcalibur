/* @unit 8c07cdc0-8c07d520 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { float m[4][4]; } Matrix;
typedef struct { int unk_00[12]; int format; } Image;
typedef struct { Image *image; int second; } Pair;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    Pair skin;
    int points;                         /* 0x08 */
    short unk_0C, first, last, unk_12;  /* 0x0C */
    int count;                          /* 0x14 */
    int unk_18[4];
    int wait;                           /* 0x28 */
    int unk_2C[2];
    int look[8];                        /* 0x34 */
    int second;                         /* 0x54 */
} Source;
typedef struct { float x0, z0, x1, z1; float unk_10[6]; } Edge;
typedef struct {
    int unk_00[8];
    float width, height, sx, sy, sz;    /* 0x20 */
    char mode, reload_view, on_ground, turn;    /* 0x34 */
    short wide_uvs, frame;
    int *look;                          /* 0x3C */
    int points;                         /* 0x40 */
    int ta0, ta1, ta2, ta3, color, over;    /* 0x44 */
    int unk_5C[2];
    float dx, dy, dz;                   /* 0x64 */
    int unk_70;
    float rate, time, swing;            /* 0x74 */
    float red, green, blue;             /* 0x80 */
} Leaf;
typedef struct {
    float rot_x, rot_y, rot_z;
    short kind; char rotation_mode, fade_ease;
    char point_count, own_uvs, own_points, shadow_alpha;
    int *look;                          /* 0x14 */
    int color;                          /* 0x18 */
    int unk_1C[5];
    Vec4 corner[4];                     /* 0x30 */
    int second;                         /* 0x70 */
    int unk_74;
    Vec4 speed;                         /* 0x78 */
    int unk_88[2];
    float rate;                         /* 0x90 */
} Sheet;
extern Source *g_task_current_work;
extern Vec3 g_wind_vector;
extern Vec4 g_sand_quad_points[];
extern char k_task_name_sand_dust[], k_task_name_sand_wave[];
extern int g_view_matrix[];
extern unsigned char g_vec4_origin[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void sand_dust_update(void), sand_wave_update(void);
extern int ring_get_edges(void);
extern int ring_is_outside(float x, float z);
extern int syTmrGenGetCount(void), rand_lfsr(void), rand(void);
extern float rand_lfsr_unit(void);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);
extern void math_load_matrix_and_translate(int *, unsigned char *);

/* Lets leaves and sheets of paper blow in, along the edge of the ring or over it. */
void sand_spawner_update(void)
{
    Source *w = g_task_current_work;
    Edge *edge = (Edge *)ring_get_edges();
    Task *t;
    int i;
    float share, one, zero;

    if (w->wait-- <= 0) {
        one = 1.0f;
        share = 0.00003051851f;
        zero = 0.0f;
        if (rand_lfsr() & 3) {
            Leaf *p;
            t = task_create(2, 1, sand_dust_update, k_task_name_sand_dust);
            if (t) {
                w->wait = rand() & 3;
                p = (Leaf *)(t + 1);
                if (rand_lfsr_unit() < 0.7f) {
                    float x, z, k;
                    int tries = 3;
                    do {
                        x = rand_lfsr_unit() + -0.5f;
                        z = rand_lfsr_unit() + -0.5f;
                        x *= 18.6f;
                        z *= 18.6f;
                    } while (ring_is_outside(x, z) && tries-- > 0);
                    t->pos.x = x;
                    t->pos.z = z;
                    t->pos.y = rand_lfsr_unit() * 0.1f + -0.08f;
                    k = (rand() & 0x7fff) * 0.000026551101f + 0.55f;
                    p->dx = (g_wind_vector.x * 0.001f + 0.0063f) * k;
                    p->dz = (g_wind_vector.z * 0.001f + 0.0098999991f) * k;
                    p->dy = -((rand() & 0x7fff) * 3.051851e-8f);
                    p->width = ((rand_lfsr() & 127) + 150) * 0.615f;
                    p->height = ((rand_lfsr() & 127) + 150) * 0.615f;
                    p->sx = one;
                    p->sy = one;
                    p->sz = one;
                    p->rate = rand_lfsr_unit() * 0.5f + 0.5f;
                    p->swing = rand_lfsr_unit() * 0.35f + 0.23f;
                } else {
                    float s, u, v, k;
                    Edge *e;
                    i = w->first + rand_lfsr() % (w->last - w->first - 1) + 1;
                    if (i < 0) i += w->count;
                    e = edge;
                    e += i;
                    s = (rand() & 0x7fff) * share;
                    u = (rand_lfsr_unit() + -0.5f) * 0.7f;
                    v = rand_lfsr_unit() * 1.5f;
                    t->pos.x = e->x0 + s * (e->x1 - e->x0) + u;
                    t->pos.z = e->z0 + s * (e->z1 - e->z0) + v;
                    t->pos.y = rand_lfsr_unit() * 0.1f + -0.08f;
                    k = (rand() & 0x7fff) * 0.0000326548f + 0.95f;
                    p->dx = (g_wind_vector.x * 0.002f + 0.0063f) * k;
                    p->dz = (g_wind_vector.z * 0.002f + 0.0098999991f) * k;
                    p->dy = -((rand() & 0x7fff) * 3.051851e-8f);
                    p->width = ((rand_lfsr() & 255) + 160) * 0.615f;
                    p->height = ((rand_lfsr() & 255) + 160) * 0.615f;
                    p->sy = p->sx = one;
                    p->sz = 1.05f;
                    p->rate = rand_lfsr_unit() * 0.5f + 0.5f;
                    p->swing = rand_lfsr_unit() * 0.3f + 0.21f;
                }
                t->pos.w = one;
                p->mode = 2;
                p->reload_view = 0;
                p->on_ground = 1;
                p->turn = (syTmrGenGetCount() & 3) == 0;
                p->frame = 0;
                p->time = zero;
                p->look = &p->ta0;
                p->points = w->points;
                p->ta0 = 0xa0800009;
                p->ta1 = 0xcc000000;
                p->ta2 = w->skin.image->format | 0x8491a0c0;
                p->ta3 = w->skin.second;
                p->red = 135.0f;
                p->green = 119.0f;
                p->blue = 83.0f;
                p->over = 0;
            }
        } else {
            Sheet *q;
            t = task_create(4, 1, sand_wave_update, k_task_name_sand_wave);
            if (t) {
                Matrix m;
                Vec4 dir;
                Vec4 *from;
                unsigned n;
                float s, u, v, o;
                prefetch(g_sand_quad_points);
                w->wait = rand() & 3;
                q = (Sheet *)(t + 1);
                i = w->first + rand_lfsr() % (w->last - w->first - 1) + 1;
                if (i < 0) i += w->count;
                edge += i;
                s = (rand() & 0x7fff) * share;
                u = (rand_lfsr_unit() + -0.5f) * 0.7f;
                v = rand_lfsr_unit() * 7.5f;
                t->pos.x = edge->x0 + s * (edge->x1 - edge->x0) + u;
                o = edge->z0;
                t->pos.z = o + s * (edge->z1 - o) + v;
                t->pos.y = rand_lfsr_unit() * 0.1f + 0.03f;
                t->pos.w = one;
                u = (rand_lfsr_unit() * 1.64331f + -0.5724555f) * 0.0625f;
                math_mtx_rot_zyx(&m, zero, u + -0.25f, zero);
                m.m[3][0] = t->pos.x;
                m.m[3][1] = t->pos.y;
                m.m[3][2] = t->pos.z;
                ld_ext((void *)&m);
                from = g_sand_quad_points;
                for (n = 0; n < 64; from++, n += 16) ftrv((float *)from, (float *)((char *)q->corner + n));
                dir.x = rand_lfsr_unit() * 0.019f + 0.033f;
                dir.y = (rand() & 0x7fff) * 9.1555521e-8f;
                dir.z = zero;
                dir.w = zero;
                ftrv((float *)&dir, (float *)&q->speed);
                q->rot_z = q->rot_x = zero;
                q->rot_y = zero;
                q->rotation_mode = 0;
                q->kind = 2;
                q->point_count = 4;
                q->own_uvs = 1;
                q->own_points = 0;
                q->shadow_alpha = 0;
                q->look = w->look;
                q->color = 0xffa79733;
                q->second = w->second;
                q->rate = rand_lfsr_unit() * 0.125f + 0.71704f;
            }
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}
