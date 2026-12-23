/* @unit 8c05ed40-8c05eea0 -round=zero -speed */
#include "game/wind.h"

void wind_init_from_vector(float *v)
{
    Scatter *p = &g_wind_state;
    p->kind = 0;
    p->u.d.dir.x = v[0] * 1000.0f;
    p->u.d.dir.y = v[1] * 1000.0f;
    p->u.d.dir.z = v[2] * 1000.0f;
    p->dist = math_vec3_length(&p->u.d.dir) * v[3];
    p->angle = (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * 65536.0f) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}

void wind_init_diagonal(void)
{
    Scatter *p = &g_wind_state;
    p->kind = 0;
    p->u.d.dir.x = 1800.0f;
    p->u.d.dir.y = 1200.0f;
    p->u.d.dir.z = 1800.0f;
    p->dist = math_vec3_length(&p->u.d.dir);
    p->angle = (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * 65536.0f) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}
