/* @unit 8c05f460-8c05f560 -round=zero -speed */
#include "game/wind.h"

void wind_init_rotating_strongest(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    p->kind = 2;
    p->speed.x = ((rand_lfsr() & 63) * (1.0f / 4096.0f));
    p->speed.y = ((rand_lfsr() & 0xfff) * (1.0f / 4096.0f));
    p->speed.z = 0.0f;
    p->dist = 5555.0f;
    p->angle = p->speed.y;
    p->noise_phase_x = rand_lfsr() & 1;
    p->noise_phase_z = rand_lfsr() & 63;
    p->noise_phase_y = rand_lfsr() & 1;
    p->unk_50 = rand_lfsr() & 63;
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
    p->unk_5C = rand_lfsr();
    p->unk_64 = rand_lfsr();
    p->unk_68 = rand_lfsr();
    p->unk_6C = rand_lfsr();
    p->u.start[0] = rand_lfsr() & 127;
    p->u.start[1] = p->u.start[2] = 0;
}
