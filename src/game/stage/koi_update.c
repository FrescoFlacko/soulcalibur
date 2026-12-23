/* @unit 8c078580-8c079100 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { unsigned char b, g, r, a; } Color;

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;
    char unk_30[16];
} Task;

typedef struct {
    char unk_00[32];
    float sx, sy;
    float stretch_x, stretch_y, depth_scale;
    char ta_list, reload_view, on_ground, mirror;
    short wide_uvs, frame;
    char *ta;
    int points;
    float time, rate;
} Splash;

typedef struct {
    char unk_00[16];
    float rx, ry, rz;
    int unk_1C;
    int point_count;
    Vec4 *verts;
    int unk_28[4];
    int scroll_v;
    float depth_scale;
    Vec3 scale;
    Color color;
    Vec3 home;
    float dist;
    int turn_mode;
    float wag_phase;
    float radius;
    float turn_lock;
    float timer;
    float target_ry;
    float bob_phase;
    float state;
    Vec3 vel;
    int shared;
    char unk_90[32];
    Color color0;
} Fish;

typedef struct {
    float m[4][4];
} Matrix;

typedef struct {
    char unk_000[0x10c];
    float x;
    char unk_110[0x1c];
    float z;
} Cam;

extern Task *g_task_current;
extern Fish *g_task_current_work;
extern char k_task_name_koi_splash[];
extern char g_koi_splash_ta_params[];
extern Matrix g_view_matrix;
extern Cam g_camera_state;

extern void task_destroy(Task *, int);
extern int rand(void);
extern int rand_lfsr(void);
extern int syTmrGenGetCount(void);
extern float rand_lfsr_unit(void);
extern float math_floor(float);
extern float math_sin_turns(float);
extern float math_cos_turns(float);
extern int ring_is_outside(float, float);
extern float math_hypot_2d(float, float);
extern float math_atan2_turns(float, float);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);
extern void math_mtx_mul(Matrix *, Matrix *, Matrix *);
extern void render_project_points(Vec4 *, Vec4 *, int, float);
extern Task *task_create(int, int, void (*)(void), char *);

void koi_splash_update(void)
{
    Task *t = g_task_current;
    Splash *s = (Splash *)g_task_current_work;
    float time;
    int frame;

    time = s->time;
    time += s->rate;
    s->time = time;
    frame = (int)time;
    if (frame >= 32) {
        task_destroy(t, 0);
        return;
    }
    s->frame = frame;
}

void koi_update(void)
{
    Matrix m;
    Vec4 pts[3];
    float wag_step;
    int outside;
    float target;
    float tmp_phase;
    float dx;
    float dz;
    Task *t = g_task_current;
    Fish *f = g_task_current_work;

    wag_step = 1.0f / 111.0f;

    switch ((int)f->state) {
    case 0:
        f->state += (float)(rand() & 0x7fff) * (0.02f / 32767.0f);
        tmp_phase = f->bob_phase;
        tmp_phase += (float)(rand() & 0x7fff) * (0.005f / 32767.0f);
        f->bob_phase = tmp_phase - math_floor(tmp_phase);
        t->pos.y += math_sin_turns(tmp_phase) * 0.001f;
    move:
        if (!ring_is_outside(t->pos.x, t->pos.z)) {
            t->pos.x = f->home.x + rand_lfsr_unit() * 2.0f - 1.0f;
            t->pos.z = f->home.z + (float)(rand() & 0x7fff) * (2.0f / 32767.0f) - 1.0f;
            t->pos.y = -3.0f;
            f->state = 1.5f;
        }
        dx = t->pos.x + f->vel.x * 15.0f;
        dz = t->pos.z + f->vel.z * 15.0f;
        outside = !ring_is_outside(dx, dz);
        dx = t->pos.x - f->home.x;
        dz = t->pos.z - f->home.z;
        {
            float d = math_hypot_2d(dx, dz);
            f->dist = d;
            if ((outside || d > f->radius) && f->turn_lock == 0.0f) {
                float a;
                t->wait = 10;
                f->turn_mode = 1;
                if (f->timer < 30.0f)
                    f->timer += 5.0f;
                dx += rand_lfsr_unit() * 2.0f - 1.0f;
                dz += (float)(rand() & 0x7fff) * (2.0f / 32767.0f) - 1.0f;
                if (dz == 0.0f) dz = 0.001f;
                if (dx == 0.0f) dx = 0.001f;
                a = math_atan2_turns(dx, dz);
                a -= math_floor(a);
                a -= 0.5f;
                f->target_ry = a;
                f->turn_lock = rand_lfsr_unit() * 3.0f + 3.0f;
            } else {
                if (f->turn_lock > 0.0f)
                    f->turn_lock -= (float)(rand() & 0x7fff) * (0.2f / 32767.0f) + 0.9f;
                else
                    f->turn_lock = 0.0f;
            }
        }
        if (f->timer > 0.0f) {
            float ry;
            float step;
            target = f->target_ry;
            ry = f->ry;
            if (f->turn_mode) {
                step = rand_lfsr_unit() * (13.0f / 4096.0f) + (15.0f / 4096.0f);
                wag_step = 1.2f / (111.0f - (step + -15.0f) * 5.0f);
            } else {
                step = (float)(rand() & 0x7fff) * (13.0f / 4096.0f / 32767.0f) + (10.0f / 4096.0f);
            }
            if (ry > target) ry -= step;
            else ry += step;
            if (fabsf(ry) >= 1.0f)
                ry = (ry - math_floor(ry)) - 0.5f;
            f->ry = ry;
            f->timer -= rand_lfsr_unit() * 0.4f + 0.7f;
            if (f->timer <= 0.0f) {
                int r;
                for (;;) { break; }
                r = rand_lfsr() ^ (syTmrGenGetCount() & 0x7fff);
                if (f->turn_lock == 0.0f) {
                    f->turn_mode = ((r & 15) < 2);
                    f->timer = (float)(((rand_lfsr() & 63) + 12) >> f->turn_mode);
                    f->target_ry = ry + rand_lfsr_unit() * 0.5f - 0.25f;
                } else {
                    f->timer = (float)(rand() & 0x7fff) * (5.0f / 32767.0f) + 2.0f;
                }
            }
        }
        {
            float c, spd;
            fsca((int)(f->ry * 65535.0f), &dx, &dz);
            dx = 0.45f * dx + f->vel.x * 0.55f;
            dz = 0.45f * dz + f->vel.z * 0.55f;
            c = math_cos_turns(f->rx);
            dx *= c;
            dz *= c;
            if ((int)f->state != 3) {
                spd = (f->turn_mode ? (f->timer * 0.025f + 0.89f) : (rand_lfsr_unit() * 0.2f + 0.85f)) * (1.0f / 23.0f);
            } else {
                spd = (f->turn_mode ? (f->timer * 0.025f + 0.89f) : (rand_lfsr_unit() * 0.2f + 0.85f)) * (1.0f / 13.0f);
            }
            t->pos.x += dx * spd;
            t->pos.z += dz * spd;
        }
        break;

    case 1:
        if (t->pos.y < -1.3f) {
            t->pos.y += (float)(rand() & 0x7fff) * (0.01f / 32767.0f);
            f->state += (float)(rand() & 0x7fff) * (0.05f / 32767.0f) - 0.0253f;
            if (f->state > 2.0f)
                f->state = 1.99f;
            if ((rand_lfsr() & 0xff) == 99)
                f->state *= 0.8f;
            f->vel.y = 0.0f;
            goto move;
        } else {
            f->vel.y += rand_lfsr_unit() * 0.005f + 0.003f;
            t->pos.y += f->vel.y;
            f->rx -= rand_lfsr_unit() * 0.025f - 0.005f;
            if (f->rx < -0.24f)
                f->rx = -0.24f;
            if (t->pos.y > -0.78f)
                f->state = 2.0f;
            wag_step = 1.0f / 24.0f;
            goto move;
        }

    case 2:
        {
            Task *nt;
            Splash *sp;
            if (f->state == 2.0f) {
                math_mtx_rot_zyx(&m, f->rx, f->ry, f->rz);
                m.m[3][0] = t->pos.x;
                m.m[3][1] = t->pos.y;
                m.m[3][2] = t->pos.z;
                math_mtx_mul(&m, &g_view_matrix, &m);
                ld_ext(m.m);
                render_project_points(&f->verts[1], pts, 3, 1.0f);
                nt = task_create(1, 1, koi_splash_update, k_task_name_koi_splash);
                if (nt) {
                    sp = (Splash *)(nt + 1);
                    t->id = 0;
                    nt->pos.x = t->pos.x;
                    nt->pos.y = t->pos.y;
                    nt->pos.z = t->pos.z;
                    nt->pos.w = t->pos.w;
                    sp->mirror = (pts[0].x < pts[2].x);
                    sp->ta_list = 2;
                    sp->time = 0.0f;
                    sp->rate = 0.6f;
                    sp->sx = 461.24994f;
                    sp->sy = 0.74999997f;
                    sp->stretch_x = 1.0f;
                    sp->stretch_y = 1.0f;
                    sp->depth_scale = f->depth_scale * 1.03f;
                    sp->on_ground = 1;
                    sp->reload_view = 1;
                    sp->frame = 0;
                    sp->ta = g_koi_splash_ta_params;
                    sp->points = f->shared;
                }
                f->state += 0.5f;
                f->rx = 0.24f;
                t->pos.y = -1.0f;
                f->vel.y = -0.031f;
            }
            nt = t->next;
            sp = (Splash *)(nt + 1);
            if (sp->time > 24.0f) {
                Cam *cam = &g_camera_state;
                float k = 0.22f;
                float vx = cam->x * k;
                if (!sp->mirror) {
                    t->pos.x -= vx;
                    t->pos.z -= cam->z * k;
                } else {
                    t->pos.x += vx;
                    t->pos.z += cam->z * k;
                }
                f->state = 3.0f;
                t->id = 5;
            }
        }
        break;

    case 3:
        t->pos.y += f->vel.y;
        f->vel.y *= 0.993f - rand_lfsr_unit() * 0.005f;
        if (f->vel.y >= -0.004f)
            f->vel.y = -0.004f;
        wag_step = 1.0f / 24.0f;
        f->rx -= (float)(rand() & 0x7fff) * (0.01f / 32767.0f) - 0.0023f;
        if (f->rx < 0.0f) {
            f->rx = -0.000001f;
            if (t->pos.y < -2.0f && (rand() & 127))
                f->state = 0.0f;
        }
        goto move;

    default:
        f->state = 0.0f;
        break;
    }

    {
        float wag;
        float s, d, a, dim;
        Vec4 *v;
        wag = f->wag_phase;
        wag += wag_step;
        wag -= math_floor(wag);
        f->wag_phase = wag;
        s = math_sin_turns(wag) * 0.15f;
        v = f->verts;
        v[1].x = s;
        v[3].x = -(s * 0.25f);
        d = s * 0.35f;
        v[6].x = s + d;
        v[7].x = s - d;
        a = t->pos.y * (300.0f / 3.5f) + 300.0f;
        if (a < 0.0f) a = 0.0f;
        if (a > 300.0f) a = 300.0f;
        f->color.a = (int)a;
        dim = (-t->pos.y + 0.6f) * 0.25f;
        if (dim > 1.0f) dim = 1.0f;
        dim = 1.0f - dim;
        f->color.r = (int)((float)f->color0.r * dim);
        f->color.g = (int)((float)f->color0.g * dim);
        f->color.b = (int)((float)f->color0.b * dim);
    }
}
