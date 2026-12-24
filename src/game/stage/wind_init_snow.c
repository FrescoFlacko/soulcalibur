/* @unit 8c05f7a0-8c05f980 -round=zero -speed */
/* Wind presets for snow and for a diagonal wind, and the random start of the wind. */
#include "game/wind.h"
#include "game/sc_gameplay_defs.h"

#define SPEED_X_RANGE (1.0f / 4096.0f)
#define DIST 1836.0f

void wind_init_snow(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    p->kind = 1;
    p->speed.x = (rand_lfsr() & SC_ROLL_64) * (SPEED_X_RANGE);
    p->speed.y = 0.5f;
    p->speed.z = 0.0f;
    p->dist = DIST;
    p->angle = p->speed.y;
    p->noise_phase_x = rand() & 1;
    p->noise_phase_z = rand_lfsr() & SC_ROLL_64;
    p->noise_phase_y = rand_lfsr() & 1;
    p->unk_50 = rand() & SC_ROLL_64;
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand();
    p->unk_5C = rand_lfsr();
    p->unk_64 = rand_lfsr();
    p->unk_68 = rand();
    p->unk_6C = rand_lfsr();
    p->u.start[0] = rand_lfsr() & SC_ROLL_128;
    p->u.start[1] = p->u.start[2] = 0;
}

#define DIR_Y 1200.0f

void wind_init_diagonal_reverse(void)
{
    Scatter *p = &g_wind_state;
    p->kind = 0;
    p->u.d.dir.x = -1800.0f;
    p->u.d.dir.y = DIR_Y;
    p->u.d.dir.z = -1800.0f;
    p->dist = math_vec3_length(&p->u.d.dir);
    p->angle =
        (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * SC_ANGLE_UNITS) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}

void wind_randomize_state(Scatter *p, float x)
{
    p->u.d.dir.x = x * SC_FIXED_ONE;
    p->u.d.dir.y = rand_lfsr();
    p->u.d.dir.z = rand_lfsr();
    p->weight = rand_lfsr();
    p->speed.y = rand_lfsr();
    p->speed.z = rand_lfsr();
}
