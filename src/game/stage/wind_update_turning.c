/* @unit 8c060160-8c0605a0 @fill NOP -round=zero -speed */
/* Wind that slowly turns. */
#include "game/sc_gameplay_defs.h"
typedef struct {
    float x, y, z, w;
} Vec3;
typedef struct {
    int yaw, pitch, yawTime, pitchTime;
} Sign;
typedef struct {
    int a, b, c;
} Turn;
typedef struct {
    int unk_00[2];
    float reach;
    int unk_0C[4];
    int wait;
    int unk_20[5];
    float yaw, pitch;
    int unk_3C[2];
    Sign sign;
    Turn turn;
    int unk_60;
    Turn phase;
} Scatter;
typedef struct {
    char unk_000[716];
    float wind_x, wind_y, wind_z;
} World;
extern Scatter g_wind_state;
extern World g_match;
extern int rand_lfsr(void), syTmrGenGetCount(void);
extern int math_sin12_fixed(int);
extern float math_floor(float);
extern void wind_vector_from_angles(Vec3 *v, int r, float yaw, float pitch);
#define K 0.000244140625f

#define WIND_SCALE 0.00081f
#define WIND_BASE_STRENGTH 987
#define TIMER_BIT 256
#define TIMER_BIT_SHIFT 8
#define FIXED_SHIFT 12
#define QUARTER_TURN_12 1024
#define THREE_QUARTER_TURN_12 3072
#define HALF_TURN_12 2048
#define YAW_LIMIT (-63.0f)
#define PHASE_STEP_LEAST 3
#define PHASE_Y_LEAST 67
#define PHASE_Z_LEAST 31
#define PHASE_X_LEAST 19
#define WAIT_LEAST 99
#define WIND_X_STEP_SCALE 0.00081f
#define WIND_Y_STEP_SCALE 0.00081f
#define WIND_Z_STEP_SCALE 0.00081f

/* Blows wind that slowly turns: yaw and pitch wander at random, small ripples are added on each axis,
   and after a random wait a stronger breath rises and falls. */
void wind_update_turning(void)
{
    Turn *gust, *turn;
    float x, yaw, pitch;
    int phase_y, phase_x, phase_z;
    Vec3 direction;
    int gust_phase, four;
    int wave_x, wave_y, wave_z;
    int strength;
    int mask;
    Scatter *state = &g_wind_state, *wind;
    Turn *phase;
    Sign *sign;
    Vec3 *vector;
    vector = &direction;
    wind = state;
    if (0)
        wind = state + 1; /* SHC regalloc barrier */
    sign = &state->sign;
    phase = &state->phase;
    yaw = (float)(rand_lfsr() & SC_ROLL_4);
    if (sign->yaw)
        yaw = -yaw;
    wind->yaw = wind->yaw + (yaw * K);
    if (0)
        wind->yaw = 0.0f; /* SHC regalloc barrier */
    if (wind->yaw > -9.0f / SC_FIXED_ONE)
        wind->yaw = (float)(-(rand_lfsr() & SC_ROLL_8) - 9) * K;
    else if (wind->yaw < YAW_LIMIT)
        wind->yaw = (float)((rand_lfsr() & SC_ROLL_8) - 63) * K;
    sign->yawTime -= (float)(rand_lfsr() & SC_ROLL_4) * K;
    if (sign->yawTime <= 0) {
        sign->yaw =
            (int)((float)((unsigned)(syTmrGenGetCount() & TIMER_BIT) >> TIMER_BIT_SHIFT) * K);
        sign->yawTime = (int)((float)(rand_lfsr() & SC_ROLL_64) * K);
    }
    pitch = (float)(rand_lfsr() & 5);
    if (sign->pitch)
        pitch = -pitch;
    x = wind->pitch + pitch * K;
    x = x - math_floor(x);
    wind->pitch = x;
    sign->pitchTime = sign->pitchTime - (rand_lfsr() & SC_ROLL_4);
    if (sign->pitchTime <= 0) {
        sign->pitch = (unsigned)(syTmrGenGetCount() & TIMER_BIT) >> TIMER_BIT_SHIFT;
        sign->pitchTime = rand_lfsr() & SC_ROLL_64;
    }
    strength = (int)wind->reach * ((math_sin12_fixed(phase->b) + math_sin12_fixed(phase->c)) / 2) >>
               (((syTmrGenGetCount() & 768) != 0) + 13);
    if (rand_lfsr() & SC_ROLL_4) {
        phase->b += (rand_lfsr() & SC_ROLL_64) + 7;
        phase->c += (syTmrGenGetCount() & SC_ROLL_512) + 9;
    } else {
        phase->b += (syTmrGenGetCount() & SC_ROLL_256) + 11;
        phase->c += (rand_lfsr() & SC_ROLL_128) + PHASE_STEP_LEAST;
    }
    wind_vector_from_angles(vector, strength + WIND_BASE_STRENGTH, yaw, pitch), mask = 4095,
                                                                                turn = &wind->turn;
    if (syTmrGenGetCount() & 112) {
        phase_x = turn->a = ((int)((char *)turn->a + 1) + (syTmrGenGetCount() & 475)) & mask;
        phase_y = turn->b = (turn->b + (rand_lfsr() & SC_ROLL_256) + PHASE_Y_LEAST) & mask;
        phase_z = turn->c = (turn->c + (rand_lfsr() & SC_ROLL_512) + PHASE_Z_LEAST) & mask;
    } else {
        phase_x = turn->a = (turn->a + (rand_lfsr() & 987) + PHASE_X_LEAST) & mask;
        phase_y = turn->b = ((int)((char *)turn->b + 7) + (syTmrGenGetCount() & 987)) & mask;
        phase_z = turn->c = (turn->c + (rand_lfsr() & SC_ROLL_256)) & mask;
    }
    four = 4;
    if (0)
        phase_y = wave_x; /* SHC regalloc barrier */
    wave_x = math_sin12_fixed(phase_x) / four;
    wave_y = math_sin12_fixed(phase_y) / four, wave_z = math_sin12_fixed(phase_z) / four;
    wave_x = wave_x * strength;
    wave_y = wave_y * strength;
    if (0)
        wave_x++; /* SHC regalloc barrier */
    g_match.wind_x = (vector->x + (float)(wave_x >> FIXED_SHIFT)) * WIND_SCALE;
    wave_z = wave_z * strength;
    g_match.wind_y = (vector->y + (float)(wave_y >> FIXED_SHIFT)) * WIND_SCALE;
    g_match.wind_z = (vector->z + (float)(wave_z >> FIXED_SHIFT)) * WIND_SCALE;
    if ((gust = &wind->phase, wind->wait) <= 0) {
        yaw = wind->yaw;
        pitch = wind->pitch;
        gust_phase = gust->a;
        if (gust_phase < QUARTER_TURN_12)
            gust_phase += THREE_QUARTER_TURN_12;
        else
            gust_phase += QUARTER_TURN_12;
        strength = (int)wind->reach * (math_sin12_fixed(gust_phase) + 4096) >> FIXED_SHIFT;
        gust->a += rand_lfsr() & 53;
        if (gust->a > HALF_TURN_12)
            wind->wait = (rand_lfsr() + WAIT_LEAST) & 511;
        wind_vector_from_angles(vector, strength, yaw, pitch);
        g_match.wind_x += vector->x * WIND_X_STEP_SCALE;
        g_match.wind_y += vector->y * WIND_Y_STEP_SCALE;
        g_match.wind_z += vector->z * WIND_Z_STEP_SCALE;
    } else {
        gust->a = 0;
        wind->wait -= rand_lfsr() & SC_ROLL_4;
    }
}
