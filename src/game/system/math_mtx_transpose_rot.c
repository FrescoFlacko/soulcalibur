/* @unit 8c04c9e0-8c04cc28 -round=zero -speed */
/* Matrix transposes, the angles of a vector, and the distance from a point to a line. */
#include "game/sh4_math.h"

typedef struct {
    float xx, xy, xz, xw;
    float yx, yy, yz, yw;
    float zx, zy, zz, zw;
    float tx, ty, tz, tw;
} Matrix;

extern float math_atan2_turns(float, float);

/* Transposes the 3x3 part of a matrix. */
void math_mtx_transpose_rot(Matrix *matrix)
{
    float held;
    held = matrix->yx;
    matrix->yx = matrix->xy;
    matrix->xy = held;
    held = matrix->zx;
    matrix->zx = matrix->xz;
    matrix->xz = held;
    held = matrix->zy;
    matrix->zy = matrix->yz;
    matrix->yz = held;
}

/* Copies a matrix with its 3x3 part transposed. */
void math_mtx_copy_transpose_rot(float *dest, float *source)
{
    float z;
    dest[0] = source[0];
    dest[4] = source[1];
    dest[8] = source[2];
    dest[1] = source[4];
    dest[5] = source[5];
    dest[9] = source[6];
    dest[2] = source[8];
    dest[6] = source[9];
    dest[10] = source[10];
    z = 0.0f;
    dest[3] = z;
    dest[7] = z;
    dest[11] = z;
    dest[15] = 1.0f;
    dest[12] = source[12];
    dest[13] = source[13];
    dest[14] = source[14];
}

/* The angles that point along (x, y, z). */
void math_vec3_to_angles(Vec3 *out, float x, float y, float z)
{
    float turn;
    if (x != 0.0f || y != 0.0f) {
        turn = math_atan2_turns(y, x);
        out->z = turn;
        out->x = -turn;
        out->y = -math_atan2_turns(z, sqrtf(x * x + y * y));
    } else {
        out->z = 0.0f;
        out->x = 0.0f;
        if (z != 0.0f)
            out->y = -math_atan2_turns(z, 0.0f);
        else
            out->y = 0.0f;
    }
}

/* The squared distance from c to the line through a and b; *t is how far along it the nearest point lies. */
float math_point_line_dist_sq(Vec3 *start, Vec3 *end, Vec3 *point, float *along)
{
    Vec4 line, to_point, v;
    float length_sq, ratio;
    line.x = end->x - start->x;
    line.y = end->y - start->y;
    line.z = end->z - start->z;
    line.w = 0.0f;
    length_sq = fipr(&line, &line);
    to_point.x = point->x - start->x;
    to_point.y = point->y - start->y;
    to_point.z = point->z - start->z;
    to_point.w = 0.0f;
    if (length_sq == 0.0f) {
        *along = 0.0f;
        return fipr(&to_point, &to_point);
    }
    *along = ratio = fipr(&line, &to_point) / length_sq;
    v.x = start->x + line.x * ratio - point->x;
    v.y = start->y + line.y * ratio - point->y;
    v.z = start->z + line.z * ratio - point->z;
    v.w = 0.0f;
    return fipr(&v, &v);
}
