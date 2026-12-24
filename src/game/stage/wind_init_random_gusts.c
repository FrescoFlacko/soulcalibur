/* @unit 8c05f660-8c05f7a0 -round=zero -speed */
/* Wind preset: random gusts. */
#include "game/wind.h"
#include "game/sc_gameplay_defs.h"

#define DIR_Y_RANGE (1200.0f / 32767.0f)
#define DIR_Z_RANGE (1800.0f / 32767.0f)
#define SPEED_X_SCALE (1.0f / 4096.0f)
#define SPEED_Y_RANGE (1.0f / 4096.0f)
#define DIR_X_RANGE 1800.0f
#define SPEED_X_LEAST 0x3f0
#define DIST 2872.0f

void wind_init_random_gusts(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    p->kind = 3;
    p->u.d.dir.x = -(rand_lfsr_unit() * DIR_X_RANGE);
    p->u.d.dir.y = (rand() & SC_RAND_MAX) * (DIR_Y_RANGE);
    p->u.d.dir.z = -((rand() & SC_RAND_MAX) * (DIR_Z_RANGE));
    p->speed.x = ((rand_lfsr() & 32) + SPEED_X_LEAST) * (SPEED_X_SCALE);
    p->speed.y = (rand_lfsr() & SC_ANGLE_12_MASK) * (SPEED_Y_RANGE);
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
