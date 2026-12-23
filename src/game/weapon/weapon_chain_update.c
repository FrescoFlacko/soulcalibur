/* @unit 8c04d000-8c04d4c0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    Vec4 x, y, z, t;
} Bone;

typedef struct {
    Vec3 pos;
    Vec3 vel;
    Vec3 force;
} Node;

typedef struct {
    float scale;
    float unk_04;
    float unk_08;
} CharScale;

typedef struct {
    char unk_0000[0x02EC];
    float blend;
    char unk_02F0[0x5C0C - 0x02F0];
    int side;
    char unk_5C10[0x5C30 - 0x5C10];
    int char_id;
    char unk_5C34[0x5D40 - 0x5C34];
    int kind;
    char unk_5D44[0x5DAC - 0x5D44];
    Bone *bones;
    char unk_5DB0[0x7EAC - 0x5DB0];
    float ground_y;
} Actor;

extern struct {
    int grounded[2];
    Node *work[2];
} g_weapon_chain_work;

extern CharScale g_character_size_weapon_scales[];
extern void math_vec3_store_normalized(Vec4 *out, float x, float y, float z);
extern void math_vec3_to_angles(Vec4 *out, float x, float y, float z);
extern void math_mtx_rot_zyx(Bone *m, float x, float y, float z);
extern void math_mtx_scale_axes(Bone *m, float s);

#pragma inline_asm(vec3_len_sq)
static float vec3_len_sq(float x, float y, float z)
{
    FLDI0 FR7
    FIPR FV4,FV4
    FMOV FR7,FR0
    NOP
}

void weapon_chain_update(Actor *a)
{
    int count;
    float tx;
    float seg_len;
    float dz;
    float dist_sq;
    float dy;
    float dx;
    float floor_y;
    float gravity;
    int prev_grounded;
    float seg_len_sq;
    int saved_count;
    float blend;
    float px, py, pz;
    float ty, tz;
    float vx, vy, vz;
    float over;
    float fx, fy, fz;
    float ex, ey, ez;
    float scale;
    Bone *bone;
    Node *node;
    Vec4 pts[10];
    Vec4 tmp;
    Vec4 *pt;

    switch (a->kind) {
    case 4:
        count = 1;
        seg_len = 0.2f;
        seg_len_sq = 0.2f * 0.2f;
        gravity = 0.02f;
        break;
    case 11:
        seg_len = 0.175f;
        count = 8;
        seg_len_sq = 0.175f * 0.175f;
        gravity = 0.045f;
        break;
    default:
        count = 0;
        break;
    }

    if (count <= 0) {
        return;
    }

    saved_count = count;
    bone = &a->bones[96];
    node = g_weapon_chain_work.work[a->side];
    blend = a->blend;

    if (blend <= 0.0f) {
        while (count-- >= 0) {
            float bx, by, bz;
            bx = bone->t.x;
            node->vel.x = bx - node->pos.x;
            by = bone->t.y;
            node->vel.y = by - node->pos.y;
            bz = bone->t.z;
            node->vel.z = bz - node->pos.z;
            if (0) { node->pos.x = bx; node->pos.x = bx; node->pos.x = bz; } /* SHC regalloc barrier */
            node->pos.x = bx;
            node->pos.y = by;
            node->pos.z = bz;
            node->force.x = 0.0f;
            node->force.y = 0.0f;
            node->force.z = 0.0f;
            node++;
            bone++;
        }
        node->vel.x = (node - 1)->vel.x;
        node->vel.y = (node - 1)->vel.y;
        node->vel.z = (node - 1)->vel.z;
        { float l = seg_len;
        node->pos.x = (bone - 1)->x.x * l + (bone - 1)->t.x;
        node->pos.y = (bone - 1)->t.y + (bone - 1)->x.y * l;
        node->pos.z = (bone - 1)->t.z + (bone - 1)->x.z * l; }
        node->force.x = 0.0f;
        node->force.y = 0.0f;
        node->force.z = 0.0f;
        return;
    }

    pt = pts;
    floor_y = a->ground_y + 0.02f;
    node->pos.x = px = bone->t.x;
    node->pos.y = py = bone->t.y;
    node->pos.z = pz = bone->t.z;
    prev_grounded = g_weapon_chain_work.grounded[a->side];
    g_weapon_chain_work.grounded[a->side] = 0;

    while (bone++, node++, count-- >= 0) {
        float ax, ay, az;
        ax = node->force.x + node->vel.x;
        ay = node->force.y + node->vel.y;
        az = node->force.z + node->vel.z;
        if (0) { node->pos.x = ax; } /* SHC regalloc barrier */
        if (!prev_grounded) {
            vx = (ax * 13.0f) / 16.0f;
            vy = (ay * 13.0f) / 16.0f;
            vz = (az * 13.0f) / 16.0f;
        } else {
            vx = (ax * 5.0f) / 8.0f;
            vy = (ay * 5.0f) / 8.0f;
            vz = (az * 5.0f) / 8.0f;
        }
        tx = node->pos.x + vx;
        ty = node->pos.y + vy;
        tz = node->pos.z + vz;
        if (ty <= floor_y) {
            if (count >= 0) {
                g_weapon_chain_work.grounded[a->side] = 1;
            }
            ty = floor_y;
        }
        /* SHC regalloc barrier */
        if (0) { float _q0; float _q1; float _q2; float _q3; float _q4; _q0 = tmp.x; tmp.x = _q0 + _q0; _q1 = tmp.x; tmp.x = _q1 + _q1; _q2 = tmp.x; tmp.x = _q2 + _q2; _q3 = tmp.x; tmp.x = _q3 + _q3; _q4 = tmp.x; tmp.x = _q4 + _q4; node->pos.x = vy; node->pos.x = vy; node->pos.x = vy; node->pos.x = vz; node->pos.x = vz; node->pos.x = py; node->pos.x = py; node->pos.x = ty; node->pos.x = ty; node->pos.x = blend; }
        node->vel.x = vx;
        node->vel.y = vy;
        node->vel.z = vz;
        dx = px - tx;
        dy = py - ty;
        dz = pz - tz;
        dist_sq = vec3_len_sq(dx, dy, dz);
        if (dist_sq >= seg_len_sq) {
            /* SHC regalloc barrier */
            if (0) { node->pos.x = dz; node->pos.x = dz; node->pos.x = dist_sq; node->pos.x = dy; }
            math_vec3_store_normalized(&tmp, dx, dy, dz);
            over = sqrtf(dist_sq) - seg_len;
            fx = tmp.x * over;
            fy = tmp.y * over;
            if (0) { tmp.x = over; tmp.x = fx; } /* SHC regalloc barrier */
            fz = tmp.z * over;
            node->force.x = fx;
            node->force.y = fy - gravity;
            node->force.z = fz;
            tx += fx;
            ty += fy;
            tz = tz + fz;
        } else {
            node->force.x = 0.0f;
            node->force.y = -gravity;
            node->force.z = 0.0f;
        }
        if (count >= 0) {
            pt->x = bone->t.x = bone->t.x + (tx - bone->t.x) * blend;
            pt->y = bone->t.y = bone->t.y + (ty - bone->t.y) * blend;
            pt->z = bone->t.z = bone->t.z + (tz - bone->t.z) * blend;
            pz = tz;
        } else {
            ex = (bone - 1)->t.x + (bone - 1)->x.x * seg_len;
            ey = (bone - 1)->t.y + (bone - 1)->x.y * seg_len;
            ez = (bone - 1)->t.z + (bone - 1)->x.z * seg_len;
            pt->x = bone->t.x = ex + (tx - ex) * blend;
            pt->y = bone->t.y = ey + (ty - ey) * blend;
            pt->z = bone->t.z = ez + (tz - ez) * blend;
            pz = tz;
        }
        pt++;
        py = ty;
        px = tx;
        node->pos.x = px;
        node->pos.y = py;
        node->pos.z = pz;
    }

    pt = pts;
    scale = g_character_size_weapon_scales[a->char_id].scale;
    count = saved_count;
    bone = &a->bones[97];
    while (--count >= 0) {
        float gx = pt[1].x - pt[0].x;
        float gy = pt[1].y - pt[0].y;
        float gz = pt[1].z - pt[0].z;
        math_vec3_to_angles(&tmp, gx, gy, gz);
        math_mtx_rot_zyx(bone, 0.25f, tmp.y, tmp.z);
        math_mtx_scale_axes(bone, scale);
        pt++;
        bone++;
    }
    /* SHC regalloc barrier */
    if (0) { float _e0; float _e1; _e0 = tmp.x; tmp.x = _e0 + _e0; _e1 = tmp.x; tmp.x = _e1 + _e1; math_vec3_to_angles(&tmp, 0.25f, 0.25f, 0.25f); math_vec3_to_angles(&tmp, 0.25f, 0.25f, 0.25f); math_vec3_to_angles(&tmp, 0.25f, 0.25f, 0.25f); math_mtx_rot_zyx((Bone *)&tmp, 0.25f, 0.25f, 0.25f); math_mtx_rot_zyx((Bone *)&tmp, 0.25f, 0.25f, 0.25f); math_mtx_scale_axes((Bone *)&tmp, 0.25f); }
}
