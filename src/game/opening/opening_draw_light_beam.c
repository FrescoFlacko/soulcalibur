/* @unit 8c0fb800-8c0fb9e0 -round=zero -speed */
#include "game/raw_access.h"

#define sqrtf(x) _builtin_sqrtf(x)

typedef union {
    unsigned int w;
    unsigned char b[4];
} Color;

typedef struct {
    float x, y, z;
    int unk_0C;
    int unk_10;
    float dx, dy;
    float w;
    int start;
} Beam;

typedef struct {
    char unk_000[0x290];
    int time;
    char unk_294[0x3B4 - 0x294];
    int tex;
} BeamWork;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char unk_0C[0x1C - 0x0C];
    unsigned int addr;
    char unk_20[0x40 - 0x20];
} TexEntry;

extern TexEntry g_texture_table[];
extern float math_sin_turns(float a);
extern void render_submit_texture_strip(Vec4 *v, Vec4 *uv, unsigned int *c, int n, int kind, unsigned int a, unsigned int b, unsigned int tsp, unsigned int tcw);

void opening_draw_light_beam(Beam *p, BeamWork *g)
{
    Vec4 v[4];
    Vec4 uv[4];
    unsigned int c[4];
    Color col;
    unsigned int tsp, tcw;
    TexEntry *t;
    float inv = 1.0f / sqrtf(p->dx * p->dx + p->dy * p->dy);
    float nx = -(p->dy * inv * p->w);
    float ny = p->dx * inv * p->w;

    v[0].z = v[1].z = v[2].z = v[3].z = p->z;
    v[0].x = p->x + p->dx * inv * 1000.0f + nx;
    v[0].y = p->y + p->dy * inv * 1000.0f + ny;
    v[1].x = p->x + p->dx * inv * 1000.0f - nx;
    v[1].y = p->y + p->dy * inv * 1000.0f - ny;
    v[2].x = p->x - p->dx * inv * 1000.0f + nx;
    v[2].y = p->y - p->dy * inv * 1000.0f + ny;
    v[3].x = p->x - p->dx * inv * 1000.0f - nx;
    v[3].y = p->y - p->dy * inv * 1000.0f - ny;
    uv[0].x = 0.0f;
    uv[0].y = 0.0f;
    uv[1].x = 0.0f;
    uv[1].y = 1.0f;
    uv[2].x = 1.0f;
    uv[2].y = 0.0f;
    uv[3].x = 1.0f;
    uv[3].y = 1.0f;
    t = &g_texture_table[g->tex];
    tsp = 0x849020DB;
    tcw = (t->addr >> 3 & 0x1FFFFF) | t->format;
    col.w = 0xA0C0C0C0;
    col.b[3] = math_sin_turns((float)(g->time - p->start) / 10.0f) * 70.0f + 180.0f;
    c[0] = c[1] = c[2] = c[3] = col.w;
    render_submit_texture_strip(v, uv, c, 4, 2, 0x8288000A, 0xC8000000, tsp, tcw);
}
