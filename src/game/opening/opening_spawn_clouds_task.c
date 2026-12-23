/* @unit 8c0d9960-8c0d9da0 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    Vec4 v[4];
    char pad_40[0x80 - 0x40];
    float x, y, z;
    float rot_x, rot_y, rot_z;
    int tex;
} CloudWork;
typedef struct {
    char pad_00[0x40];
    CloudWork w;
} CloudTask;
extern float g_camera_pitch;
extern char g_opening_cloud_task_name[];
extern float rand_lfsr_unit(void);
extern void opening_draw_cloud_task(void);
typedef struct {
    float x, y, z;
    int unk_0C;
    float angle;
    float length;
    int color;
    int unk_1C;
    int unk_20;
    float phase;
    float speed;
    int alpha;
} SpeedLine;
typedef struct {
    unsigned char pad_00[0x38];
    int spawned;
    int frames;
    SpeedLine s[4];
} SpeedLineTask;
extern char g_opening_speed_line_task_name[];
extern int rand(void);
extern int rand_lfsr(void);
extern void demo_speed_lines_update(void);

void opening_spawn_clouds_task(void)
{
    int i;
    Task *t;
    int kind;
    int n;

    t = g_task_current;
    kind = 1;
    n = ((int) (rand_lfsr_unit() * 3.0f)) + 9;
    if (!t->frames) {
        int half;
        /* debug print, compiled out */
        if (0) debug_print_stub(0, t);
        i = 0;
        half = n / 2;
        for (; i < n; i++) {
            CloudTask *q = (CloudTask *) task_create(0, 1, opening_draw_cloud_task, g_opening_cloud_task_name);
            register CloudWork *w = &q->w;
            float s = (rand_lfsr_unit() * 4.0f) + 8.0f;
            float d = s * 2.0f;
            float nd = -d;
            w->v[0].x = nd;
            w->v[0].y = 0.0f;
            w->v[0].z = -s;
            w->v[0].w = 1.0f;
            w->v[1].x = d;
            w->v[1].y = 0.0f;
            w->v[1].z = -s;
            w->v[1].w = 1.0f;
            w->v[2].x = nd;
            w->v[2].y = 0.0f;
            w->v[2].z = s;
            w->v[2].w = 1.0f;
            w->v[3].x = d;
            w->v[3].y = 0.0f;
            w->v[3].z = s;
            w->v[3].w = 1.0f;
            if (i < half)
                w->x = (-(rand_lfsr_unit() * 20.0f)) - 15.0f;
            else
                w->x = (rand_lfsr_unit() * 20.0f) + 15.0f;
            w->z = (rand_lfsr_unit() * 20.0f) - 10.0f;
            /* debug print, compiled out */
            if (0) debug_print_stub(0, w->z, w->x, 20.0f);
            w->y = (rand_lfsr_unit() * 20.0f) + 60.0f;
            w->rot_x = -g_camera_pitch;
            w->rot_y = w->rot_z = 0.0f;
            w->tex = kind;
            kind++;
            if (kind == 6)
                kind = 1;
        }
    }
    t->frames++;
}

void opening_spawn_speed_lines_task(void)
{
    SpeedLineTask *t = (SpeedLineTask *)g_task_current;
    SpeedLineTask *q;
    SpeedLine *p, *s0;
    int i, j;
    float a;
    float s, c;

    if (t->spawned == 0) {
        for (i = 0; i < 80; i++) {
            q = (SpeedLineTask *)task_create(0, 1, demo_speed_lines_update, g_opening_speed_line_task_name);
            if (q) {
                s0 = q->s;
                p = s0;
                j = 0;
                while (j < 3) {
                    a = (float)(rand() & 0x7fff) * (1.0f / 32767.0f);
                    fsca((int)(a * 65536.0f), &s, &c);
                    p->x = c * 800.0f;
                    p->y = s * 800.0f;
                    p->z = 0.011f;
                    p->color = 0xd4d4d4;
                    p->angle = a;
                    p++;
                    j++;
                }
                p->unk_1C = 0;
                p->length = (float)rand_lfsr() / 327.68f + 100.0f;
                p->unk_20 = 0;
                p->phase = rand_lfsr_unit();
                if (i < 40)
                    p->speed = -((float)rand_lfsr() / 1092.2667f) + 30.0f;
                else
                    p->speed = -((float)rand_lfsr() / 3276.8f) + 10.0f;
                p->alpha = -(rand_lfsr_unit() * 160.0f) + 255.0f;
                q->frames = 0;
            }
        }
    }
    t->spawned++;
}
