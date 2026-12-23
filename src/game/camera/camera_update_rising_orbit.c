/* @unit 8c0c3c0c-8c0c3d00 -round=zero -speed */
/* 8c0c2910-8c0cd100: the camera, the memory card screen and other shared state of the match. */
#ifndef W3_B7_H
#define W3_B7_H

#include "game/raw_access.h"

typedef struct {
    int mode;                    /* camera mode */
    int frame;                    /* frames in this mode */
    int unk_008;
    char pad_00C[0x48 - 0x0C];
    float x, y, z;                  /* 048 */
    int unk_054;
    float distance;
    float unk_05C;
    float unk_060;
    int unk_064;
    float pitch, unk_06C, unk_070;
    float unk_074;
    int unk_078;
    float yaw;
    float unk_080;
    float blend_rate, unk_088, unk_08C;
    char pad_090[0xA4 - 0x90];
    int unk_0A4;
    float unk_0A8;
    int unk_0AC;
    int unk_0B0;
    int unk_0B4;
    char pad_0B8[0xEC - 0xB8];
    float unk_0EC, unk_0F0, unk_0F4;
    int unk_0F8;
    float unk_0FC, unk_100, unk_104;
    char pad_108[0x13C - 0x108];
    float unk_13C, unk_140, unk_144;
} Camera;

typedef struct {
    struct Fighter *unk_000;
    int unk_004[3];
    unsigned int length;            /* 010 */
    int unk_014;
    int unk_018;
    int unk_01C;
    float unk_020, unk_024, unk_028;
    int active;                     /* 02C */
    int unk_030;
    int unk_034;
    int unk_038;
    int unk_03C;
    int unk_040;
    float unk_044, unk_048, unk_04C;
    int unk_050;
    float x, y, z;                  /* 054 */
    int unk_060[2];
    float from_x, from_y, from_z;   /* 068 */
    int unk_074[5];
    float from_058, from_068, from_07C, from_0A8;   /* 088 */
    int unk_098;
    float unk_09C, unk_0A0;
    char pad_0A4[0xC8 - 0xA4];
    int unk_0C8;
    char pad_0CC[0x110 - 0xCC];
    signed char track_count;
    float track_scale;
} CameraMove;

typedef struct {
    char pad_000[0x1D4];
    Mtx *bone;
} FighterModel;

typedef struct Fighter {
    char pad_0000[0x280];
    float unk_0280;
    char pad_0284[0x3B00 - 0x284];
    int unk_3B00;
    char pad_3B04[0x5B24 - 0x3B04];
    Vec4 unk_5B24[8];
    char pad_5BA4[0x5C0C - 0x5BA4];
    int side;                       /* 5C0C */
    char pad_5C10[0x5C30 - 0x5C10];
    int unk_5C30;
    char pad_5C34[0x5D38 - 0x5C34];
    struct Fighter *opponent;       /* 5D38 */
    char pad_5D3C[0x5D9C - 0x5D3C];
    FighterModel *unk_5D9C;
    char pad_5DA0[0x5DAC - 0x5DA0];
    Mtx *unk_5DAC;
    Mtx *unk_5DB0;
    Mtx *unk_5DB4;
    Mtx *unk_5DB8;
    char pad_5DBC[0x78BC - 0x5DBC];
    float px, py, pz;               /* 78BC */
    char pad_78C8[0x78F4 - 0x78C8];
    float rx, ry, rz;               /* 78F4 */
    char pad_7900[0x7C58 - 0x7900];
    int unk_7C58;
    char pad_7C5C[0x7C90 - 0x7C5C];
    int unk_7C90;
    char pad_7C94[0x7EA0 - 0x7C94];
    float unk_7EA0;
    char pad_7EA4[0x7EF0 - 0x7EA4];
    float unk_7EF0, unk_7EF4, unk_7EF8;
    char pad_7EFC[0x8028 - 0x7EFC];
    float unk_8028, unk_802C, unk_8030;
    char pad_8034[4];
    float unk_8038, unk_803C, unk_8040;
    char pad_8044[4];
    float unk_8048;
    char pad_804C[0x86DC - 0x804C];
} Fighter;

extern Camera g_camera_state;
extern CameraMove g_camera_move;

#endif


extern short *g_stage_center_point;
extern char *g_work_ram;
extern signed char *g_camera_intro_tracks;
extern void mem_copy_aligned(char *to, char *from, int size);


void camera_update_rising_orbit(void)
{
    short *at = g_stage_center_point;
    Camera *cam = &g_camera_state;

    cam->x = at[0];
    cam->y = 0.0f;
    cam->z = at[1];
    cam->pitch = cam->frame * 0.004f - 0.6f;
    cam->yaw = cam->frame * 32;
    cam->distance = -(cam->frame * 0.048f) + 1.2f;
    cam->blend_rate += 0.2f;
    if (cam->frame >= 120)
        cam->mode = 2;
}

void camera_load_round_intro_tracks(char *from, int unused, unsigned int size)
{
    register signed char *p;
    char *q = from;
    mem_copy_aligned(((struct X { char h[0x93B2A0]; char t[4]; } *)g_work_ram)->t, q, size);
    g_camera_intro_tracks = (signed char *)((struct Y { char h[0x93B2A0]; char t[4]; } *)g_work_ram)->t;
 p = g_camera_intro_tracks;
    g_camera_move.track_count = *p;
    g_camera_move.track_scale = 1.0f;
}
