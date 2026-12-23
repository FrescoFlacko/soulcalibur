/* @unit 8c03f700-8c03fac0 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

extern Model g_fighter_models[2];
extern void math_mtx_rot_zyx_bams(Mtx *mtx, int x, int y, int z);
extern void math_mtx_mul(Mtx *a, Mtx *b, Mtx *out);
extern float math_vec3_normalize(Vec3 *v);
extern void math_vec3_cross(Vec3 *out, Vec3 *a, Vec3 *b);

/* row n of a 4x4 matrix as a vector */
#define ROW(m, n) (*(Vec3 *)&((float(*)[4])(m))[n][0])

void pose_update_helper_bones(int id)
{
    Model *m = &g_fighter_models[id];
    Mtx *base;
    Mtx *mtx;
    Mtx *to;
    Mtx *from;
    Bone *bone;
    Ik *ik;
    float t;
    float u;
    float d;
    int i;
    float work[14];
    if (m->bone == 0)
        return;
    bone = &m->bone[32];
    base = m->cur->mtx;
    for (i = 32; i < 44; i++, bone++) {
        ik = bone->ik;
        if (((unsigned int)ik->kind) > 7)
            break;
        math_mtx_rot_zyx_bams(mtx = &base[i], bone->rot_x, bone->rot_y, bone->rot_z);
        mtx->x = bone->pos_x / 16000.0f;
        mtx->y = bone->pos_y / 16000.0f;
        mtx->z = bone->pos_z / 16000.0f;
        math_mtx_mul(mtx, &base[bone->parent], mtx);
        t = ik->rate;
        u = 1.0f - t;
        to = &base[ik->target];
        from = &base[ik->base];
        switch (ik->kind) {
        case 1:
            if (ik->base < 0) {
                mtx->right = to->right;
            } else {
                mtx->right.x = from->x - mtx->x;
                mtx->right.y = from->y - mtx->y;
                mtx->right.z = from->z - mtx->z;
                if (math_vec3_normalize(&mtx->right) < 0.0000009999998f) {
                    ik->base = -2;
                    mtx->right = to->right;
                }
            }
            math_vec3_cross(&mtx->up, &mtx->front, &mtx->right);
            math_vec3_normalize(&mtx->up);
            mtx->up.x = (mtx->up.x * u) + (to->up.x * t);
            mtx->up.y = (mtx->up.y * u) + (to->up.y * t);
            mtx->up.z = (mtx->up.z * u) + (to->up.z * t);
            math_vec3_cross(&mtx->front, &mtx->right, &mtx->up);
            math_vec3_normalize(&mtx->front);
            math_vec3_cross(&mtx->up, &mtx->front, &mtx->right);
            break;
        case 2:
            ROW(mtx, 2) = ROW(to, 2);
            math_vec3_cross(&mtx->up, &mtx->front, &mtx->right);
            math_vec3_normalize(&mtx->up);
            mtx->up.x = (mtx->up.x * u) + (to->up.x * t);
            mtx->up.y = (mtx->up.y * u) + (to->up.y * t);
            mtx->up.z = (mtx->up.z * u) + (to->up.z * t);
            math_vec3_normalize(&mtx->up);
            math_vec3_cross(&mtx->right, &mtx->up, &mtx->front);
            break;
        case 3:
            if (ik->base < 0) {
                mtx->right = to->right;
            } else {
                mtx->right.x = from->x - mtx->x;
                mtx->right.y = from->y - mtx->y;
                mtx->right.z = from->z - mtx->z;
                if (math_vec3_normalize(&mtx->right) < 0.0000009999998f) {
                    ik->base = -2;
                    mtx->right = to->right;
                }
            }
            d = ((to->up.x * mtx->up.x) + (to->up.y * mtx->up.y)) + (to->up.z * mtx->up.z);
            if (d < 0.5f) {
                if (d < 0.0f)
                    d = 0.0f;
                else
                    d *= 2.0f;
                u *= sqrt(d);
                t = 1.0f - u;
            }
            mtx->up.x = (mtx->up.x * u) + (to->up.x * t);
            mtx->up.y = (mtx->up.y * u) + (to->up.y * t);
            mtx->up.z = (mtx->up.z * u) + (to->up.z * t);
            math_vec3_cross(&mtx->front, &mtx->right, &mtx->up);
            math_vec3_normalize(&mtx->front);
            math_vec3_cross(&mtx->up, &mtx->front, &mtx->right);
            break;
        case 4:
            if (ik->base < 0) {
                mtx->right = to->right;
            } else {
                mtx->right.x = from->x - mtx->x;
                mtx->right.y = from->y - mtx->y;
                mtx->right.z = from->z - mtx->z;
                if (math_vec3_normalize(&mtx->right) < 0.0000009999998f) {
                    ik->base = -2;
                    mtx->right = to->right;
                }
            }
            math_vec3_cross(&mtx->front, &mtx->right, &mtx->up);
            math_vec3_normalize(&mtx->front);
            math_vec3_cross(&mtx->up, &mtx->front, &mtx->right);
            break;
        }
    }
}
