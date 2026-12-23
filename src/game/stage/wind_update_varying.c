/* @unit 8c05fba0-8c05fdc0 -round=zero -speed */

typedef struct { float x, y, z; } Vec3;
typedef struct {
    int kind;
    float angle, dist;
    char strength[0x10];
    union {
        int start[3];
        struct { int pad[2]; Vec3 dir; } d;
    } u;
    float weight;
    Vec3 speed;
    int unk_40, phase_x, phase_y, phase_z, unk_50, gust_phase_a, gust_phase_b, unk_5C, unk_60, unk_64, unk_68, unk_6C;
} Scatter;
typedef struct { char unk_000[0x2cc]; Vec3 wind; } World;
extern Scatter g_wind_state;
extern World g_match;
extern int rand(void);
extern int rand_lfsr(void), syTmrGenGetCount(void), math_sin12_fixed(int);
extern float math_sin_angle16(int);

/* Advances the scatter phases and writes the jitter vector. */
void wind_update_varying(void)
{
    int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    int a, b, x, y, z;
    float f;
    if (rand_lfsr() & 3) {
        a = p->gust_phase_a = ((rand_lfsr() & 511) + p->gust_phase_a + 3) & 4095;
        b = p->gust_phase_b = ((rand() & 31) + p->gust_phase_b) & 4095;
    } else {
        a = p->gust_phase_a = ((unsigned char)rand() + p->gust_phase_a - 63) & 4095;
        b = p->gust_phase_b = ((syTmrGenGetCount() & 127) + p->gust_phase_b) & 4095;
    }
    f = (3584 + (math_sin12_fixed(a) * 11 + math_sin12_fixed(b) * 5) / 16) / 2;
    *(float *)p->strength = f;
    x = p->phase_x = (int)((char *)(9 + p->phase_x) + (syTmrGenGetCount() & 1023)) & 4095;
    y = p->phase_y = ((rand_lfsr() & 1023) + (p->phase_y + 131)) & 4095;
    if (0) *(float *)p->strength = f; /* dead reference: orders the stack slots */
    z = p->phase_z = ((rand() & 511) + p->phase_z + 73) & 4095;
    x = p->u.d.dir.x * (math_sin_angle16(x << 4) + 0.5245f) * f * 0.0014164307f;
    y = p->u.d.dir.y * (math_sin_angle16(y << 4) * f) * 0.0014536063f;
    z = 0.0012818377f * (p->u.d.dir.z * ((math_sin_angle16(z << 4) + 0.5739f) * f));
    g_match.wind.x = x * 0.00081f;
    g_match.wind.y = y * 0.00081f;
    g_match.wind.z = z * 0.00081f;
}
