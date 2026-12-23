/* @unit 8c05f260-8c05f460 -round=zero -speed */
#include "game/wind.h"

extern Vec3 g_wind_drift;
extern int g_system_demo_kind;

void wind_init_directional_from_vector(float *v)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    p->kind = 1;
    p->u.d.dir.x = v[0] * 1000.0f;
    p->u.d.dir.y = v[1] * 1000.0f;
    p->u.d.dir.z = v[2] * 1000.0f;
    p->dist = math_vec3_length(&p->u.d.dir) * p->weight;
    p->angle = (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * 65536.0f) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}

void wind_set_direction_angle(float a)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    float s, c;
    a -= math_floor(a);
    fsca((int)(a * 65535.0f), &s, &c);
    g_wind_drift.x = c * 0.0130385f;
    g_wind_drift.z = s * 0.0130385f;
    p->u.d.dir.x = c * 1829.6927f;
    p->u.d.dir.z = s * 1829.6927f;
}

void wind_init_directional(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    float scale;
    if (g_system_demo_kind) scale = 0.765f;
    else scale = 1.0f;
    p->kind = 1;
    p->u.d.dir.x = scale * 1633.0f;
    p->u.d.dir.y = scale * 1275.0f;
    p->u.d.dir.z = scale * 2569.0f;
    p->dist = math_vec3_length(&p->u.d.dir);
    p->angle = (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * 65536.0f) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}
