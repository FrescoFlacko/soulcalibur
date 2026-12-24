/* @unit 8c086de0-8c087440 -round=zero -speed */
/* Moves and draws a star field. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;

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
extern void debug_print_stub(float);
extern void debug_log_stub(int);
extern float math_sin_turns(float angle);
extern void math_mtx_rot_zyx(Mat *m, float x, float y, float z);
extern void math_mtx_mul(Mat *out, Mat *a, Mat *b);

/* Stars are placed this far away. */
#define STAR_IS_RED 0x4000
#define STAR_MAGNITUDE_BITS 0xfff
#define MAGNITUDE_SCALE 0.01f
#define MAGNITUDE_DARKENING 28.4f
#define STAR_COLOR 0xe8e8ff
#define RED_STAR_COLOR 0xff1010
#define STAR_WIDTH 0.98f
#define STAR_HEIGHT 1.45f
#define RED_STAR_WIDTH 1.33f
#define RED_STAR_HEIGHT 2.15f
#define STAR_DEPTH 0.005f
#define STAR_CORE 0.06f

#define SQ_AREA 0xe0000000

#define ALPHA_OFFSET 255.0f
#define PVR_TSP_WORD 0x84902040

/* Moves and draws the stars. The catalogue gives each star's place on the sky and its brightness; the sky turns
 * slowly, the stars above the horizon are projected to the screen, and each one becomes a small quad whose brightness
 * flickers. Stars marked with 0x4000 are red and a little larger. */
void starfield_update(void)
{
    Task *task;
    Star *star;
    Stage *stage;
    Mat view_mtx;
    Vec4 *world, *viewed, *dst;
    Vec4 **vis, **vp;
    int count, nvis, red;
    unsigned int rot;
    float angle;
    Vec4 pad_v;
    float cos_el, sin_az, cos_az, sin_el;
    float min_y, max_y, invz, sx, sy, mag, rnd, alpha;
    unsigned *list;
    Effect *work;
    Header *header;
    Quad *quad;

    /* The turn of the sky. */
    task = g_task_current;
    work = g_task_current_work;
    star = work->stars;
    angle = -work->f08 + work->f0c + work->f10 + 0.5f;
    math_mtx_rot_zyx(&view_mtx, -work->f04 + work->f18 + 0.25f, work->f1c, 0.0f);
    view_mtx.m30 = 0.0f;
    view_mtx.m31 = 0.0f;
    view_mtx.m32 = 0.0f;
    ld_ext((float(*)[4]) & view_mtx);

    /* Place each star far away on the sky and keep those above the lower limit. */
    stage = &g_render_state;
    world = stage->buf0;
    viewed = stage->buf1;
    count = 0;
    rot = (unsigned int)(angle * SC_ANGLE_UNITS);
    min_y = work->f20;
    while (star->mag > 0) {
        int az = (unsigned short)(star->ra + rot);
        int el = star->dec;
        if (el > (int)((work->f04 - 0.25f) * SC_ANGLE_UNITS)) {
            fsca(az, &sin_az, &cos_az);
            fsca(el, &sin_el, &cos_el);
            cos_az *= cos_el;
            sin_az *= cos_el;
            cos_az *= 1000000.0f;
            sin_el *= 1000000.0f;
            sin_az *= 1000000.0f;
            world->x = cos_az;
            world->y = sin_el;
            world->z = sin_az;
            world->w = 1.0f;
            ftrv((float *)world, (float *)viewed);
            if (viewed->y > min_y) {
                *(int *)&viewed->w = star->mag;
                world++;
                count++;
                viewed++;
            }
        }
        star++;
    }

    /* To the screen; keep those that land on it. */
    math_mtx_mul(&view_mtx, &stage->cam, &view_mtx);
    ld_ext((float(*)[4]) & view_mtx);
    {
        int n;
        world = stage->buf0;
        dst = (Vec4 *)((char *)world + 0x2000);
        viewed = stage->buf1;
        vis = (Vec4 **)((char *)viewed + 0x2000);
        n = count;
        nvis = 0;
        while (n-- > 0) {
            float z;
            ftrv((float *)world, (float *)dst);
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
                        *vis++ = viewed;
                        nvis++;
                    }
                }
            }
            viewed = viewed + 1;
            world++;
        }
        if (0U)
            *(int *)&view_mtx.m01 = n; /* SHC regalloc barrier */
    }

    /* One header and one quad per star, written straight to the graphics chip. */
    dst = (Vec4 *)((char *)stage->buf0 + 0x2000);
    list = stage->ta_list + 2;
    *(unsigned *)0xff000038 = *(unsigned *)0xff00003c = *list >> 24;
    header = (Header *)((*list & SC_SQ_ADDRESS_MASK) | SQ_AREA);
    max_y = work->f20 + work->f24;
    {
        Vec4 *buf1 = stage->buf1;
        vp = (Vec4 **)((char *)buf1 + 0x2000);
    }
    /* SHC regalloc barrier */
    if (0) {
        view_mtx.m00 = 320.0f;
        *(int *)&view_mtx.m02 = 0x2000;
        *(int *)&view_mtx.m02 = 0x2000;
        debug_print_stub(0.0f);
        debug_log_stub(nvis);
        debug_log_stub(0xfff);
        debug_log_stub(0xfff);
        debug_log_stub(SC_PVR_ISP_NEAREST);
        debug_log_stub((int)dst);
        debug_log_stub(12346);
        debug_log_stub(12346);
        debug_log_stub(12346);
        debug_log_stub(12346);
    } /* SHC regalloc barrier */
    while (nvis-- > 0) {
        Vec4 *star_v = *vp++;
        int mval = *(int *)&star_v->w;
        float x, y;
        y = dst->y;
        if ((short)mval & STAR_IS_RED) {
            mval &= STAR_MAGNITUDE_BITS;
            red = 1;
        } else {
            red = 0;
        }
        mag = 0.5f + (short)mval * MAGNITUDE_SCALE;
        if (mag < 0.0f)
            mag = 0.0f;
        rnd = (rand() & SC_RAND_MAX) * (2.0f / SC_RAND_MAX_F);
        if (rnd > 1.0f)
            rnd = 1.0f;
        alpha = (ALPHA_OFFSET - mag * MAGNITUDE_DARKENING) * rnd;
        if (star_v->y < max_y) {
            alpha *= (star_v->y - work->f20) / work->f24;
        }
        {
            unsigned int a = (unsigned int)alpha;
            a <<= 24;
            header->col = a | (!red ? STAR_COLOR : RED_STAR_COLOR);
            header->pad[0] = 0;
            header->cmd = 0xa0800001;
            header->isp = SC_PVR_ISP_NEAREST;
            header->tsp = PVR_TSP_WORD;
            header->tex = 0;
            prefetch(header);
        }
        header++;
        quad = (Quad *)header;
        {
            float yp, xm, ym, xp;
            yp = y + STAR_CORE;
            x = dst->x;
            quad->cmd = 0xf0000000;
            ym = y + -0.06f;
            xm = x + -0.06f;
            xp = x + STAR_CORE;
            if (!red) {
                quad->x0 = x + -0.98f;
                quad->x2 = x + STAR_WIDTH;
                quad->x1 = xm;
                quad->x1 = xm;
                quad->y0 = yp;
                quad->y1 = y + -1.45f;
                quad->z0 = quad->z1 = quad->z2 = STAR_DEPTH;
                prefetch(quad);
                quad->y2 = ym;
                quad->y2 = ym;
                quad->x3 = xp;
                quad->x3 = xp;
                quad->y3 = y + STAR_HEIGHT;
            } else {
                quad->x0 = x + -1.33f;
                quad->x2 = x + RED_STAR_WIDTH;
                quad->x1 = xm;
                quad->y0 = yp;
                quad->y1 = y + -2.15f;
                quad->z0 = quad->z1 = quad->z2 = STAR_DEPTH;
                prefetch(quad);
                quad->y2 = ym;
                quad->x3 = xp;
                quad->y3 = y + RED_STAR_HEIGHT;
            }
        }
        prefetch((unsigned *)quad + 8);
        quad++;
        header = (Header *)quad;
        dst = dst + 1;
    }
    {
        register unsigned rest = SC_SQ_KEEP_MASK;
        *list = (*list & rest) | ((unsigned)header & SC_SQ_ADDRESS_MASK);
    }
    /* Turn the sky, faster at the start. */
    if (!g_system_paused) {
        register float t = (float)task->wait;
        if (t > 0.0f) {
            work->f10 +=
                work->f14 + (math_sin_turns(0.5f + t * 0.00138888885f) + 1.0f) * 0.00034722219f;
        } else {
            work->f10 += work->f14;
        }
    }
    if (0) {
        float _f0 = *(float *)2348810240;
        debug_print_stub(_f0);
    } /* SHC regalloc barrier */
}
