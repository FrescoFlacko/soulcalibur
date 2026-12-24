/* @unit 8c0c3c0c-8c0c3d00 -round=zero -speed */
/* Camera that circles and rises around the stage's center for 120 frames; also loads the round intro's camera tracks. */
#ifndef W3_B7_H
#define W3_B7_H

#include "game/raw_access.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int mode; /* camera mode */
    int mode_time; /* frames in this mode */
    int unk_008;
    char pad_00C[0x48 - 0x0C];
    float target_x, target_y, target_z; /* 048 */
    int unk_054;
    float distance;
    float min_distance;
    float max_distance;
    int distance_speed;
    float pitch, min_pitch, max_pitch;
    float pitch_speed;
    int stay_above_floor;
    float yaw;
    float yaw_speed;
    float ease_rate, angle_ease_rate, position_ease_rate;
    char pad_090[0xA4 - 0x90];
    int last_mode;
    float roll;
    int unk_0AC;
    int input_side;
    int input_locked;
    char pad_0B8[0xEC - 0xB8];
    float smooth_pitch, smooth_yaw, smooth_roll;
    int unk_0F8;
    float view_pitch, view_yaw, view_roll;
    char pad_108[0x13C - 0x108];
    float eye_x, eye_y, eye_z;
} Camera;

typedef struct {
    struct Fighter *unk_000;
    int unk_004[3];
    unsigned int length; /* 010 */
    int unk_014;
    int unk_018;
    int unk_01C;
    float unk_020, unk_024, unk_028;
    int active; /* 02C */
    int unk_030;
    int unk_034;
    int unk_038;
    int unk_03C;
    int unk_040;
    float unk_044, unk_048, unk_04C;
    int unk_050;
    float x, y, z; /* 054 */
    int unk_060[2];
    float from_x, from_y, from_z; /* 068 */
    int unk_074[5];
    float from_058, from_068, from_07C, from_0A8; /* 088 */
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
    float edge_distance;
    char pad_0284[0x3B00 - 0x284];
    int unk_3B00;
    char pad_3B04[0x5B24 - 0x3B04];
    Vec4 unk_5B24[8];
    char pad_5BA4[0x5C0C - 0x5BA4];
    int side; /* 5C0C */
    char pad_5C10[0x5C30 - 0x5C10];
    int character;
    char pad_5C34[0x5D38 - 0x5C34];
    struct Fighter *opponent; /* 5D38 */
    char pad_5D3C[0x5D9C - 0x5D3C];
    FighterModel *model;
    char pad_5DA0[0x5DAC - 0x5DA0];
    Mtx *pose_matrices;
    Mtx *root_matrix;
    Mtx *last_pose_matrices;
    Mtx *last_root_matrix;
    char pad_5DBC[0x78BC - 0x5DBC];
    float pos_x, pos_y, pos_z; /* 78BC */
    char pad_78C8[0x78F4 - 0x78C8];
    float pitch, angle, roll; /* 78F4 */
    char pad_7900[0x7C58 - 0x7900];
    int reaction;
    char pad_7C5C[0x7C90 - 0x7C5C];
    int attack_phase;
    char pad_7C94[0x7EA0 - 0x7C94];
    float smooth_edge_distance;
    char pad_7EA4[0x7EF0 - 0x7EA4];
    float look_x, look_y, look_z;
    char pad_7EFC[0x8028 - 0x7EFC];
    float camera_anchor_x, camera_anchor_y, camera_anchor_z;
    char pad_8034[4];
    float unk_8038, unk_803C, unk_8040;
    char pad_8044[4];
    float camera_follow_rate;
    char pad_804C[0x86DC - 0x804C];
} Fighter;

extern Camera g_camera_state;
extern CameraMove g_camera_move;

#endif


extern short *g_stage_center_point;
extern char *g_work_ram;
extern signed char *g_camera_intro_tracks;
extern void mem_copy_aligned(char *to, char *from, int size);


#define RISE_PITCH_STEP 0.004f
#define RISE_START_PITCH 0.6f
#define RISE_YAW_STEP 32
#define RISE_DISTANCE_STEP 0.048f
#define RISE_START_DISTANCE 1.2f
#define RISE_EASE_GAIN 0.2f
#define RISE_FRAMES 120

void camera_update_rising_orbit(void)
{
    short *at = g_stage_center_point;
    Camera *cam = &g_camera_state;

    cam->target_x = at[0];
    cam->target_y = 0.0f;
    cam->target_z = at[1];
    cam->pitch = cam->mode_time * RISE_PITCH_STEP - RISE_START_PITCH;
    cam->yaw = cam->mode_time * RISE_YAW_STEP;
    cam->distance = -(cam->mode_time * RISE_DISTANCE_STEP) + RISE_START_DISTANCE;
    cam->ease_rate += RISE_EASE_GAIN;
    if (cam->mode_time >= RISE_FRAMES)
        cam->mode = SC_CAM_BATTLE;
}

void camera_load_round_intro_tracks(char *from, int unused, unsigned int size)
{
    register signed char *p;
    char *q = from;
    mem_copy_aligned(((struct X {
                         char h[0x93B2A0];
                         char t[4];
                     } *)g_work_ram)
                         ->t,
                     q, size);
    g_camera_intro_tracks = (signed char *)((struct Y {
                                char h[0x93B2A0];
                                char t[4];
                            } *)g_work_ram)
                                ->t;
    p = g_camera_intro_tracks;
    g_camera_move.track_count = *p;
    g_camera_move.track_scale = 1.0f;
}
