/* @unit 8c05ef80-8c05f060 -round=zero -speed */
/* Wind preset: storm. */
#include "game/wind.h"
#include "game/sc_gameplay_defs.h"

#define DIR_Y 1275.0f

void wind_init_storm(void)
{
    Scatter *p = &g_wind_state;
    p->kind = 1;
    p->u.d.dir.x = 1653.0f;
    p->u.d.dir.y = DIR_Y;
    p->u.d.dir.z = -2669.0f;
    p->dist = math_vec3_length(&p->u.d.dir);
    p->angle =
        (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * SC_ANGLE_UNITS) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}
