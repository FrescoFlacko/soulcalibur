/* @unit 8c073200-8c0733a0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    short unk_00, a; char unk_04[6]; short b; char unk_0C[14]; short c; char unk_1C[6]; short d; char unk_24[10]; short alpha;
} Mesh;
typedef struct { int unk_00, unk_04; float p0, p1, p2; Mesh *src1, *dst1, *src0, *dst0; } Shimmer;
extern Shimmer *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_cos_turns(float), math_sin_turns(float);

/* Slides and dims two meshes on three waves. */
void stage_fire_cavern_light_blur_update(void)
{
    Shimmer *s = g_task_current_work;
    float a, b, c, k0, k1;
    int u, v;
    Mesh *src, *dst;
    a = s->p0;
    b = s->p1;
    a += rand_lfsr_unit() * 0.124755859375f + 0.07006836f;
    b += rand_lfsr_unit() * 0.216796875f + 0.004150391f;
    a -= math_floor(a);
    b -= math_floor(b);
    s->p0 = a;
    s->p1 = b;
    c = s->p2;
    c -= (float)(rand() & 0x7fff) * 1.617481e-06f;
    c -= math_floor(c);
    s->p2 = c;
    k0 = math_cos_turns(c) * 0.2f + 0.8f;
    k1 = math_cos_turns(k0) * 0.1f + 0.9f;
    src = s->src0;
    dst = s->dst0;
    u = (int)(math_sin_turns(a) * 35.0f);
    v = (int)(math_cos_turns(a) * 10.0f);
    dst->alpha = (int)((float)src->alpha * k1);
    dst->b = src->b + u;
    dst->c = src->c + v;
    src = s->src1;
    dst = s->dst1;
    v = (int)(math_sin_turns(b) * 70.0f);
    dst->alpha = (int)((float)src->alpha * k0);
    dst->a = src->a + v;
    dst->d = src->a + v / 16;
}
