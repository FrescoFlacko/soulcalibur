#ifndef GAME_MATCHED_BAND2_SCATTER_H
#define GAME_MATCHED_BAND2_SCATTER_H

/* The block at 8C26D128: a direction or a drift speed, and random phases for the layers that use it. */
#include "game/sh4_math.h"

typedef struct {
    int kind;                   /* 0-3: which of the fields below are used */
    float angle;
    float dist;
    char strength[0x10];
    union {
        int start[3];
        struct { int pad[2]; Vec3 dir; } d;
    } u;
    float weight;
    Vec3 speed;
    int pad_40;
    int noise_phase_x, noise_phase_y, noise_phase_z, unk_50, gust_phase_a, gust_phase_b, unk_5C;
    int pad_60;
    int unk_64, unk_68, unk_6C;
} Scatter;

extern Scatter g_wind_state;

extern int rand(void);
extern int rand_lfsr(void);              /* another random number */
extern float math_vec3_length(Vec3 *v);         /* normalises, returns the length */
extern float math_atan2_turns(float y, float x);
extern float math_floor(float x);
extern float rand_lfsr_unit(void);            /* random, 0 to 1 */

#endif
