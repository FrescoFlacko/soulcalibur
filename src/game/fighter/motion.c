/* @unit 8c042ec0-8c043400 -round=zero -speed */
#include "game/fighter.h"

typedef struct { short unk_00[6]; struct Track *track[1]; } Motion;
typedef struct Track {
    short unk_00;
    unsigned short size;                /* 0x02 */
    char unk_04[10];
    unsigned char keys[2];              /* 0x0E */
} Track;

extern Mtx *g_pose_root_matrix;
extern short *g_render_scratch;
extern void math_vec3_cross(float *out, float *a, float *b);
extern void math_vec3_normalize(float *v);
extern float ldexpf(float x, int n);

float motion_get_base_turn(char *data, int id)
{
    short v = ((short **)(data + 12))[id][3];

    v &= ~0xfff;
    return (float)v / 65536.0f;
}

void math_mtx_blend_rot(Mtx *out, Mtx *a, Mtx *b, float t)
{
    float x, y, z;
    float nx, ny, nz;

    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    x = a->right.x;
    y = a->right.y;
    z = a->right.z;
    nx = b->right.x;
    ny = b->right.y;
    nz = b->right.z;
    out->right.x = x + t * (nx - x);
    out->right.y = y + t * (ny - y);
    out->right.z = z + t * (nz - z);
    math_vec3_normalize(&((float *)&out->right)[0]);
    x = a->up.x;
    y = a->up.y;
    z = a->up.z;
    nx = b->up.x;
    ny = b->up.y;
    nz = b->up.z;
    ((float *)&out->up)[0] = x + t * (nx - x);
    ((float *)&out->up)[1] = y + t * (ny - y);
    ((float *)&out->up)[2] = z + t * (nz - z);
    math_vec3_cross(&((float *)&out->front)[0], &((float *)&out->right)[0], &((float *)&out->up)[0]);
    math_vec3_normalize(&((float *)&out->front)[0]);
    math_vec3_cross(&((float *)&out->up)[0], &((float *)&out->front)[0], &((float *)&out->right)[0]);
    out->w0 = out->w1 = out->w2 = 0.0f;
    out->w = 1.0f;
}

void math_mtx_blend(Mtx *out, Mtx *a, Mtx *b, float t)
{
    float x, y, z;
    float nx, ny, nz;

    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    x = a->x;
    y = a->y;
    z = a->z;
    nx = b->x;
    ny = b->y;
    nz = b->z;
    out->x = x + t * (nx - x);
    out->y = y + t * (ny - y);
    out->z = z + t * (nz - z);
    math_mtx_blend_rot(out, a, b, t);
}

void math_mtx_scale_axes(Mtx *mtx, float scale)
{
    mtx->right.x *= scale;
    mtx->up.x *= scale;
    mtx->front.x *= scale;
    mtx->right.y *= scale;
    mtx->up.y *= scale;
    mtx->front.y *= scale;
    mtx->right.z *= scale;
    mtx->up.z *= scale;
    mtx->front.z *= scale;
}

void pose_apply_hierarchy(Mtx *mtx, signed char *parent)
{
    int last = -1;
    Mtx *root = g_pose_root_matrix;
    Mtx *base = mtx;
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
            mtrx4mul((void *)mtx, (void *)mtx);
        }
        mtx++;
    }
}

/* Opens a slope that is stored as a short float. */
float motion_unpack_short_float(short packed)
{
    float value;
    short power;

    if (packed == 0) return 0.0f;
    value = (float)(packed & 0x3ff) / 1024.0f + 1.0f;
    if (packed < 0) value = -value;
    power = (packed >> 10 & 31) - 16;
    return ldexpf(value, power);
}

/* Works out the angles of a motion at a time. Every channel has its key spans, then a slope and an angle per key. */
short *motion_eval_curves(Motion *motion, int which, float time, short *to, int count)
{
    short *key, *start;
    Track *track;
    unsigned char *span, *next;
    int n, keys;
    float from, leave, into, s2, s3, enter, length, at, s;

    start = to;
    if (to == 0) {
        if (0) ; /* SHC regalloc barrier */
        start = to = g_render_scratch;
    }
    track = motion->track[which];
    if (count <= 0) n = track->size >> 1; else n = count;
    span = track->keys;
    for (; n-- > 0; ) {
        if (0) into++; /* SHC regalloc barrier */
        if (0) n &= 0x7fff;
        at = time;
        if (0) start++; /* SHC regalloc barrier */
        if (0) into++;
        keys = *span;
        if (0) to++; /* SHC regalloc barrier */
        key = (short *)(span + (keys + 1 & ~1)); span++;
        next = (unsigned char *)(&key[keys * 2]);
        while (!(*span > at)) {
            at -= *span++;
            key += 2;
            if (!(at > 0.000001f)) break;
        }
        if (0) n++; /* SHC regalloc barrier */
        if (!(at > 0.000001f)) {
            *to = key[1] << 1;
        } else {
            s = at / (length = *span);
            if (0) s++; /* SHC regalloc barrier */
            s2 = s * s;
            if (0) keys &= 0x7fff; /* SHC regalloc barrier */
            s3 = s * s2;
            from = (short)((key[1] & 0x7fff) << 1);
            into = (short)((key[3] & 0x7fff) << 1);
            if (key[3] < 0 && from < into) into -= 65536.0f;
            else if (key[3] >= 0 && from > into) into += 65536.0f;
            leave = motion_unpack_short_float(key[0]);
            enter = motion_unpack_short_float(key[2]);
            *to = (s3 - s2 * 2.0f + s) * leave * length
                + (s * s2 * 2.0f - 3.0f * s2 + 1.0f) * from
                + (3.0f * s2 - 2.0f * (s * s2)) * into
                + (s3 - s2) * enter * length;
            if (0) into++; /* SHC regalloc barrier */
        }
        to++;
        span = next;
    }
    return start;
}
