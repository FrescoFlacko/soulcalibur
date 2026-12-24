/* @unit 8c05fba0-8c05fdc0 -round=zero -speed */
/* Wind that varies in strength. */
#include "game/sc_gameplay_defs.h"

typedef struct {
    float x, y, z;
} Vec3;
typedef struct {
    int kind;
    float angle, dist;
    char strength[0x10];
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
extern int rand(void);
extern int rand_lfsr(void), syTmrGenGetCount(void), math_sin12_fixed(int);
extern float math_sin_angle16(int);

#define GUST_WAVE_A 11
#define GUST_WAVE_B 5
#define GUST_WAVES 16
#define GUST_MIDDLE 3584
#define GUST_STEP_LEAST 3
#define GUST_STEP_BACK 63
#define ANGLE_12_TO_16 4
#define X_SCALE 0.0014164307f
#define Y_SCALE 0.0014536063f
#define Z_SCALE 0.0012818377f
#define X_MIDDLE 0.5245f
#define Z_MIDDLE 0.5739f
#define NOISE_STEP_X 9
#define NOISE_STEP_Y 131
#define Z_LEAST 73
#define WIND_X_SCALE 0.00081f
#define WIND_Y_SCALE 0.00081f
#define WIND_Z_SCALE 0.00081f

/* Advances the ripple phases and writes the wind vector. */
void wind_update_varying(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    int a, b, x, y, z;
    float f;
    if (rand_lfsr() & SC_ROLL_4) {
        a = p->gust_phase_a =
            ((rand_lfsr() & SC_ROLL_512) + p->gust_phase_a + GUST_STEP_LEAST) & SC_ANGLE_12_MASK;
        b = p->gust_phase_b = ((rand() & SC_ROLL_32) + p->gust_phase_b) & SC_ANGLE_12_MASK;
    } else {
        a = p->gust_phase_a =
            ((unsigned char)rand() + p->gust_phase_a - GUST_STEP_BACK) & SC_ANGLE_12_MASK;
        b = p->gust_phase_b =
            ((syTmrGenGetCount() & SC_ROLL_128) + p->gust_phase_b) & SC_ANGLE_12_MASK;
    }
    f = (GUST_MIDDLE +
         (math_sin12_fixed(a) * GUST_WAVE_A + math_sin12_fixed(b) * GUST_WAVE_B) / GUST_WAVES) /
        2;
    *(float *)p->strength = f;
    x = p->phase_x =
        (int)((char *)(NOISE_STEP_X + p->phase_x) + (syTmrGenGetCount() & SC_ROLL_1024)) &
        SC_ANGLE_12_MASK;
    y = p->phase_y =
        ((rand_lfsr() & SC_ROLL_1024) + (p->phase_y + NOISE_STEP_Y)) & SC_ANGLE_12_MASK;
    if (0)
        *(float *)p->strength = f; /* SHC regalloc barrier: orders the stack slots */
    z = p->phase_z = ((rand() & SC_ROLL_512) + p->phase_z + Z_LEAST) & SC_ANGLE_12_MASK;
    x = p->u.d.dir.x * (math_sin_angle16(x << ANGLE_12_TO_16) + X_MIDDLE) * f * X_SCALE;
    y = p->u.d.dir.y * (math_sin_angle16(y << ANGLE_12_TO_16) * f) * Y_SCALE;
    z = Z_SCALE * (p->u.d.dir.z * ((math_sin_angle16(z << ANGLE_12_TO_16) + Z_MIDDLE) * f));
    g_match.wind.x = x * WIND_X_SCALE;
    g_match.wind.y = y * WIND_Y_SCALE;
    g_match.wind.z = z * WIND_Z_SCALE;
}
