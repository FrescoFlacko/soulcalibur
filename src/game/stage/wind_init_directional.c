/* @unit 8c05f260-8c05f460 -round=zero -speed */
/* Wind presets that blow one way. */
#include "game/wind.h"
#include "game/sc_gameplay_defs.h"

extern Vec3 g_wind_drift;
extern int g_system_demo_kind;

void wind_init_directional_from_vector(float *v)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    p->kind = 1;
    p->u.d.dir.x = v[0] * SC_MILLI;
    p->u.d.dir.y = v[1] * SC_MILLI;
    p->u.d.dir.z = v[2] * SC_MILLI;
    p->dist = math_vec3_length(&p->u.d.dir) * p->weight;
    p->angle =
        (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * SC_ANGLE_UNITS) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}

#define WIND_DRIFT_X_SCALE 0.0130385f
#define WIND_DRIFT_Z_SCALE 0.0130385f
#define WIND_SET_DIRECTION_ANGLE_DIR_X_SCALE 1829.6927f
#define WIND_SET_DIRECTION_ANGLE_DIR_Z_SCALE 1829.6927f

void wind_set_direction_angle(float a)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    float sine, cosine;
    a -= math_floor(a);
    fsca((int)(a * SC_ANGLE_UNITS_MAX), &sine, &cosine);
    g_wind_drift.x = cosine * WIND_DRIFT_X_SCALE;
    g_wind_drift.z = sine * WIND_DRIFT_Z_SCALE;
    p->u.d.dir.x = cosine * WIND_SET_DIRECTION_ANGLE_DIR_X_SCALE;
    p->u.d.dir.z = sine * WIND_SET_DIRECTION_ANGLE_DIR_Z_SCALE;
}

#define SCALE 0.765f
#define WIND_DIRECTIONAL_DIR_X_SCALE 1633.0f
#define WIND_DIRECTIONAL_DIR_Y_SCALE 1275.0f
#define WIND_DIRECTIONAL_DIR_Z_SCALE 2569.0f

void wind_init_directional(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    float scale;
    if (g_system_demo_kind)
        scale = SCALE;
    else
        scale = 1.0f;
    p->kind = 1;
    p->u.d.dir.x = scale * WIND_DIRECTIONAL_DIR_X_SCALE;
    p->u.d.dir.y = scale * WIND_DIRECTIONAL_DIR_Y_SCALE;
    p->u.d.dir.z = scale * WIND_DIRECTIONAL_DIR_Z_SCALE;
    p->dist = math_vec3_length(&p->u.d.dir);
    p->angle =
        (float)((int)(math_atan2_turns(p->u.d.dir.x, p->u.d.dir.z) * SC_ANGLE_UNITS) & 0xffff);
    p->noise_phase_x = rand_lfsr();
    p->noise_phase_y = rand_lfsr();
    p->noise_phase_z = rand_lfsr();
    p->gust_phase_a = rand_lfsr();
    p->gust_phase_b = rand_lfsr();
}
