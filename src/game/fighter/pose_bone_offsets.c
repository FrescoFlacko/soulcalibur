/* @unit 8c042bc0-8c042ec0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    int count;
    int relocated;
    int unk_08;
    int ofs[1];
} Pack;
typedef struct { char unk_00[0x18]; short x, y, z; short unk_1E; } Key;
typedef struct { char unk_00[12]; Key *key; } Set;
typedef struct { char unk_0000[0x5C0C]; int side; char unk_5C10[0x5D9C - 0x5C10]; Set *set; } Body;
extern Vec4 g_pose_bone_offsets[2][18];
extern short k_default_bone_offsets[54];

/* x*x + y*y + z*z in one fipr. SHC only emits fipr fv4,fv0, never fv4,fv4. */
#pragma inline_asm(length_sq)
static float length_sq(float x, float y, float z)
{
    FLDI0 FR7
    FIPR FV4,FV4
    FMOV FR7,FR0
}

void pose_init_bone_offsets(Body *b)
{
    Vec4 *v = g_pose_bone_offsets[b->side];
    Key *k = b->set->key;
    int i;

    for (i = 0; i < 18; i++) {
        float x, y, z;
        v->x = x = k->x / 16000.0f;
        v->y = y = k->y / 16000.0f;
        v->z = z = k->z / 16000.0f;
        v->w = sqrtf(length_sq(x, y, z));
        v++;
        k++;
    }
}

void pose_init_default_bone_offsets(Body *b)
{
    Vec4 *v = g_pose_bone_offsets[b->side];
    int i;

    for (i = 0; i < 54; i += 3) {
        float x, y, z;
        v->x = x = k_default_bone_offsets[i] / 1000.0f;
        v->y = y = k_default_bone_offsets[i + 1] / 1000.0f;
        v->z = z = k_default_bone_offsets[i + 2] / 1000.0f;
        v->w = sqrtf(length_sq(x, y, z));
        v++;
    }
}

void motion_relocate_pack(Pack *pack)
{
    int n;
    int *ofs;

    if (pack->relocated == 0) {
        n = pack->count;
        ofs = pack->ofs;
        while (n-- > 0)
            *ofs++ += (int)pack;
        pack->relocated = 1;
    }
}

int motion_unused_zero_stub_first(void)
{
    return 0;
}

int motion_unused_zero_stub_second(void)
{
    return 0;
}

int motion_unused_zero_stub_third(void)
{
    return 0;
}

int motion_unused_zero_stub_fourth(void)
{
    return 0;
}

int motion_get_pack_count(Pack *pack)
{
    return pack->count;
}

int motion_get_frame_count(Pack *pack, int no)
{
    return *(unsigned short *)pack->ofs[no];
}

/* The 32-bit value at byte 8 of record no; records may be only 2-byte aligned. */
int motion_get_flags(Pack *pack, int no)
{
    int v;

    if (pack) {
        int p = pack->ofs[no];
        p += 8;
        while (0) ; /* SHC regalloc barrier */
        if (p & 3)
            v = ((unsigned short *)p)[0] | ((unsigned short *)p)[1] << 16;
        else
            v = *(int *)p;
    } else
        v = 0;
    return v;
}
