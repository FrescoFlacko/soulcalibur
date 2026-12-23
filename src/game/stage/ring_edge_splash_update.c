/* @unit 8c088980-8c089100 -round=zero -speed */
#include "game/stage_task.h"

typedef struct { float x, y, z, w; } Vec4;
typedef struct { unsigned x, y, z, w; } Ivec4;

typedef struct {
    float m00, m01, m02, m03;
    float m10, m11, m12, m13;
    float m20, m21, m22, m23;
    float m30, m31, m32, m33;
} Mat;

typedef struct {
    float x0, z0, x1, z1;
    int pad[6];
} Wall;

typedef struct {
    int tick;
    int unk_04[5];
    int angle;
} Player;

typedef struct {
    unsigned u0, u1, u2, u3;
} UvQuad;

typedef struct {
    void *texture;
    unsigned mode;
    UvQuad *uvs;
} Skin;

typedef struct {
    int unk_00;
    float phase_a;
    float phase_b;
    int unk_0C;
    Skin skin;                      /* 0x10 */
    float drift_x;
    float drift_y;
    float drift_z;
    int unk_28;
    float frame;
    unsigned char *shape;           /* 0x30 */
    float height_slope;
    float side_spread;
    float front_spread;
} Ring;

typedef struct {
    int unk_00[8];
    float scale;                    /* 0x20 */
    int unk_24[6];
    short count;                    /* 0x3C */
    short unk_3E;
    int unk_40[3];
    Vec4 *buf0;                     /* 0x4C */
    Vec4 *buf1;                     /* 0x50 */
    Mat cam;                        /* 0x54 */
} Stage;

typedef struct {
    unsigned char b, g, r, a;
} Colour;

typedef struct {
    unsigned cmd;
    unsigned u1, u2, u3;
    unsigned uv;
    unsigned pad;
    unsigned argb;
    unsigned oargb;
} StripVertex;

extern Ring *g_task_current_work;
extern int g_task_paused;
extern StripVertex *g_task_sq_ptr;
extern Stage g_render_state;
extern char g_vec4_origin[];

extern Wall *ring_get_edges(void);
extern float rand_lfsr_unit(void);
extern float math_floor(float);
extern float math_sin_turns(float);
extern float math_cos_turns(float);
extern Player *stage_drift_get_state(void);
extern float math_sin_angle16(int);
extern void math_mtx_rot_zxy_bams(Mat *, int, int, int);
extern void render_project_points(Vec4 *, Vec4 *, int, float);
extern void math_load_matrix_and_translate(Mat *, char *);
extern int rand(void);

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

void ring_edge_splash_update(void)
{
    Ring *work = g_task_current_work;
    Mat m;
    Mat *mp = &m;
    Wall *wall = ring_get_edges();
    Stage *stage = &g_render_state;
    int count = stage->count;
    Vec4 *dst = stage->buf1;
    Player *player;
    Vec4 *src, *dst0, *dst1;
    Colour *cols;
    unsigned char *shape;
    float sin_a, cos_a;
    float t, phase, wave, dphase;
    float dx, dy, dz;
    int i, j, nverts;

    t = work->phase_a;
    if (!g_task_paused) {
        t += rand_lfsr_unit() * 0.0233f;
        t -= math_floor(t);
        work->phase_a = t;
    }

    for (i = 0; i < count; i++, wall++) {
        dst->x = wall->x0;
        dst->z = wall->z0;
        dst->y = -1.0f;
        dst->w = 1.03f;
        dst++;
        dst->x = wall->x1;
        dst->z = wall->z1;
        dst->y = -1.0f;
        dst->w = 1.03f;
        dst++;
    }

    player = stage_drift_get_state();
    fsca(0x8000 - player->angle, &sin_a, &cos_a);
    work->drift_x = sin_a * 0.1f;
    work->drift_y = 0.05f;
    work->drift_z = sin_a * 0.1f;

    src = stage->buf1;
    dst0 = stage->buf0;
    dst1 = dst0 + 100;
    cols = (Colour *)(dst1 + 100);

    {
        int rx = (int)(math_sin_angle16((unsigned short)player->tick * 241) * 384.0f);
        int rz = (int)(math_sin_angle16((unsigned short)player->tick * 137) * 512.0f);
        math_mtx_rot_zxy_bams(mp, rx, 0, rz);
    }
    mp->m30 = 0.0f;
    mp->m31 = 0.0f;
    mp->m32 = 0.0f;
    ld_ext((float (*)[4])mp);

    phase = work->phase_b;
    if (!g_task_paused) {
        phase += RANDOM(0.0213f);
        phase -= math_floor(phase);
        work->phase_b = phase;
        work->frame += 0.5f + RANDOM(0.18f);
        if ((int)work->frame >= 16) {
            work->frame -= 16.0f;
        }
    }

    nverts = 0;
    for (i = 0, shape = work->shape; i < count; i++, src += 2, shape = shape + 1) {
        Vec4 v1, v0;
        Vec4 *vp1 = &v1;
        Vec4 *vp0 = &v0;
        int n = *shape;
        float fn = (float)n;
        dx = (src[1].x - src[0].x) / fn;
        dy = (src[1].y - src[0].y) / fn;
        dz = (src[1].z - src[0].z) / fn;
        *vp1 = src[0];
        *vp0 = src[0];
        wave = phase;
        dphase = fn * 0.75f;
        for (j = n; j >= 0; j--) {
            float y0, h, s, a;
            h = 0.23f + _builtin_fabsf(math_sin_turns(wave)) * 0.34f;
            if (vp0->z > 0.0f) {
                float z = vp0->z;
                h -= z * work->height_slope;
                s = (z * work->front_spread + (8.0f - _builtin_fabsf(vp0->x)) * 0.04f) + 1.025f;
            } else {
                h += vp0->z * 0.023f;
                h += 0.17320508f;
                h *= 1.2f - math_cos_turns(vp0->x / 7.65f) * 0.5f;
                h += _builtin_fabsf(vp0->x) * 0.017f;
                s = (vp0->z * 0.003f + _builtin_fabsf(vp0->x) * work->side_spread) + 1.045f;
            }
            y0 = vp0->y;
            vp0->y += -(h * 0.17320508f);
            ftrv((float *)vp0, (float *)dst0);
            vp0->x += dx;
            vp0->y = y0 + dy;
            vp0->z += dz;
            *(unsigned *)cols = 0x00ffffff;
            a = h * 700.0f;
            if (a < 0.0f) a = 0.0f;
            if (a > 255.0f) a = 255.0f;
            cols->a = (unsigned char)a;
            vp1->x *= s;
            vp1->z *= s;
            vp1->y = h + y0;
            ftrv((float *)vp1, (float *)dst1);
            vp1->x = vp0->x;
            vp1->z = vp0->z;
            dst0++;
            dst1++;
            cols++;
            wave -= dphase;
            nverts++;
        }
        phase += 0.75f;
    }
    /* SHC regalloc barrier */
    if (0U) { work->phase_a = 1.03f; work->phase_a = 1.03f; work->phase_a = 1.03f; work->phase_a = 0.17320508f; work->phase_a = 0.17320508f; work->phase_a = 255.0f; }

    {
        Vec4 *p0 = stage->buf0;
        Vec4 *p1 = p0 + 100;
        unsigned *cp = (unsigned *)(p1 + 100);
        StripVertex *ta;
        UvQuad *uv;
        unsigned char *sp;
        int frame, rem, idx;

        *mp = stage->cam;
        mp->m30 = stage->cam.m30;
        mp->m31 = stage->cam.m31;
        mp->m32 = stage->cam.m32;
        ld_ext((float (*)[4])mp);

        render_project_points(p0, p0, nverts, stage->scale * 1.03f);
        render_project_points(p1, p1, nverts, stage->scale * 1.03f);

        frame = (int)work->frame;
        ta = g_task_sq_ptr;
        ta->cmd = 0x8088000b;
        ta->u1 = 0xcac00000;
        ta->u2 = 0x8411a0ed;
        ta->u3 = work->skin.mode;
        prefetch(ta);
        ta++;

        {
            Ivec4 *q1 = (Ivec4 *)p1;
            Ivec4 *q0 = (Ivec4 *)p0;
            ta[0].cmd = 0xe0000000;
            ta[0].oargb = ta[1].oargb = 0;
            uv = work->skin.uvs + frame;
            idx = 0;
            sp = work->shape;
            rem = *sp++;
            while (idx < nverts - 1) {
                int step;
                ta->u1 = q1->x;
                ta->u2 = q1->y;
                ta->u3 = q1->z;
                ta->uv = uv->u3;
                ta->argb = *cp++;
                prefetch(ta);
                q1++;
                ta++;

                ta->cmd = 0xe0000000;
                ta->u1 = q1->x;
                ta->u2 = q1->y;
                ta->u3 = q1->z;
                ta->uv = uv->u1;
                ta->argb = *cp;
                prefetch(ta);
                ta++;

                ta->u1 = q0->x;
                ta->u2 = q0->y;
                ta->u3 = q0->z;
                ta->uv = uv->u2;
                ta->argb = 0xff40586f;
                prefetch(ta);
                ta++;
                q0++;

                ta->cmd = 0xf0000000;
                ta->u1 = q0->x;
                ta->u2 = q0->y;
                ta->u3 = q0->z;
                ta->uv = uv->u0;
                ta->argb = 0xff40586f;
                prefetch(ta);
                ta++;

                step = (idx & 1) + 3;
                frame -= step;
                if (frame < 0) {
                    frame += 16;
                    uv = work->skin.uvs + frame;
                } else {
                    uv -= step;
                }
                rem -= 1;
                if (rem <= 0) {
                    q1++;
                    q0++;
                    rem = *sp++;
                    cp = cp + 1;
                    idx++;
                }
                idx++;
            }
        }
        g_task_sq_ptr = ta;
        math_load_matrix_and_translate(&stage->cam, g_vec4_origin);
    }
}
