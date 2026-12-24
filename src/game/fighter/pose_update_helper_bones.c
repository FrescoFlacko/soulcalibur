/* @unit 8c03f700-8c03fac0 @fill NOP:00 -round=zero -speed */
/* Places the extra bones that follow the main ones or blend between them. */
#include "game/fighter.h"

extern Model g_fighter_models[2];
extern void math_mtx_rot_zyx_bams(Mtx *mtx, int x, int y, int z);
extern void math_mtx_mul(Mtx *a, Mtx *b, Mtx *out);
extern float math_vec3_normalize(Vec3 *v);
extern void math_vec3_cross(Vec3 *out, Vec3 *a, Vec3 *b);

/* row n of a 4x4 matrix as a vector */
#define ROW(m, n) (*(Vec3 *)&((float(*)[4])(m))[n][0])

#define HELPERS_FIRST 32
#define HELPERS_END 44
#define LAST_RULE 7
#define POSITION_SCALE 16000.0f
#define LEAST_LENGTH 0.0000009999998f

/* Places the helper bones 32 to 43 of a model. Each one starts from its own offset under its parent; its kind then
 * says how to aim it: 1 points at one bone and shares its twist with another, 2 takes over the front axis, 3 is like
 * 1 but twists less when the two bones disagree, and 4 only points. */
void pose_update_helper_bones(int id)
{
    Model *model = &g_fighter_models[id];
    Mtx *base;
    Mtx *node;
    Mtx *target;
    Mtx *from;
    Bone *bone;
    Ik *rule;
    float share;
    float rest;
    float match;
    int i;
    float work[14];
    if (model->bone == 0)
        return;
    bone = &model->bone[32];
    base = model->cur->mtx;
    for (i = HELPERS_FIRST; i < HELPERS_END; i++, bone++) {
        rule = bone->ik;
        if (((unsigned int)rule->kind) > LAST_RULE)
            break;
        math_mtx_rot_zyx_bams(node = &base[i], bone->rot_x, bone->rot_y, bone->rot_z);
        node->x = bone->pos_x / POSITION_SCALE;
        node->y = bone->pos_y / POSITION_SCALE;
        node->z = bone->pos_z / POSITION_SCALE;
        math_mtx_mul(node, &base[bone->parent], node);
        share = rule->rate;
        rest = 1.0f - share;
        target = &base[rule->target];
        from = &base[rule->base];
        switch (rule->kind) {
        case 1:
            if (rule->base < 0) {
                node->right = target->right;
            } else {
                node->right.x = from->x - node->x;
                node->right.y = from->y - node->y;
                node->right.z = from->z - node->z;
                if (math_vec3_normalize(&node->right) < LEAST_LENGTH) {
                    rule->base = -2;
                    node->right = target->right;
                }
            }
            math_vec3_cross(&node->up, &node->front, &node->right);
            math_vec3_normalize(&node->up);
            node->up.x = (node->up.x * rest) + (target->up.x * share);
            node->up.y = (node->up.y * rest) + (target->up.y * share);
            node->up.z = (node->up.z * rest) + (target->up.z * share);
            math_vec3_cross(&node->front, &node->right, &node->up);
            math_vec3_normalize(&node->front);
            math_vec3_cross(&node->up, &node->front, &node->right);
            break;
        case 2:
            ROW(node, 2) = ROW(target, 2);
            math_vec3_cross(&node->up, &node->front, &node->right);
            math_vec3_normalize(&node->up);
            node->up.x = (node->up.x * rest) + (target->up.x * share);
            node->up.y = (node->up.y * rest) + (target->up.y * share);
            node->up.z = (node->up.z * rest) + (target->up.z * share);
            math_vec3_normalize(&node->up);
            math_vec3_cross(&node->right, &node->up, &node->front);
            break;
        case 3:
            if (rule->base < 0) {
                node->right = target->right;
            } else {
                node->right.x = from->x - node->x;
                node->right.y = from->y - node->y;
                node->right.z = from->z - node->z;
                if (math_vec3_normalize(&node->right) < LEAST_LENGTH) {
                    rule->base = -2;
                    node->right = target->right;
                }
            }
            match = ((target->up.x * node->up.x) + (target->up.y * node->up.y)) +
                    (target->up.z * node->up.z);
            if (match < 0.5f) {
                if (match < 0.0f)
                    match = 0.0f;
                else
                    match *= 2.0f;
                rest *= sqrt(match);
                share = 1.0f - rest;
            }
            node->up.x = (node->up.x * rest) + (target->up.x * share);
            node->up.y = (node->up.y * rest) + (target->up.y * share);
            node->up.z = (node->up.z * rest) + (target->up.z * share);
            math_vec3_cross(&node->front, &node->right, &node->up);
            math_vec3_normalize(&node->front);
            math_vec3_cross(&node->up, &node->front, &node->right);
            break;
        case 4:
            if (rule->base < 0) {
                node->right = target->right;
            } else {
                node->right.x = from->x - node->x;
                node->right.y = from->y - node->y;
                node->right.z = from->z - node->z;
                if (math_vec3_normalize(&node->right) < LEAST_LENGTH) {
                    rule->base = -2;
                    node->right = target->right;
                }
            }
            math_vec3_cross(&node->front, &node->right, &node->up);
            math_vec3_normalize(&node->front);
            math_vec3_cross(&node->up, &node->front, &node->right);
            break;
        }
    }
}
