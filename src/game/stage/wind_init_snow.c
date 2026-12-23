/* @unit 8c05f7a0-8c05f980 -round=zero -speed */
#include "game/wind.h"

void wind_init_snow(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    p->kind = 1;
    p->speed.x = (rand_lfsr() & 63) * (1.0f / 4096.0f);
    p->speed.y = 0.5f;
    p->speed.z = 0.0f;
    p->dist = 1836.0f;
    p->angle = p->speed.y;
    p->noise_phase_x = rand() & 1;
    p->noise_phase_z = rand_lfsr() & 63;
    p->noise_phase_y = rand_lfsr() & 1;
    p->unk_50 = rand() & 63;
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand();
    p->unk_5C = rand_lfsr();
    p->unk_64 = rand_lfsr();
    p->unk_68 = rand();
    p->unk_6C = rand_lfsr();
    p->u.start[0] = rand_lfsr() & 127;
    p->u.start[1] = p->u.start[2] = 0;
}

void wind_init_diagonal_reverse(void)
{
    Scatter *p = &g_wind_state;
    p->kind = 0;
    p->u.d.dir.x = -1800.0f;
    p->u.d.dir.y = 1200.0f;
    p->u.d.dir.z = -1800.0f;
    p->dist = math_vec3_length(&p->u.d.dir);
    p->angle = (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * 65536.0f) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}

void wind_randomize_state(Scatter *p, float x)
{
    p->u.d.dir.x = x * 4096.0f;
    p->u.d.dir.y = rand_lfsr();
    p->u.d.dir.z = rand_lfsr();
    p->weight = rand_lfsr();
    p->speed.y = rand_lfsr();
    p->speed.z = rand_lfsr();
}
