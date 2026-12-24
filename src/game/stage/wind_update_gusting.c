/* @unit 8c0605a0-8c0608c0 -round=zero -speed */
/* Wind that gusts. */
#include "game/sc_gameplay_defs.h"
typedef struct {
    float x, y, z;
} Vec3;
typedef struct {
    int kind;
    float angle, dist;
    float strength;
    float reach;
    char unk_14[8];
    union {
        int start[3];
        struct {
            int pad[2];
            Vec3 dir;
        } d;
    } u;
    float weight;
    Vec3 speed;
    int unk_40, phase_x, phase_y, phase_z, unk_50, gust_phase_a, gust_phase_b, unk_5C, unk_60,
        unk_64, unk_68, unk_6C;
} Scatter;
typedef struct {
    char unk_000[0x2cc];
    Vec3 wind;
} World;

extern Scatter g_wind_state;
extern World g_match;
extern int rand_lfsr(void);
extern int math_sin12_fixed(int);
extern int syTmrGenGetCount(void);
extern float math_vec3_length(Vec3 *v);
extern float math_sin_angle16(int);
/* The definition takes an int second; this caller passes three floats. */
extern void wind_vector_from_angles(Vec3 *v, float a, float b, float c);

#define GUST_WAVE_A 11
#define GUST_WAVE_B 5
#define GUST_WAVES 16
#define GUST_MIDDLE 3584
#define GUST_STEP_LEAST 3
#define GUST_STEP_BACK 63
#define SIDE_KEEP 0.75f
#define SPEED_Y_MIDDLE 5
#define GUST_PHASE_START 816
#define GUST_PHASE_END 2048
#define GUST_PHASE_STEP_LEAST 6
#define GUST_ANGLE_STEP_LEAST 255
#define SPEED_Y_STEP_SCALE (1.0f / 4096.0f)
#define Z_LEAST 11
#define GUST_SIZE_MIDDLE 8765
#define GUST_SINE_KEEP 0.001953125f
#define WIND_X_SCALE 0.00081f
#define WIND_Y_SCALE 0.00081f
#define WIND_Z_SCALE 0.00081f

/* Blows gusty wind: the strength wavers, the direction drifts at random, and now and then a strong gust rises and dies. */
void wind_update_gusting(void)
{
    int work = (int)&g_wind_state;
    Scatter *wind;
    World *match;
    int gust, strength, x, y, z;
    float factor;

    wind = (Scatter *)work;
    wind_vector_from_angles(&wind->u.d.dir, wind->reach, wind->speed.y, wind->speed.x);
    wind->speed.y += (SPEED_Y_STEP_SCALE) * ((15 & rand_lfsr()) - SPEED_Y_MIDDLE);
    wind->dist = math_vec3_length(&wind->u.d.dir) * SC_FIXED_ONE;
    {
        int phase_a, phase_b;
        if (3 & rand_lfsr()) {
            phase_a = wind->gust_phase_a =
                ((rand_lfsr() & SC_ROLL_512) + (wind->gust_phase_a + GUST_STEP_LEAST)) &
                SC_ANGLE_12_MASK;
            phase_b = wind->gust_phase_b =
                ((rand_lfsr() & SC_ROLL_32) + wind->gust_phase_b) & SC_ANGLE_12_MASK;
        } else {
            phase_a = wind->gust_phase_a =
                (wind->gust_phase_a + (unsigned char)rand_lfsr() - GUST_STEP_BACK) &
                SC_ANGLE_12_MASK;
            phase_b = wind->gust_phase_b =
                (wind->gust_phase_b + (syTmrGenGetCount() & SC_ROLL_128)) & SC_ANGLE_12_MASK;
        }
        wind->strength = strength =
            ((math_sin12_fixed(phase_a) * GUST_WAVE_A + math_sin12_fixed(phase_b) * GUST_WAVE_B) /
                 GUST_WAVES +
             GUST_MIDDLE) /
            2;
    }
    x = wind->phase_x = (wind->phase_x + (unsigned char)syTmrGenGetCount()) & SC_ANGLE_12_MASK;
    y = wind->phase_y = ((unsigned char)rand_lfsr() + (wind->phase_y + 31)) & SC_ANGLE_12_MASK;
    z = wind->phase_z =
        ((wind->phase_z + (rand_lfsr() & SC_ROLL_128)) + Z_LEAST) & SC_ANGLE_12_MASK;
    x = math_sin12_fixed(x);
    y = math_sin12_fixed(y);
    z = math_sin12_fixed(z);
    x = (int)(x * SIDE_KEEP);
    z = (int)(z * SIDE_KEEP);
    y += (int)wind->u.d.dir.y;
    x += (int)wind->u.d.dir.x;
    z += (int)wind->u.d.dir.z;
    gust = wind->u.start[2];
    if (gust != 0) {
        float gust_sine;
        register int dy, dx, dz, gust_size;
        gust_size = GUST_SIZE_MIDDLE + math_sin12_fixed(gust) * 2;
        gust_sine = math_sin_angle16(wind->u.start[1] << 4);
        dz = (int)(gust_sine * (float)gust_size);
        gust_sine *= GUST_SINE_KEEP;
        dx = (int)((float)x * gust_sine);
        dy = (int)((float)z * gust_sine);
        x += dx;
        y += dy;
        z += dz;
    }
    if (gust == 0) {
        if ((unsigned char)rand_lfsr() == 0) {
            wind->u.start[1] = GUST_PHASE_START;
            wind->u.start[2] = 1;
        }
    } else {
        wind->u.start[2] += (rand_lfsr() & SC_ROLL_512) + GUST_ANGLE_STEP_LEAST;
        wind->u.start[1] += (rand_lfsr() & SC_ROLL_4) + GUST_PHASE_STEP_LEAST;
        if (wind->u.start[1] > GUST_PHASE_END)
            wind->u.start[1] = wind->u.start[2] = 0;
    }
    match = &g_match;
    factor = (float)strength;
    factor *= 1.0f / SC_FIXED_ONE;
    x = (int)((float)x * factor);
    y = (float)y * factor;
    z = (int)((float)z * factor);
    match->wind.x = x * WIND_X_SCALE;
    match->wind.y = y * WIND_Y_SCALE;
    match->wind.z = z * WIND_Z_SCALE;
}

/* Stops the wind. */
void wind_clear(void)
{
    g_match.wind.x = 0.0f;
    g_match.wind.y = 0.0f;
    g_match.wind.z = 0.0f;
}
