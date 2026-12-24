/* @unit 8c04d000-8c04d4c0 -round=zero -speed */
/* The swinging chain of the nunchaku and the segments of Ivy's whip sword. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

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
    float weapon_morph;
    char unk_02F0[0x5C0C - 0x02F0];
    int side;
    char unk_5C10[0x5C30 - 0x5C10];
    int character;
    char unk_5C34[0x5D40 - 0x5C34];
    int body_parts_character;
    char unk_5D44[0x5DAC - 0x5D44];
    Bone *pose_matrices;
    char unk_5DB0[0x7EAC - 0x5DB0];
    float ground_height;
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

/* Maxi's nunchaku is one long segment, Ivy's whip sword eight. */
#define NUNCHAKU_LENGTH     0.2f
#define NUNCHAKU_GRAVITY    0.02f
#define WHIP_SEGMENT_LENGTH 0.175f
#define WHIP_SEGMENTS       8
#define WHIP_GRAVITY        0.045f
#define FLOOR_MARGIN        0.02f

/* Swings the loose part of a weapon: one segment for Maxi's nunchaku, eight for Ivy's whip sword. While the weapon
 * keeps its solid shape the nodes only follow the bones. Otherwise each node keeps its speed, falls, stops at the
 * floor and is pulled back to the length of a segment; the result is mixed with the pose by "weapon_morph", and the
 * bones are turned to follow the line. */
void weapon_chain_update(Actor *actor)
{
    int count;
    float next_x;
    float seg_len;
    float gap_z;
    float dist_sq;
    float gap_y;
    float gap_x;
    float floor_y;
    float gravity;
    int prev_grounded;
    float seg_len_sq;
    int saved_count;
    float blend;
    float prev_x, prev_y, prev_z;
    float next_y, next_z;
    float vel_x, vel_y, vel_z;
    float over;
    float pull_x, pull_y, pull_z;
    float end_x, end_y, end_z;
    float scale;
    Bone *bone;
    Node *node;
    Vec4 points[10];
    Vec4 tmp;
    Vec4 *point;

    switch (actor->body_parts_character) {
    case SC_CHAR_MAXI:
        count = 1;
        seg_len = NUNCHAKU_LENGTH;
        seg_len_sq = NUNCHAKU_LENGTH * NUNCHAKU_LENGTH;
        gravity = NUNCHAKU_GRAVITY;
        break;
    case SC_CHAR_IVY:
        seg_len = WHIP_SEGMENT_LENGTH;
        count = WHIP_SEGMENTS;
        seg_len_sq = WHIP_SEGMENT_LENGTH * WHIP_SEGMENT_LENGTH;
        gravity = WHIP_GRAVITY;
        break;
    default:
        count = 0;
        break;
    }

    if (count <= 0) {
        return;
    }

    saved_count = count;
    bone = &actor->pose_matrices[96];
    node = g_weapon_chain_work.work[actor->side];
    blend = actor->weapon_morph;

    /* Solid: follow the bones, and remember the speed for when the chain comes loose. */
    if (blend <= 0.0f) {
        while (count-- >= 0) {
            float bone_x, bone_y, bone_z;
            bone_x = bone->t.x;
            node->vel.x = bone_x - node->pos.x;
            bone_y = bone->t.y;
            node->vel.y = bone_y - node->pos.y;
            bone_z = bone->t.z;
            node->vel.z = bone_z - node->pos.z;
            if (0) { node->pos.x = bone_x; node->pos.x = bone_x; node->pos.x = bone_z; } /* SHC regalloc barrier */
            node->pos.x = bone_x;
            node->pos.y = bone_y;
            node->pos.z = bone_z;
            node->force.x = 0.0f;
            node->force.y = 0.0f;
            node->force.z = 0.0f;
            node++;
            bone++;
        }
        node->vel.x = (node - 1)->vel.x;
        node->vel.y = (node - 1)->vel.y;
        node->vel.z = (node - 1)->vel.z;
        { float length = seg_len;
        node->pos.x = (bone - 1)->x.x * length + (bone - 1)->t.x;
        node->pos.y = (bone - 1)->t.y + (bone - 1)->x.y * length;
        node->pos.z = (bone - 1)->t.z + (bone - 1)->x.z * length; }
        node->force.x = 0.0f;
        node->force.y = 0.0f;
        node->force.z = 0.0f;
        return;
    }

    point = points;
    /* Loose: walk down the chain from the hand. On the ground it loses its speed faster. */
    floor_y = actor->ground_height + FLOOR_MARGIN;
    node->pos.x = prev_x = bone->t.x;
    node->pos.y = prev_y = bone->t.y;
    node->pos.z = prev_z = bone->t.z;
    prev_grounded = g_weapon_chain_work.grounded[actor->side];
    g_weapon_chain_work.grounded[actor->side] = 0;

    while (bone++, node++, count-- >= 0) {
        float sum_x, sum_y, sum_z;
        sum_x = node->force.x + node->vel.x;
        sum_y = node->force.y + node->vel.y;
        sum_z = node->force.z + node->vel.z;
        if (0) { node->pos.x = sum_x; } /* SHC regalloc barrier */
        if (!prev_grounded) {
            vel_x = (sum_x * 13.0f) / 16.0f;
            vel_y = (sum_y * 13.0f) / 16.0f;
            vel_z = (sum_z * 13.0f) / 16.0f;
        } else {
            vel_x = (sum_x * 5.0f) / 8.0f;
            vel_y = (sum_y * 5.0f) / 8.0f;
            vel_z = (sum_z * 5.0f) / 8.0f;
        }
        next_x = node->pos.x + vel_x;
        next_y = node->pos.y + vel_y;
        next_z = node->pos.z + vel_z;
        if (next_y <= floor_y) {
            if (count >= 0) {
                g_weapon_chain_work.grounded[actor->side] = 1;
            }
            next_y = floor_y;
        }
        /* SHC regalloc barrier */
        if (0) { float _q0; float _q1; float _q2; float _q3; float _q4; _q0 = tmp.x; tmp.x = _q0 + _q0; _q1 = tmp.x; tmp.x = _q1 + _q1; _q2 = tmp.x; tmp.x = _q2 + _q2; _q3 = tmp.x; tmp.x = _q3 + _q3; _q4 = tmp.x; tmp.x = _q4 + _q4; node->pos.x = vel_y; node->pos.x = vel_y; node->pos.x = vel_y; node->pos.x = vel_z; node->pos.x = vel_z; node->pos.x = prev_y; node->pos.x = prev_y; node->pos.x = next_y; node->pos.x = next_y; node->pos.x = blend; } /* SHC regalloc barrier */
        node->vel.x = vel_x;
        node->vel.y = vel_y;
        node->vel.z = vel_z;
        gap_x = prev_x - next_x;
        gap_y = prev_y - next_y;
        gap_z = prev_z - next_z;
        dist_sq = vec3_len_sq(gap_x, gap_y, gap_z);
        if (dist_sq >= seg_len_sq) {
            /* SHC regalloc barrier */
            if (0) { node->pos.x = gap_z; node->pos.x = gap_z; node->pos.x = dist_sq; node->pos.x = gap_y; } /* SHC regalloc barrier */
            math_vec3_store_normalized(&tmp, gap_x, gap_y, gap_z);
            over = sqrtf(dist_sq) - seg_len;
            pull_x = tmp.x * over;
            pull_y = tmp.y * over;
            if (0) { tmp.x = over; tmp.x = pull_x; } /* SHC regalloc barrier */
            pull_z = tmp.z * over;
            node->force.x = pull_x;
            node->force.y = pull_y - gravity;
            node->force.z = pull_z;
            next_x += pull_x;
            next_y += pull_y;
            next_z = next_z + pull_z;
        } else {
            node->force.x = 0.0f;
            node->force.y = -gravity;
            node->force.z = 0.0f;
        }
        if (count >= 0) {
            point->x = bone->t.x = bone->t.x + (next_x - bone->t.x) * blend;
            point->y = bone->t.y = bone->t.y + (next_y - bone->t.y) * blend;
            point->z = bone->t.z = bone->t.z + (next_z - bone->t.z) * blend;
            prev_z = next_z;
        } else {
            end_x = (bone - 1)->t.x + (bone - 1)->x.x * seg_len;
            end_y = (bone - 1)->t.y + (bone - 1)->x.y * seg_len;
            end_z = (bone - 1)->t.z + (bone - 1)->x.z * seg_len;
            point->x = bone->t.x = end_x + (next_x - end_x) * blend;
            point->y = bone->t.y = end_y + (next_y - end_y) * blend;
            point->z = bone->t.z = end_z + (next_z - end_z) * blend;
            prev_z = next_z;
        }
        point++;
        prev_y = next_y;
        prev_x = next_x;
        node->pos.x = prev_x;
        node->pos.y = prev_y;
        node->pos.z = prev_z;
    }

    point = points;
    /* Turn each bone towards the next point. */
    scale = g_character_size_weapon_scales[actor->character].scale;
    count = saved_count;
    bone = &actor->pose_matrices[97];
    while (--count >= 0) {
        float dir_x = point[1].x - point[0].x;
        float dir_y = point[1].y - point[0].y;
        float dir_z = point[1].z - point[0].z;
        math_vec3_to_angles(&tmp, dir_x, dir_y, dir_z);
        math_mtx_rot_zyx(bone, 0.25f, tmp.y, tmp.z);
        math_mtx_scale_axes(bone, scale);
        point++;
        bone++;
    }
    /* SHC regalloc barrier */
    if (0) { float _e0; float _e1; _e0 = tmp.x; tmp.x = _e0 + _e0; _e1 = tmp.x; tmp.x = _e1 + _e1; math_vec3_to_angles(&tmp, 0.25f, 0.25f, 0.25f); math_vec3_to_angles(&tmp, 0.25f, 0.25f, 0.25f); math_vec3_to_angles(&tmp, 0.25f, 0.25f, 0.25f); math_mtx_rot_zyx((Bone *)&tmp, 0.25f, 0.25f, 0.25f); math_mtx_rot_zyx((Bone *)&tmp, 0.25f, 0.25f, 0.25f); math_mtx_scale_axes((Bone *)&tmp, 0.25f); } /* SHC regalloc barrier */
}
