/* @unit 8c05f660-8c05f7a0 -round=zero -speed */
#include "game/wind.h"

void wind_init_random_gusts(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    p->kind = 3;
    p->u.d.dir.x = -(rand_lfsr_unit() * 1800.0f);
    p->u.d.dir.y = (rand() & 0x7fff) * (1200.0f / 32767.0f);
    p->u.d.dir.z = -((rand() & 0x7fff) * (1800.0f / 32767.0f));
    p->speed.x = ((rand_lfsr() & 32) + 0x3f0) * (1.0f / 4096.0f);
    p->speed.y = (rand_lfsr() & 0xfff) * (1.0f / 4096.0f);
    p->speed.z = 0.0f;
    p->dist = 2872.0f;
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
