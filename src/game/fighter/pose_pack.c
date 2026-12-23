/* @unit 8c046e20-8c047260 -round=zero -speed */

typedef struct { float m[3][4], x, y, z, w; } Matrix;
typedef struct { short turn[6]; float x, y, z; } PackedBody;
typedef struct { short turn[6], x, y, z; } PackedJoint;
typedef struct { float unk_00, scale, scale2; } JointScale;
typedef struct {
    char pad_0000[0x5C30];
    int weapon;                         /* 0x5C30 */
    char pad_5C34[0xF4];
    int character;                      /* 0x5D28 */
    char pad_5D2C[0x80];
    Matrix *joints;                     /* 0x5DAC */
} Fighter;

extern char k_weapon_joint_counts[];
extern JointScale k_packed_weapon_rotation_scales[];

/* Packs the pose of a fighter into 16-bit numbers. */
void pose_pack_snapshot(Fighter *f, PackedBody *to)
{
    Matrix *m = f->joints + 2;
    PackedJoint *part = (PackedJoint *)(to + 1);
    float x, y, z, scale;
    int count, weapon;
    JointScale *table;

    (void)&weapon;
    to->x = x = m->x;
    to->y = y = m->y;
    to->z = z = m->z;
    to->turn[0] = m->m[0][0] * 8192.0f;
    to->turn[1] = m->m[0][1] * 8192.0f;
    to->turn[2] = m->m[0][2] * 8192.0f;
    to->turn[3] = m->m[1][0] * 8192.0f;
    to->turn[4] = m->m[1][1] * 8192.0f;
    to->turn[5] = m->m[1][2] * 8192.0f;
    m++;
    if (0) to->x = x; /* SHC regalloc barrier */
    count = 17;
    for (; count > 0; count--) {
        part->x = (m->x - x) * 4000.0f;
        part->y = (m->y - y) * 4000.0f;
        part->z = (m->z - z) * 4000.0f;
        part->turn[0] = m->m[0][0] * 8192.0f;
        part->turn[1] = m->m[0][1] * 8192.0f;
        part->turn[2] = m->m[0][2] * 8192.0f;
        part->turn[3] = m->m[1][0] * 8192.0f;
        part->turn[4] = m->m[1][1] * 8192.0f;
        part->turn[5] = m->m[1][2] * 8192.0f;
        m++;
        part++;
    }
    m = f->joints + 96;
    count = *(k_weapon_joint_counts + f->character - 1);
    table = k_packed_weapon_rotation_scales;
    switch (weapon = f->weapon) {
    case 16:
        table--;
        scale = (f->character + table)->scale;
        break;
    case 19:
        table--;
        scale = (f->character + table)->scale2;
        break;
    default:
        table--;
        scale = (weapon + table)->scale2;
        break;
    }
    if (0) count = 0; /* SHC regalloc barrier */
    for (; count > 0; count--) {
        part->x = (m->x - x) * 4000.0f;
        part->y = (m->y - y) * 4000.0f;
        part->z = (m->z - z) * 4000.0f;
        part->turn[0] = m->m[0][0] * scale;
        part->turn[1] = m->m[0][1] * scale;
        part->turn[2] = m->m[0][2] * scale;
        part->turn[3] = m->m[1][0] * scale;
        part->turn[4] = m->m[1][1] * scale;
        part->turn[5] = m->m[1][2] * scale;
        m++;
        part++;
    }
}
