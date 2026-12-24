/* @unit 8c0a9ae0-8c0aa320 -round=zero -speed */
/* Life gauges: builds the points of the gauges and chips. */
#include <machine.h>

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct {
    int unk_00, unk_04;
    int state; /* 0x08 */
    int unk_0C, unk_10;
    Vec4 centre; /* 0x14 */
    int unk_24[8];
    Vec4 point[16]; /* 0x44 */
    int alpha; /* 0x144 */
} Strip; /* 0x148 bytes */

typedef struct {
    float m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33;
} Matrix;
typedef struct {
    int unk_00, unk_04;
    Matrix m;
    int unk_48[3];
    Strip strip[8]; /* 0x54 */
} Trail; /* 0xA94 bytes */

extern const Vec4 g_hud_life_chip_rotation, g_hud_life_chip_position;
extern Trail g_hud_life_chips[2];
typedef struct {
    int unk_000[4];
    float view_scale, width, height;
} Graphics;
extern Graphics g_render_state;
extern void math_mtx_rot_zyx(Matrix *m, float x, float y, float z);

/* Set up the matrices and the points of both trails. */
void hud_life_chips_setup(void)
{
    Vec4 turn, place;
    register Trail *trail;
    register Strip *strip;
    register Vec4 *points;
    register Vec4 *angles, *position;
    register Matrix *matrix;
    register float scale, size;
    register int i, k;

    turn = g_hud_life_chip_rotation;
    place = g_hud_life_chip_position;
    trail = g_hud_life_chips;
    for (i = 0; i < 2; i++, trail++) {
        matrix = &trail->m;
        angles = &turn;
        math_mtx_rot_zyx(matrix, angles->x, angles->y, angles->z);
        position = &place;
        matrix->m30 = position->x;
        matrix->m31 = position->y;
        matrix->m32 = position->z;
        matrix->m33 = 1.0f;
        if (i == 0)
            angles->y = 0.0f;
        size = g_render_state.view_scale;
        scale = size;
        matrix->m00 *= scale;
        matrix->m10 *= scale;
        matrix->m20 *= scale;
        matrix->m01 *= scale;
        matrix->m11 *= scale;
        matrix->m21 *= scale;
        strip = trail->strip;
        for (k = 0; k < 8; k++, strip++) {
            strip->state = 1;
            strip->alpha = 254;
            points = strip->point;
            points[0].x = points[1].x = points[2].x = points[3].x = points[4].x = points[6].x =
                0.0f;
            points[0].y = points[1].y = points[8].y = points[9].y = points[4].y = points[5].y =
                -0.0799999908f;
            points[2].y = points[3].y = points[10].y = points[11].y = points[6].y = points[7].y =
                0.0799999908f;
            points[12].y = points[13].y = -0.23999998f;
            points[14].y = points[15].y = 0.23999998f;
            if (i == 0) {
                points[1].z = points[3].z = -0.0799999908f;
                points[9].z = points[11].z = 0.0799999908f;
            } else {
                points[1].z = points[3].z = 0.0799999908f;
                points[9].z = points[11].z = -0.0799999908f;
            }
            points[0].z = points[2].z = points[8].z = points[10].z = 0.0f;
            points[13].z = points[15].z = points[12].z = points[14].z = points[4].z = points[5].z =
                points[6].z = points[7].z = 0.0f;
            points[0].w = points[1].w = points[2].w = points[3].w = points[4].w = points[5].w =
                points[6].w = points[7].w = points[8].w = points[9].w = points[10].w =
                    points[11].w = points[12].w = points[13].w = points[14].w = points[15].w = 1.0f;
            points = &strip->centre;
            points->x = points->y = points->z = 0.0f;
            points->w = 1.0f;
        }
    }
}
