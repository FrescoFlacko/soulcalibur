/* @unit 8c05f980-8c05fba0 -round=zero -speed */
/* Wind that blows steadily. */
#include "game/wind.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_000[0x2cc];
    Vec3 wind;
} World;
extern World g_match;
extern float math_sin_angle16(int);

#define GUST_WAVE_A 11
#define GUST_WAVE_B 5
#define GUST_WAVES 16
#define GUST_MIDDLE 3584
#define GUST_STEP_LEAST 3
#define GUST_STEP_BACK 63
#define ANGLE_12_TO_16 4
#define NOISE_ANGLE_SHIFT 8
#define NOISE_X 128
#define NOISE_Y 512
#define FIXED_SHIFT 12
#define Y_LEAST 128
#define Z_LEAST 31
#define WIND_X_SCALE 0.00081f
#define WIND_Y_SCALE 0.00081f
#define WIND_Z_SCALE 0.00081f

/* Advances the ripple phases and writes the wind vector. */
void wind_update_steady(void)
{
    Scatter *p;
    int a, b, t, x, y, z;
    int work;
    work = (int)&g_wind_state;
    p = (Scatter *)work;
    if (rand_lfsr() & SC_ROLL_4) {
        a = p->gust_phase_a =
            ((rand_lfsr() & SC_ROLL_512) + p->gust_phase_a + GUST_STEP_LEAST) & SC_ANGLE_12_MASK;
        b = ((rand_lfsr() & SC_ROLL_32) + p->gust_phase_b) & SC_ANGLE_12_MASK;
        p->gust_phase_b = b;
    } else {
        a = p->gust_phase_a =
            ((rand_lfsr() & SC_ROLL_256) + p->gust_phase_a - GUST_STEP_BACK) & SC_ANGLE_12_MASK;
        b = ((rand_lfsr() & SC_ROLL_128) + p->gust_phase_b) & SC_ANGLE_12_MASK;
        p->gust_phase_b = b;
    }
    t = (int)(math_sin_angle16(a << ANGLE_12_TO_16) * SC_FIXED_ONE) * GUST_WAVE_A;
    t += (int)(math_sin_angle16(b << ANGLE_12_TO_16) * SC_FIXED_ONE) * GUST_WAVE_B;
    if (0)
        t = a; /* SHC regalloc barrier: picks the registers */
    t = t / GUST_WAVES;
    t = (t + GUST_MIDDLE) / 2;
    *(float *)p->strength = t;
    x = p->noise_phase_x = ((rand_lfsr() & SC_ROLL_1024) + p->noise_phase_x) & SC_ANGLE_12_MASK;
    y = p->noise_phase_y =
        ((rand_lfsr() & SC_ROLL_1024) + p->noise_phase_y + Y_LEAST) & SC_ANGLE_12_MASK;
    z = p->noise_phase_z =
        ((rand_lfsr() & SC_ROLL_512) + p->noise_phase_z + Z_LEAST) & SC_ANGLE_12_MASK;
    x = (int)(math_sin_angle16(x << NOISE_ANGLE_SHIFT) * SC_FIXED_ONE) * NOISE_X;
    y = (int)(math_sin_angle16(y << NOISE_ANGLE_SHIFT) * SC_FIXED_ONE) * NOISE_Y;
    z = (int)(math_sin_angle16(z << NOISE_ANGLE_SHIFT) * SC_FIXED_ONE) * NOISE_X;
    x = ((int)p->u.d.dir.x * t + x) >> FIXED_SHIFT;
    y = ((int)p->u.d.dir.y * t + y) >> FIXED_SHIFT;
    z = ((int)p->u.d.dir.z * t + z) >> FIXED_SHIFT;
    g_match.wind.x = x * WIND_X_SCALE;
    g_match.wind.y = y * WIND_Y_SCALE;
    g_match.wind.z = z * WIND_Z_SCALE;
}
