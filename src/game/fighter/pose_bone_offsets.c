/* @unit 8c042bc0-8c042ec0 -round=zero -speed */
/* Bone lengths per character, and access to the records of a motion pack. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int count;
    int relocated;
    int unk_08;
    int ofs[1];
} Pack;
typedef struct { char unk_00[0x18]; short x, y, z; short unk_1E; } Key;
typedef struct { char unk_00[12]; Key *key; } Set;
typedef struct { char unk_0000[0x5C0C]; int side; char unk_5C10[0x5D9C - 0x5C10]; Set *model; } Body;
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

#define POSITION_SCALE     16000.0f
#define POSED_BONES        18
#define DEFAULT_OFFSETS    54
#define OFFSET_FLOATS      3
#define ENTRY_FLAGS_OFFSET 8
#define ALIGN_MASK         3

void pose_init_bone_offsets(Body *body)
{
    Vec4 *offset = g_pose_bone_offsets[body->side];
    Key *k = body->model->key;
    int i;

    for (i = 0; i < POSED_BONES; i++) {
        float x, y, z;
        offset->x = x = k->x / POSITION_SCALE;
        offset->y = y = k->y / POSITION_SCALE;
        offset->z = z = k->z / POSITION_SCALE;
        offset->w = sqrtf(length_sq(x, y, z));
        offset++;
        k++;
    }
}

void pose_init_default_bone_offsets(Body *body)
{
    Vec4 *offset = g_pose_bone_offsets[body->side];
    int i;

    for (i = 0; i < DEFAULT_OFFSETS; i += OFFSET_FLOATS) {
        float x, y, z;
        offset->x = x = k_default_bone_offsets[i] / SC_MILLI;
        offset->y = y = k_default_bone_offsets[i + 1] / SC_MILLI;
        offset->z = z = k_default_bone_offsets[i + 2] / SC_MILLI;
        offset->w = sqrtf(length_sq(x, y, z));
        offset++;
    }
}

void motion_relocate_pack(Pack *pack)
{
    int left;
    int *ofs;

    if (pack->relocated == 0) {
        left = pack->count;
        ofs = pack->ofs;
        while (left-- > 0)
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
    int flags;

    if (pack) {
        int p = pack->ofs[no];
        p += ENTRY_FLAGS_OFFSET;
        while (0) ; /* SHC regalloc barrier */
        if (p & ALIGN_MASK)
            flags = ((unsigned short *)p)[0] | ((unsigned short *)p)[1] << 16;
        else
            flags = *(int *)p;
    } else
        flags = 0;
    return flags;
}
