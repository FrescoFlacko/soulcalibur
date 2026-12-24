/* @unit 8c05ed40-8c05eea0 -round=zero -speed */
/* Wind presets taken from a vector. */
#include "game/wind.h"
#include "game/sc_gameplay_defs.h"

void wind_init_from_vector(float *v)
{
    Scatter *p = &g_wind_state;
    p->kind = 0;
    p->u.d.dir.x = v[0] * SC_MILLI;
    p->u.d.dir.y = v[1] * SC_MILLI;
    p->u.d.dir.z = v[2] * SC_MILLI;
    p->dist = math_vec3_length(&p->u.d.dir) * v[3];
    p->angle =
        (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * SC_ANGLE_UNITS) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}

#define DIR_Y 1200.0f

void wind_init_diagonal(void)
{
    Scatter *p = &g_wind_state;
    p->kind = 0;
    p->u.d.dir.x = 1800.0f;
    p->u.d.dir.y = DIR_Y;
    p->u.d.dir.z = 1800.0f;
    p->dist = math_vec3_length(&p->u.d.dir);
    p->angle =
        (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * SC_ANGLE_UNITS) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}
