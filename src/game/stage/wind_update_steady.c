/* @unit 8c05f980-8c05fba0 -round=zero -speed */
#include "game/wind.h"

typedef struct { char unk_000[0x2cc]; Vec3 wind; } World;
extern World g_match;
extern float math_sin_angle16(int);

/* Advances the scatter phases and writes the jitter vector. */
void wind_update_steady(void)
{
    Scatter *p;
    int a, b, t, x, y, z;
    int work;
    work = (int)&g_wind_state;
    p = (Scatter *)work;
    if (rand_lfsr() & 3) {
        a = p->gust_phase_a = ((rand_lfsr() & 511) + p->gust_phase_a + 3) & 4095;
        b = ((rand_lfsr() & 31) + p->gust_phase_b) & 4095;
        p->gust_phase_b = b;
    } else {
        a = p->gust_phase_a = ((rand_lfsr() & 255) + p->gust_phase_a - 63) & 4095;
        b = ((rand_lfsr() & 127) + p->gust_phase_b) & 4095;
        p->gust_phase_b = b;
    }
    t = (int)(math_sin_angle16(a << 4) * 4096.0f) * 11;
    t += (int)(math_sin_angle16(b << 4) * 4096.0f) * 5;
    if (0) t = a; /* dead reference: picks the registers */
    t = t / 16;
    t = (t + 3584) / 2;
    *(float *)p->strength = t;
    x = p->noise_phase_x = ((rand_lfsr() & 1023) + p->noise_phase_x) & 4095;
    y = p->noise_phase_y = ((rand_lfsr() & 1023) + p->noise_phase_y + 128) & 4095;
    z = p->noise_phase_z = ((rand_lfsr() & 511) + p->noise_phase_z + 31) & 4095;
    x = (int)(math_sin_angle16(x << 8) * 4096.0f) * 128;
    y = (int)(math_sin_angle16(y << 8) * 4096.0f) * 512;
    z = (int)(math_sin_angle16(z << 8) * 4096.0f) * 128;
    x = ((int)p->u.d.dir.x * t + x) >> 12;
    y = ((int)p->u.d.dir.y * t + y) >> 12;
    z = ((int)p->u.d.dir.z * t + z) >> 12;
    g_match.wind.x = x * 0.00081f;
    g_match.wind.y = y * 0.00081f;
    g_match.wind.z = z * 0.00081f;
}
