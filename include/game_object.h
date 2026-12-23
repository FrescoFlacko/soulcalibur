#ifndef GAME_OBJECT_H
#define GAME_OBJECT_H

/* The large per-object work area the functions from 8C010280 on take as their first argument.
 * A field is named after its offset until its use is known. Known size: at least 0x86D0 bytes. */
typedef struct GameObject {
    char pad_0000[0x5C0C];
    int side;                   /* handle passed to noop_stub_fighter_reset and noop_stub_move_queue_reset */
    char pad_5C10[0x78DC - 0x5C10];
    float height_offset;
    char pad_78E0[0x79EC - 0x78E0];
    float turn_offset;
    int turn_offset_mode;
    char pad_79F4[0x7A60 - 0x79F4];
    int motion_status;
    char pad_7A64[0x7A68 - 0x7A64];
    int next_move_delay;
    char pad_7A6C[0x7A78 - 0x7A6C];
    int next_move;                   /* 7A78, 7A80, 7A84, 7A88 and 7A90: -1 when unused */
    char pad_7A7C[0x7A80 - 0x7A7C];
    int next_move_on_counter;
    int next_move_on_hit;
    int next_move_on_guard;
    char pad_7A8C[0x7A90 - 0x7A8C];
    int alternate_next_move;
    char pad_7A94[0x7AB4 - 0x7A94];
    float start_frame;
    char pad_7AB8[0x7ADC - 0x7AB8];
    float pose_blend;
    char pad_7AE0[0x7B54 - 0x7AE0];
    int unk_7B54;
    int unk_7B58;
    char pad_7B5C[0x7F58 - 0x7B5C];
    int order_count;
    char pad_7F5C[0x86B8 - 0x7F5C];
    float motion_rate;                 /* 1.0 after a reset */
    char pad_86BC[0x86CC - 0x86BC];
    int mission_glow;
} GameObject;

#endif
