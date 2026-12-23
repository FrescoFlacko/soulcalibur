/* @unit 8c03dbc0-8c03eca0 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

/* Camera work at 8C266C10 (the Pvr of fighter.h, seen from the matrix side) */
typedef struct {
    char pad_000[0x10];
    float zoom;
    char pad_014[0x4];
    float scale_x, scale_y;
    char pad_020[0x34];
    Mtx mtx_54, mtx_94, mtx_D4, mtx_114, mtx_154, mtx_194, mtx_1D4;
    char pad_214[0x20];
    float light_x;
    char pad_238[0xC];
    float light_y;
    char pad_248[0xC];
    float light_z;
} View;

typedef struct {
    char pad_0000[0x1DC];
    Mtx mtx;
    float shadow_light_x, shadow_light_y, shadow_light_z;
    char pad_0228[0x43B4];
} Viewer;

extern View g_render_state;
extern Viewer g_fighter_models[2];
extern float g_atan_table[];
extern void math_vec3_cross(float *out, float *a, float *b);
extern void math_vec3_normalize(float *v);
extern void math_mtx_mul(Mtx *out, Mtx *a, Mtx *b);

#define SINCOS(a, s, c) fsca((int)((a) * 65536.0f), s, c)

float math_atan2_turns(float y, float x)
{
    float ay, ax, r; int i;
    if (y == 0.0f && x == 0.0f) return 0.125f;
    ax = fabs(x); ay = fabs(y);
    if (ax > ay) {
        i = ay / ax * 8192.0f; r = g_atan_table[i];
        if (x < 0.0f) r = 0.5f - r;
    } else {
        i = ax / ay * 8192.0f; r = g_atan_table[i];
        if (x < 0.0f) r += 0.25f; else r = 0.25f - r;
    }
    if (y < 0.0f) r = 0.0f - r;
    return r;
}

void math_mtx_set_scale(float *m, float s)
{
    m[0] = s; m[4] = 0.0f; m[8] = 0.0f; m[12] = 0.0f;
    m[1] = 0.0f; m[5] = s; m[9] = 0.0f; m[13] = 0.0f;
    m[2] = 0.0f; m[6] = 0.0f; m[10] = s; m[14] = 0.0f;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_x(float *m, float x)
{
    float s, c;
    SINCOS(x, &s, &c);
    m[0] = 1.0f; m[4] = 0.0f; m[8] = 0.0f;
    m[1] = 0.0f; m[5] = c; m[9] = -s;
    m[2] = 0.0f; m[6] = s; m[10] = c;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_y(float *m, float y)
{
    float s, c;
    SINCOS(y, &s, &c);
    m[0] = c; m[4] = 0.0f; m[8] = s;
    m[1] = 0.0f; m[5] = 1.0f; m[9] = 0.0f;
    m[2] = -s; m[6] = 0.0f; m[10] = c;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_z(float *m, float z)
{
    float s, c;
    SINCOS(z, &s, &c);
    m[0] = c; m[4] = -s; m[8] = 0.0f;
    m[1] = s; m[5] = c; m[9] = 0.0f;
    m[2] = 0.0f; m[6] = 0.0f; m[10] = 1.0f;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_zyx_bams(float *m, int x, int y, int z)
{
    float sx, cx, sy, cy, sz, cz;
    float cxcz, sxcz, cxsz, sxsz;
    fsca(x, &sx, &cx);
    fsca(y, &sy, &cy);
    fsca(z, &sz, &cz);
    cxcz = cx * cz; sxcz = sx * cz; cxsz = cx * sz; sxsz = sx * sz;
    m[0] = cz * cy;
    m[4] = sy * sxcz - cxsz;
    m[8] = sxsz + sy * cxcz;
    m[1] = sz * cy;
    m[5] = cxcz + sy * sxsz;
    m[9] = sy * cxsz - sxcz;
    m[2] = -sy;
    m[6] = cy * sx;
    m[10] = cy * cx;
    m[3] = 0.0f; m[7] = 0.0f; m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_zxy_bams(float *m, int x, int y, int z)
{
    float sx, cx, sy, cy, sz, cz;
    float cycz, cysz, sycz, sysz;
    fsca(x, &sx, &cx);
    fsca(y, &sy, &cy);
    fsca(z, &sz, &cz);
    cycz = cy * cz; cysz = cy * sz; sycz = sy * cz; sysz = sy * sz;
    m[0] = cycz - sx * sysz;
    m[4] = -(sz * cx);
    m[8] = -(sx * cy * sz) - sycz;
    m[1] = cysz + sx * sycz;
    m[5] = cz * cx;
    m[9] = sx * cy * cz - sysz;
    m[2] = sy * cx;
    m[6] = -sx;
    m[10] = cy * cx;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_zyx(float *m, float x, float y, float z)
{
    float sx, cx, sy, cy, sz, cz;
    float cxcz, sxcz, cxsz, sxsz;
    SINCOS(x, &sx, &cx);
    SINCOS(y, &sy, &cy);
    SINCOS(z, &sz, &cz);
    cxcz = cx * cz; sxcz = sx * cz; cxsz = cx * sz; sxsz = sx * sz;
    m[0] = cz * cy;
    m[4] = sy * sxcz - cxsz;
    m[8] = sxsz + sy * cxcz;
    m[1] = sz * cy;
    m[5] = cxcz + sy * sxsz;
    m[9] = sy * cxsz - sxcz;
    m[2] = -sy;
    m[6] = cy * sx;
    m[10] = cy * cx;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_zyx_inverse(float *m, float x, float y, float z)
{
    float sx, cx, sy, cy, sz, cz;
    float cxcz, sxcz, cxsz, sxsz;
    SINCOS(x, &sx, &cx);
    SINCOS(y, &sy, &cy);
    SINCOS(z, &sz, &cz);
    cxcz = cx * cz; sxcz = sx * cz; cxsz = cx * sz; sxsz = sx * sz;
    m[0] = cz * cy;
    m[4] = sz * cy;
    m[8] = -sy;
    m[1] = sy * sxcz - cxsz;
    m[5] = cxcz + sy * sxsz;
    m[9] = cy * sx;
    m[2] = sxsz + sy * cxcz;
    m[6] = sy * cxsz - sxcz;
    m[10] = cy * cx;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_zxy(float *m, float x, float y, float z)
{
    float sx, cx, sy, cy, sz, cz;
    float cycz, cysz, sycz, sysz;
    SINCOS(x, &sx, &cx);
    SINCOS(y, &sy, &cy);
    SINCOS(z, &sz, &cz);
    cycz = cy * cz; cysz = cy * sz; sycz = sy * cz; sysz = sy * sz;
    m[0] = cycz - sx * sysz;
    m[4] = -(sz * cx);
    m[8] = -sx * cy * sz - sycz;
    m[1] = cysz + sx * sycz;
    m[5] = cz * cx;
    m[9] = cz * sx * cy - sysz;
    m[2] = sy * cx;
    m[6] = -sx;
    m[10] = cy * cx;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_zxy_inverse(float *m, float x, float y, float z)
{
    float sx, cx, sy, cy, sz, cz;
    float cycz, cysz, sycz, sysz;
    SINCOS(x, &sx, &cx);
    SINCOS(y, &sy, &cy);
    SINCOS(z, &sz, &cz);
    cycz = cz * cy; cysz = sz * cy; sycz = cz * sy; sysz = sz * sy;
    m[0] = cycz - sx * sysz;
    m[4] = cysz + sx * sycz;
    m[8] = sy * cx;
    m[1] = -(sz * cx);
    m[5] = cz * cx;
    m[9] = -sx;
    m[2] = -(sx * cysz) - sycz;
    m[6] = sx * cycz - sysz;
    m[10] = cy * cx;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_yzx(float *m, float x, float y, float z)
{
    float sx, cx, sy, cy, sz, cz;
    float cxcy, sxcy, cxsy, sxsy;
    SINCOS(x, &sx, &cx);
    SINCOS(y, &sy, &cy);
    SINCOS(z, &sz, &cz);
    cxcy = cy * cx; cxsy = sy * cx; sxcy = cy * sx; sxsy = sy * sx;
    m[0] = cz * cy;
    m[4] = sxsy - sz * cxcy;
    m[8] = cxsy + sz * sxcy;
    m[1] = sz;
    m[5] = cz * cx;
    m[9] = -(cz * sx);
    m[2] = -(cz * sy);
    m[6] = sxcy + sz * cxsy;
    m[10] = cxcy - sz * sxsy;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_yzx_inverse(float *m, float x, float y, float z)
{
    float sx, cx, sy, cy, sz, cz;
    float cxcy, sxcy, cxsy, sxsy;
    SINCOS(x, &sx, &cx);
    SINCOS(y, &sy, &cy);
    SINCOS(z, &sz, &cz);
    cxcy = cy * cx; cxsy = cx * sy; sxcy = sx * cy; sxsy = sy * sx;
    m[0] = cz * cy;
    m[1] = sxsy - sz * cxcy;
    m[2] = cxsy + sz * sxcy;
    m[4] = sz;
    m[5] = cz * cx;
    m[6] = -(cz * sx);
    m[8] = -(cz * sy);
    m[9] = sxcy + sz * cxsy;
    m[10] = cxcy - sz * sxsy;
    m[3] = m[7] = m[11] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_copy(Mtx *d, Mtx *s)
{
    d->right.x = s->right.x; d->up.x = s->up.x; d->front.x = s->front.x; d->x = s->x;
    d->right.y = s->right.y; d->up.y = s->up.y; d->front.y = s->front.y; d->y = s->y;
    d->right.z = s->right.z; d->up.z = s->up.z; d->front.z = s->front.z; d->z = s->z;
    d->w0 = s->w0; d->w1 = s->w1; d->w2 = s->w2; d->w = s->w;
}

void math_mtx_lerp(Mtx *d, Mtx *a, Mtx *b, float t)
{
    float s = 1.0f - t;
    if (t < 0.0f) { math_mtx_copy(d, a); return; } else if (t > 1.0f) { math_mtx_copy(d, b); return; }
    d->x = a->x * s + b->x * t;
    d->y = a->y * s + b->y * t;
    d->z = a->z * s + b->z * t;
    d->right.x = a->right.x * s + b->right.x * t;
    d->right.y = a->right.y * s + b->right.y * t;
    d->right.z = a->right.z * s + b->right.z * t;
    d->up.x = a->up.x * s + b->up.x * t;
    d->up.y = a->up.y * s + b->up.y * t;
    d->up.z = a->up.z * s + b->up.z * t;
    math_vec3_normalize(&d->right.x);
    math_vec3_cross(&d->front.x, &d->right.x, &d->up.x);
    math_vec3_normalize(&d->front.x);
    math_vec3_cross(&d->up.x, &d->front.x, &d->right.x);
}

void math_mtx_copy_rot(Mtx *d, Mtx *s)
{
    d->right.x = s->right.x; d->up.x = s->up.x; d->front.x = s->front.x;
    d->right.y = s->right.y; d->up.y = s->up.y; d->front.y = s->front.y;
    d->right.z = s->right.z; d->up.z = s->up.z; d->front.z = s->front.z;
    d->w0 = s->w0; d->w1 = s->w1; d->w2 = s->w2; d->w = s->w;
}

void math_mtx_lerp_rot(Mtx *d, Mtx *a, Mtx *b, float t)
{
    float s = 1.0f - t;
    if (t < 0.0f) { math_mtx_copy_rot(d, a); return; } else if (t > 1.0f) { math_mtx_copy_rot(d, b); return; }
    d->right.x = a->right.x * s + b->right.x * t;
    d->right.y = a->right.y * s + b->right.y * t;
    d->right.z = a->right.z * s + b->right.z * t;
    d->up.x = a->up.x * s + b->up.x * t;
    d->up.y = a->up.y * s + b->up.y * t;
    d->up.z = a->up.z * s + b->up.z * t;
    math_vec3_normalize(&d->right.x);
    math_vec3_cross(&d->front.x, &d->right.x, &d->up.x);
    math_vec3_normalize(&d->front.x);
    math_vec3_cross(&d->up.x, &d->front.x, &d->right.x);
}

void math_mtx_lerp_rot_by_front(Mtx *d, Mtx *a, Mtx *b, float t)
{
    float s = 1.0f - t;
    if (t < 0.0f) { math_mtx_copy_rot(d, a); return; } else if (t > 1.0f) { math_mtx_copy_rot(d, b); return; }
    d->front.x = a->front.x * s + b->front.x * t;
    d->front.y = a->front.y * s + b->front.y * t;
    d->front.z = a->front.z * s + b->front.z * t;
    d->up.x = a->up.x * s + b->up.x * t;
    d->up.y = a->up.y * s + b->up.y * t;
    d->up.z = a->up.z * s + b->up.z * t;
    math_vec3_normalize(&d->front.x);
    math_vec3_cross(&d->right.x, &d->up.x, &d->front.x);
    math_vec3_normalize(&d->right.x);
    math_vec3_cross(&d->up.x, &d->front.x, &d->right.x);
}

void render_set_ground_matrix(Mtx *m)
{
    View *view = &g_render_state;

    view->mtx_1D4.right.x = m->right.x; view->mtx_1D4.up.x = m->up.x; view->mtx_1D4.front.x = m->front.x;
    view->mtx_1D4.right.y = m->right.y; view->mtx_1D4.up.y = m->up.y; view->mtx_1D4.front.y = m->front.y;
    view->mtx_1D4.right.z = m->right.z; view->mtx_1D4.up.z = m->up.z; view->mtx_1D4.front.z = m->front.z;
    view->mtx_1D4.w0 = view->mtx_1D4.w1 = view->mtx_1D4.w2 = view->mtx_1D4.w = 0.0f;
    view->mtx_1D4.x = -m->x;
    view->mtx_1D4.y = -m->y;
    view->mtx_1D4.z = -m->z;
    ld_ext((void *)&view->mtx_1D4);
    ftrv(&view->mtx_1D4.x, &g_render_state.mtx_1D4.x);
    view->mtx_1D4.w = 1.0f;
}

void render_set_camera_matrix(Mtx *m)
{
    View *view = &g_render_state;
    Vec4 pos, out;
    float k, low;
    int i;
    Viewer *v;
    Mtx *a, *b;
    float zoom, sx, sy;

    view->mtx_114 = *m;
    zoom = view->zoom; sx = view->scale_x; sy = view->scale_y;
    pos.x = -m->x;
    pos.y = -m->y;
    pos.z = -m->z;
    pos.w = 0.0f;
    a = &view->mtx_194;
    a->right.x = m->right.x * sx; a->up.x = m->up.x * sx; a->front.x = m->front.x * sx;
    a->right.y = m->right.y * sy; a->up.y = m->up.y * sy; a->front.y = m->front.y * sy;
    a->right.z = m->right.z; a->up.z = m->up.z; a->front.z = m->front.z;
    a->w0 = a->w1 = a->w2 = a->w = 0.0f;
    ld_ext((void *)a);
    ftrv((float *)&pos, &a->x);
    b = &view->mtx_54;
    b->right.x = a->right.x * zoom; b->up.x = a->up.x * zoom; b->front.x = a->front.x * zoom;
    b->right.y = a->right.y * zoom; b->up.y = a->up.y * zoom; b->front.y = a->front.y * zoom;
    b->right.z = a->right.z; b->up.z = a->up.z; b->front.z = a->front.z;
    b->w0 = b->w1 = b->w2 = b->w = 0.0f;
    b->x = a->x * zoom;
    b->y = a->y * zoom;
    b->z = a->z;
    math_mtx_mul(&view->mtx_94, &view->mtx_54, &view->mtx_1D4);
    math_mtx_mul(&view->mtx_154, &view->mtx_194, &view->mtx_1D4);
    a = &view->mtx_D4;
    math_mtx_set_scale((float *)a, 1.0f);
    low = 0.5f; k = fabs(view->light_y); if (low > k) k = low;
    a->up.x = view->light_x / k;
    a->y = 0.0f;
    a->up.y = 0.0f;
    a->up.z = view->light_z / k;
    math_mtx_mul(a, &view->mtx_54, a);
    v = g_fighter_models;
    for (i = 0; i < 2; i++, v++) {
        a = &v->mtx;
        a->right.x = a->front.z = a->w = 1.0f;
        a->x = a->y = a->z = a->front.x = a->right.y = a->front.y = a->right.z = a->w0 = a->w1 = a->w2 = 0.0f;
        k = fabs(v->shadow_light_y);
        if (low > k) k = low;
        a->up.x = v->shadow_light_x / k;
        a->up.y = 0.0f;
        a->up.z = v->shadow_light_z / k;
        math_mtx_mul(a, &view->mtx_54, a);
    }
}
