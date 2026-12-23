/* @unit 8c086de0-8c087440 -round=zero -speed */
#include "game/stage_task.h"

typedef struct { float x, y, z, w; } Vec4;

typedef struct {
    float m00, m01, m02, m03;
    float m10, m11, m12, m13;
    float m20, m21, m22, m23;
    float m30, m31, m32, m33;
} Mat;

typedef struct {
    short mag;
    short ra;
    short dec;
} Star;

typedef struct {
    Star *stars;
    float f04, f08, f0c, f10, f14, f18, f1c, f20, f24;
} Effect;

typedef struct {
    char unk_00[0x4c];
    Vec4 *buf0;
    Vec4 *buf1;
    Mat cam;
    char unk_94[0x6f4 - 0x94];
    unsigned *ta_list;
} Stage;

typedef struct {
    int cmd, isp, tsp, tex, col, pad[3];
} Header;

typedef struct {
    unsigned cmd;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    unsigned pad[4];
} Quad;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern Stage g_render_state;
extern int g_system_paused;

extern int rand(void);
extern void debug_print_stub(float); extern void debug_log_stub(int);
extern float math_sin_turns(float angle);
extern void math_mtx_rot_zyx(Mat *m, float x, float y, float z);
extern void math_mtx_mul(Mat *out, Mat *a, Mat *b);

void starfield_update(void)
{
    Task *task;
    Star *s;
    Stage *stage;
    Mat m;
    Vec4 *p0, *p1, *dst;
    Vec4 **vis, **vp;
    int count, nvis, red;
    unsigned int rot;
    float angle;
    Vec4 pad_v;
    float cos_el, sin_az, cos_az, sin_el;
    float min_y, max_y, invz, sx, sy, mag, rnd, alpha;
    unsigned *list;
    Effect *work;
    Header *h;
    Quad *q;

    task = g_task_current;
    work = g_task_current_work;
    s = work->stars;
    angle = -work->f08 + work->f0c + work->f10 + 0.5f;
    math_mtx_rot_zyx(&m, -work->f04 + work->f18 + 0.25f, work->f1c, 0.0f);
    m.m30 = 0.0f;
    m.m31 = 0.0f;
    m.m32 = 0.0f;
    ld_ext((float (*)[4])&m);

    stage = &g_render_state;
    p0 = stage->buf0;
    p1 = stage->buf1;
    count = 0;
    rot = (unsigned int)(angle * 65536.0f);
    min_y = work->f20;
    while (s->mag > 0) {
        int az = (unsigned short)(s->ra + rot);
        int el = s->dec;
        if (el > (int)((work->f04 - 0.25f) * 65536.0f)) {
            fsca(az, &sin_az, &cos_az);
            fsca(el, &sin_el, &cos_el);
            cos_az *= cos_el;
            sin_az *= cos_el;
            cos_az *= 1000000.0f;
            sin_el *= 1000000.0f;
            sin_az *= 1000000.0f;
            p0->x = cos_az;
            p0->y = sin_el;
            p0->z = sin_az;
            p0->w = 1.0f;
            ftrv((float *)p0, (float *)p1);
            if (p1->y > min_y) {
                *(int *)&p1->w = s->mag;
                p0++;
                count++;
                p1++;
            }
        }
        s++;
    }

    math_mtx_mul(&m, &stage->cam, &m);
    ld_ext((float (*)[4])&m);
    {
        int n;
        p0 = stage->buf0;
        dst = (Vec4 *)((char *)p0 + 0x2000);
        p1 = stage->buf1;
        vis = (Vec4 **)((char *)p1 + 0x2000);
        n = count;
        nvis = 0;
        while (n-- > 0) {
            float z;
            ftrv((float *)p0, (float *)dst);
            z = dst->z;
            if (z > 0.0f) {
                invz = 1.0f / z;
                sy = 240.0f + dst->y * invz;
                if (sy > 0.0f && sy < 480.0f) {
                    sx = 320.0f + dst->x * invz;
                    if (sx > 0.0f && sx < 640.0f) {
                        dst->y = sy;
                        dst->x = sx;
                        dst++;
                        *vis++ = p1;
                        nvis++;
                    }
                }
            }
            p1 = p1 + 1;
            p0++;
        }
        if (0U) *(int *)&m.m01 = n; /* SHC regalloc barrier */
    }

    dst = (Vec4 *)((char *)stage->buf0 + 0x2000);
    list = stage->ta_list + 2;
    *(unsigned *)0xff000038 = *(unsigned *)0xff00003c = *list >> 24;
    h = (Header *)((*list & 0x3ffffff) | 0xe0000000);
    max_y = work->f20 + work->f24;
    {
        Vec4 *buf1 = stage->buf1;
        vp = (Vec4 **)((char *)buf1 + 0x2000);
    }
    /* SHC regalloc barrier */
    if (0) { m.m00 = 320.0f; *(int *)&m.m02 = 0x2000; *(int *)&m.m02 = 0x2000; debug_print_stub(0.0f); debug_log_stub(nvis); debug_log_stub(0xfff); debug_log_stub(0xfff); debug_log_stub(0xc8000000); debug_log_stub((int)dst); debug_log_stub(12346); debug_log_stub(12346); debug_log_stub(12346); debug_log_stub(12346); }
    while (nvis-- > 0) {
        Vec4 *star_v = *vp++;
        int mval = *(int *)&star_v->w;
        float x, y;
        y = dst->y;
        if ((short)mval & 0x4000) {
            mval &= 0xfff;
            red = 1;
        } else {
            red = 0;
        }
        mag = 0.5f + (short)mval * 0.01f;
        if (mag < 0.0f) mag = 0.0f;
        rnd = (rand() & 0x7fff) * (2.0f / 32767.0f);
        if (rnd > 1.0f) rnd = 1.0f;
        alpha = (255.0f - mag * 28.4f) * rnd;
        if (star_v->y < max_y) {
            alpha *= (star_v->y - work->f20) / work->f24;
        }
        {
            unsigned int a = (unsigned int)alpha;
            a <<= 24;
            h->col = a | (!red ? 0xe8e8ff : 0xff1010);
            h->pad[0] = 0;
            h->cmd = 0xa0800001;
            h->isp = 0xc8000000;
            h->tsp = 0x84902040;
            h->tex = 0;
            prefetch(h);
        }
        h++; q = (Quad *)h;
        {
            float yp, xm, ym, xp;
            yp = y + 0.06f;
            x = dst->x;
            q->cmd = 0xf0000000;
            ym = y + -0.06f;
            xm = x + -0.06f;
            xp = x + 0.06f;
            if (!red) {
                q->x0 = x + -0.98f;
                q->x2 = x + 0.98f;
                q->x1 = xm; q->x1 = xm;
                q->y0 = yp;
                q->y1 = y + -1.45f;
                q->z0 = q->z1 = q->z2 = 0.005f;
                prefetch(q);
                q->y2 = ym; q->y2 = ym;
                q->x3 = xp; q->x3 = xp;
                q->y3 = y + 1.45f;
            } else {
                q->x0 = x + -1.33f;
                q->x2 = x + 1.33f;
                q->x1 = xm;
                q->y0 = yp;
                q->y1 = y + -2.15f;
                q->z0 = q->z1 = q->z2 = 0.005f;
                prefetch(q);
                q->y2 = ym;
                q->x3 = xp;
                q->y3 = y + 2.15f;
            }
        }
        prefetch((unsigned *)q + 8);
        q++;
        h = (Header *)q;
        dst = dst + 1;
    }
    {
        register unsigned rest = 0xfc000000;
        *list = (*list & rest) | ((unsigned)h & 0x3ffffff);
    }
    if (!g_system_paused) {
        register float t = (float)task->wait;
        if (t > 0.0f) {
            work->f10 += work->f14 + (math_sin_turns(0.5f + t * 0.00138888885f) + 1.0f) * 0.00034722219f;
        } else {
            work->f10 += work->f14;
        }
    }
    if (0) { float _f0 = *(float*)2348810240; debug_print_stub(_f0); } /* SHC regalloc barrier */
}
