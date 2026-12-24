/* @unit 8c046e20-8c047260 -round=zero -speed */
/* Packs a fighter's pose into 16-bit numbers for replays. */
#include "game/sc_gameplay_defs.h"

typedef struct {
    float m[3][4], x, y, z, w;
} Matrix;
typedef struct {
    short turn[6];
    float x, y, z;
} PackedBody;
typedef struct {
    short turn[6], x, y, z;
} PackedJoint;
typedef struct {
    float unk_00, scale, scale2;
} JointScale;
typedef struct {
    char pad_0000[0x5C30];
    int character; /* 0x5C30 */
    char pad_5C34[0xF4];
    int style; /* 0x5D28 */
    char pad_5D2C[0x80];
    Matrix *pose_matrices; /* 0x5DAC */
} Fighter;

extern char k_weapon_joint_counts[];
extern JointScale k_packed_weapon_rotation_scales[];

/* A recorded pose: axes in 8192nds, positions in quarters of a thousandth. */
#define AXIS_SCALE 8192.0f
#define POSITION_SCALE 4000.0f
#define BODY_PARTS 17
#define FIRST_PART_NODE 96

/* Packs the pose of a fighter into 16-bit numbers. */
void pose_pack_snapshot(Fighter *f, PackedBody *to)
{
    Matrix *node = f->pose_matrices + 2;
    PackedJoint *part = (PackedJoint *)(to + 1);
    float x, y, z, scale;
    int count, weapon;
    JointScale *table;

    (void)&weapon;
    to->x = x = node->x;
    to->y = y = node->y;
    to->z = z = node->z;
    to->turn[0] = node->m[0][0] * AXIS_SCALE;
    to->turn[1] = node->m[0][1] * AXIS_SCALE;
    to->turn[2] = node->m[0][2] * AXIS_SCALE;
    to->turn[3] = node->m[1][0] * AXIS_SCALE;
    to->turn[4] = node->m[1][1] * AXIS_SCALE;
    to->turn[5] = node->m[1][2] * AXIS_SCALE;
    node++;
    if (0)
        to->x = x; /* SHC regalloc barrier */
    count = BODY_PARTS;
    for (; count > 0; count--) {
        part->x = (node->x - x) * POSITION_SCALE;
        part->y = (node->y - y) * POSITION_SCALE;
        part->z = (node->z - z) * POSITION_SCALE;
        part->turn[0] = node->m[0][0] * AXIS_SCALE;
        part->turn[1] = node->m[0][1] * AXIS_SCALE;
        part->turn[2] = node->m[0][2] * AXIS_SCALE;
        part->turn[3] = node->m[1][0] * AXIS_SCALE;
        part->turn[4] = node->m[1][1] * AXIS_SCALE;
        part->turn[5] = node->m[1][2] * AXIS_SCALE;
        node++;
        part++;
    }
    node = f->pose_matrices + FIRST_PART_NODE;
    count = *(k_weapon_joint_counts + f->style - 1);
    table = k_packed_weapon_rotation_scales;
    switch (weapon = f->character) {
    case SC_CHAR_EDGE_MASTER:
        table--;
        scale = (f->style + table)->scale;
        break;
    case SC_CHAR_INFERNO:
        table--;
        scale = (f->style + table)->scale2;
        break;
    default:
        table--;
        scale = (weapon + table)->scale2;
        break;
    }
    if (0)
        count = 0; /* SHC regalloc barrier */
    for (; count > 0; count--) {
        part->x = (node->x - x) * POSITION_SCALE;
        part->y = (node->y - y) * POSITION_SCALE;
        part->z = (node->z - z) * POSITION_SCALE;
        part->turn[0] = node->m[0][0] * scale;
        part->turn[1] = node->m[0][1] * scale;
        part->turn[2] = node->m[0][2] * scale;
        part->turn[3] = node->m[1][0] * scale;
        part->turn[4] = node->m[1][1] * scale;
        part->turn[5] = node->m[1][2] * scale;
        node++;
        part++;
    }
}
