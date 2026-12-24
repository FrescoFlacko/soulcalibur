/* @unit 8c042ec0-8c043400 -round=zero -speed */
/* Unpacks curve-coded motions and turns joint angles into bone matrices. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    short unk_00[6];
    struct Track *track[1];
} Motion;
typedef struct Track {
    short unk_00;
    unsigned short size; /* 0x02 */
    char unk_04[10];
    unsigned char keys[2]; /* 0x0E */
} Track;

extern Mtx *g_pose_root_matrix;
extern short *g_render_scratch;
extern void math_vec3_cross(float *out, float *a, float *b);
extern void math_vec3_normalize(float *v);
extern float ldexpf(float x, int n);

#define PACK_TABLE_OFFSET 12
#define TURN_IN_PART 3
#define TURN_MASK 0xfff

float motion_get_base_turn(char *data, int id)
{
    short turn = ((short **)(data + PACK_TABLE_OFFSET))[id][TURN_IN_PART];

    turn &= ~TURN_MASK;
    return (float)turn / SC_ANGLE_UNITS;
}

void math_mtx_blend_rot(Mtx *out, Mtx *from, Mtx *to, float share)
{
    float x, y, z;
    float to_x, to_y, to_z;

    if (share < 0.0f)
        share = 0.0f;
    else if (share > 1.0f)
        share = 1.0f;
    x = from->right.x;
    y = from->right.y;
    z = from->right.z;
    to_x = to->right.x;
    to_y = to->right.y;
    to_z = to->right.z;
    out->right.x = x + share * (to_x - x);
    out->right.y = y + share * (to_y - y);
    out->right.z = z + share * (to_z - z);
    math_vec3_normalize(&((float *)&out->right)[0]);
    x = from->up.x;
    y = from->up.y;
    z = from->up.z;
    to_x = to->up.x;
    to_y = to->up.y;
    to_z = to->up.z;
    ((float *)&out->up)[0] = x + share * (to_x - x);
    ((float *)&out->up)[1] = y + share * (to_y - y);
    ((float *)&out->up)[2] = z + share * (to_z - z);
    math_vec3_cross(&((float *)&out->front)[0], &((float *)&out->right)[0],
                    &((float *)&out->up)[0]);
    math_vec3_normalize(&((float *)&out->front)[0]);
    math_vec3_cross(&((float *)&out->up)[0], &((float *)&out->front)[0],
                    &((float *)&out->right)[0]);
    out->w0 = out->w1 = out->w2 = 0.0f;
    out->w = 1.0f;
}

void math_mtx_blend(Mtx *out, Mtx *from, Mtx *to, float share)
{
    float x, y, z;
    float to_x, to_y, to_z;

    if (share < 0.0f)
        share = 0.0f;
    else if (share > 1.0f)
        share = 1.0f;
    x = from->x;
    y = from->y;
    z = from->z;
    to_x = to->x;
    to_y = to->y;
    to_z = to->z;
    out->x = x + share * (to_x - x);
    out->y = y + share * (to_y - y);
    out->z = z + share * (to_z - z);
    math_mtx_blend_rot(out, from, to, share);
}

void math_mtx_scale_axes(Mtx *matrix, float scale)
{
    matrix->right.x *= scale;
    matrix->up.x *= scale;
    matrix->front.x *= scale;
    matrix->right.y *= scale;
    matrix->up.y *= scale;
    matrix->front.y *= scale;
    matrix->right.z *= scale;
    matrix->up.z *= scale;
    matrix->front.z *= scale;
}

void pose_apply_hierarchy(Mtx *node, signed char *parent)
{
    int last = -1;
    Mtx *root = g_pose_root_matrix;
    Mtx *base = node;
    int id;

    if (root) {
        Mtx *m = &base[1];
        m->right.x = root->right.x;
        m->right.y = root->right.y;
        m->right.z = root->right.z;
        m->up.x = root->up.x;
        m->up.y = root->up.y;
        m->up.z = root->up.z;
        m->front.x = root->front.x;
        m->front.y = root->front.y;
        m->front.z = root->front.z;
        m->w0 = m->w1 = m->w2 = 0.0f;
        m->w = 1.0f;
    }
    while ((id = *parent++) != -2) {
        if (id >= 0) {
            if (id != last) {
                last = id;
                ld_ext((void *)&base[id]);
            }
            mtrx4mul((void *)node, (void *)node);
        }
        node++;
    }
}

/* A short float: ten bits of fraction, five of exponent and the sign. */
#define FRACTION_MASK 0x3ff
#define FRACTION_ONE 1024.0f
#define EXPONENT_SHIFT 10
#define EXPONENT_MASK 31
#define EXPONENT_BIAS 16
#define CURVE_EPSILON 0.000001f
#define KEY_VALUE_MASK 0x7fff

/* Opens a slope that is stored as a short float. */
float motion_unpack_short_float(short packed)
{
    float value;
    short power;

    if (packed == 0)
        return 0.0f;
    value = (float)(packed & FRACTION_MASK) / FRACTION_ONE + 1.0f;
    if (packed < 0)
        value = -value;
    power = (packed >> EXPONENT_SHIFT & EXPONENT_MASK) - EXPONENT_BIAS;
    return ldexpf(value, power);
}

/* Works out the angles of a motion at a time. Every channel has its key spans, then a slope and an angle per key. */
short *motion_eval_curves(Motion *motion, int which, float time, short *to, int count)
{
    short *key, *start;
    Track *track;
    unsigned char *span, *next;
    int curves_left, keys;
    float from, leave, into, squared, cubed, enter, length, at, share;

    start = to;
    if (to == 0) {
        if (0)
            ; /* SHC regalloc barrier */
        start = to = g_render_scratch;
    }
    track = motion->track[which];
    if (count <= 0)
        curves_left = track->size >> 1;
    else
        curves_left = count;
    span = track->keys;
    for (; curves_left-- > 0;) {
        if (0)
            into++; /* SHC regalloc barrier */
        if (0)
            curves_left &= 0x7fff; /* SHC regalloc barrier */
        at = time;
        if (0)
            start++; /* SHC regalloc barrier */
        if (0)
            into++; /* SHC regalloc barrier */
        keys = *span;
        if (0)
            to++; /* SHC regalloc barrier */
        key = (short *)(span + (keys + 1 & ~1));
        span++;
        next = (unsigned char *)(&key[keys * 2]);
        while (!(*span > at)) {
            at -= *span++;
            key += 2;
            if (!(at > CURVE_EPSILON))
                break;
        }
        if (0)
            curves_left++; /* SHC regalloc barrier */
        if (!(at > CURVE_EPSILON)) {
            *to = key[1] << 1;
        } else {
            share = at / (length = *span);
            if (0)
                share++; /* SHC regalloc barrier */
            squared = share * share;
            if (0)
                keys &= 0x7fff; /* SHC regalloc barrier */
            cubed = share * squared;
            from = (short)((key[1] & KEY_VALUE_MASK) << 1);
            into = (short)((key[3] & KEY_VALUE_MASK) << 1);
            if (key[3] < 0 && from < into)
                into -= 65536.0f;
            else if (key[3] >= 0 && from > into)
                into += 65536.0f;
            leave = motion_unpack_short_float(key[0]);
            enter = motion_unpack_short_float(key[2]);
            *to = (cubed - squared * 2.0f + share) * leave * length +
                  (share * squared * 2.0f - 3.0f * squared + 1.0f) * from +
                  (3.0f * squared - 2.0f * (share * squared)) * into +
                  (cubed - squared) * enter * length;
            if (0)
                into++; /* SHC regalloc barrier */
        }
        to++;
        span = next;
    }
    return start;
}
