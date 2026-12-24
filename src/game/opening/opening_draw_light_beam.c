/* @unit 8c0fb800-8c0fb9e0 -round=zero -speed */
/* Opening: draws one long beam of light through a point, with a pulsing alpha. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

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
extern void render_submit_texture_strip(Vec4 *v, Vec4 *uv, unsigned int *c, int n, int kind,
                                        unsigned int a, unsigned int b, unsigned int tsp,
                                        unsigned int tcw);

void opening_draw_light_beam(Beam *beam, BeamWork *beam_work)
{
    Vec4 v[4];
    Vec4 uv[4];
    unsigned int colors[4];
    Color color;
    unsigned int tsp, tcw;
    TexEntry *entry;
    float inv = 1.0f / sqrtf(beam->dx * beam->dx + beam->dy * beam->dy);
    float side_x = -(beam->dy * inv * beam->w);
    float side_y = beam->dx * inv * beam->w;

    v[0].z = v[1].z = v[2].z = v[3].z = beam->z;
    v[0].x = beam->x + beam->dx * inv * 1000.0f + side_x;
    v[0].y = beam->y + beam->dy * inv * 1000.0f + side_y;
    v[1].x = beam->x + beam->dx * inv * 1000.0f - side_x;
    v[1].y = beam->y + beam->dy * inv * 1000.0f - side_y;
    v[2].x = beam->x - beam->dx * inv * 1000.0f + side_x;
    v[2].y = beam->y - beam->dy * inv * 1000.0f + side_y;
    v[3].x = beam->x - beam->dx * inv * 1000.0f - side_x;
    v[3].y = beam->y - beam->dy * inv * 1000.0f - side_y;
    uv[0].x = 0.0f;
    uv[0].y = 0.0f;
    uv[1].x = 0.0f;
    uv[1].y = 1.0f;
    uv[2].x = 1.0f;
    uv[2].y = 0.0f;
    uv[3].x = 1.0f;
    uv[3].y = 1.0f;
    entry = &g_texture_table[beam_work->tex];
    tsp = 0x849020DB;
    tcw = (entry->addr >> 3 & SC_TCW_ADDRESS) | entry->format;
    color.w = 0xA0C0C0C0;
    color.b[3] = math_sin_turns((float)(beam_work->time - beam->start) / 10.0f) * 70.0f + 180.0f;
    colors[0] = colors[1] = colors[2] = colors[3] = color.w;
    render_submit_texture_strip(v, uv, colors, 4, 2, SC_PCW_TEXTURE_STRIP, SC_ISP_DEPTH_GEQUAL, tsp,
                                tcw);
}
