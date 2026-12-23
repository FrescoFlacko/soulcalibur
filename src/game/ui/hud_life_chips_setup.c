/* @unit 8c0a9ae0-8c0aa320 -round=zero -speed */
#include <machine.h>

typedef struct { float x, y, z, w; } Vec4;

typedef struct {
    int unk_00, unk_04;
    int state;                      /* 0x08 */
    int unk_0C, unk_10;
    Vec4 centre;                    /* 0x14 */
    int unk_24[8];
    Vec4 point[16];                 /* 0x44 */
    int alpha;                      /* 0x144 */
} Strip;                            /* 0x148 bytes */

typedef struct { float m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33; } Matrix;
typedef struct {
    int unk_00, unk_04;
    Matrix m;
    int unk_48[3];
    Strip strip[8];                 /* 0x54 */
} Trail;                            /* 0xA94 bytes */

extern const Vec4 g_hud_life_chip_rotation, g_hud_life_chip_position;
extern Trail g_hud_life_chips[2];
typedef struct { int unk_000[4]; float view_scale, width, height; } Graphics;
extern Graphics g_render_state;
extern void math_mtx_rot_zyx(Matrix *m, float x, float y, float z);

/* Set up the matrices and the points of both trails. */
void hud_life_chips_setup(void)
{
    Vec4 turn, place;
    register Trail *trail;
    register Strip *strip;
    register Vec4 *p;
    register Vec4 *a, *b;
    register Matrix *m;
    register float scale, size;
    register int i, k;

    turn = g_hud_life_chip_rotation;
    place = g_hud_life_chip_position;
    trail = g_hud_life_chips;
    for (i = 0; i < 2; i++, trail++) {
        m = &trail->m;
        a = &turn;
        math_mtx_rot_zyx(m, a->x, a->y, a->z);
        b = &place;
        m->m30 = b->x;
        m->m31 = b->y;
        m->m32 = b->z;
        m->m33 = 1.0f;
        if (i == 0)
            a->y = 0.0f;
        size = g_render_state.view_scale;
        scale = size;
        m->m00 *= scale;
        m->m10 *= scale;
        m->m20 *= scale;
        m->m01 *= scale;
        m->m11 *= scale;
        m->m21 *= scale;
        strip = trail->strip;
        for (k = 0; k < 8; k++, strip++) {
            strip->state = 1;
            strip->alpha = 254;
            p = strip->point;
            p[0].x = p[1].x = p[2].x = p[3].x = p[4].x = p[6].x = 0.0f;
            p[0].y = p[1].y = p[8].y = p[9].y = p[4].y = p[5].y = -0.0799999908f;
            p[2].y = p[3].y = p[10].y = p[11].y = p[6].y = p[7].y = 0.0799999908f;
            p[12].y = p[13].y = -0.23999998f;
            p[14].y = p[15].y = 0.23999998f;
            if (i == 0) {
                p[1].z = p[3].z = -0.0799999908f;
                p[9].z = p[11].z = 0.0799999908f;
            } else {
                p[1].z = p[3].z = 0.0799999908f;
                p[9].z = p[11].z = -0.0799999908f;
            }
            p[0].z = p[2].z = p[8].z = p[10].z = 0.0f;
            p[13].z = p[15].z = p[12].z = p[14].z = p[4].z = p[5].z = p[6].z = p[7].z = 0.0f;
            p[0].w = p[1].w = p[2].w = p[3].w = p[4].w = p[5].w = p[6].w = p[7].w = p[8].w = p[9].w = p[10].w = p[11].w = p[12].w = p[13].w = p[14].w = p[15].w = 1.0f;
            p = &strip->centre;
            p->x = p->y = p->z = 0.0f;
            p->w = 1.0f;
        }
    }
}
