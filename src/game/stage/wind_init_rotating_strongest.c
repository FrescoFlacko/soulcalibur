/* @unit 8c05f460-8c05f560 -round=zero -speed */
/* Wind preset: turning, strongest. */
#include "game/wind.h"
#include "game/sc_gameplay_defs.h"

#define SPEED_X_RANGE (1.0f / 4096.0f)
#define SPEED_Y_RANGE (1.0f / 4096.0f)
#define DIST 5555.0f

void wind_init_rotating_strongest(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    p->kind = 2;
    p->speed.x = ((rand_lfsr() & SC_ROLL_64) * (SPEED_X_RANGE));
    p->speed.y = ((rand_lfsr() & SC_ANGLE_12_MASK) * (SPEED_Y_RANGE));
    p->speed.z = 0.0f;
    p->dist = DIST;
    p->angle = p->speed.y;
    p->noise_phase_x = rand_lfsr() & 1;
    p->noise_phase_z = rand_lfsr() & SC_ROLL_64;
    p->noise_phase_y = rand_lfsr() & 1;
    p->unk_50 = rand_lfsr() & SC_ROLL_64;
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
    p->unk_5C = rand_lfsr();
    p->unk_64 = rand_lfsr();
    p->unk_68 = rand_lfsr();
    p->unk_6C = rand_lfsr();
    p->u.start[0] = rand_lfsr() & SC_ROLL_128;
    p->u.start[1] = p->u.start[2] = 0;
}
