/* @unit 8c0605a0-8c0608c0 -round=zero -speed */
typedef struct { float x, y, z; } Vec3;
typedef struct {
    int kind;
    float angle, dist;
    float shake;
    float reach;
    char unk_14[8];
    union { int start[3]; struct { int pad[2]; Vec3 dir; } d; } u;
    float weight;
    Vec3 speed;
    int unk_40, phase_x, phase_y, phase_z, unk_50, gust_phase_a, gust_phase_b, unk_5C, unk_60, unk_64, unk_68, unk_6C;
} Scatter;
typedef struct { char unk_000[0x2cc]; Vec3 wind; } World;

extern Scatter g_wind_state;
extern World g_match;
extern int rand_lfsr(void);
extern int math_sin12_fixed(int);
extern int syTmrGenGetCount(void);
extern float math_vec3_length(Vec3 *v);
extern float math_sin_angle16(int);
/* The definition takes an int second; this caller passes three floats. */
extern void wind_vector_from_angles(Vec3 *v, float a, float b, float c);

/* Shakes the view: three phases drift at random, with a kick now and then. */
void wind_update_gusting(void)
{
    int work = (int)&g_wind_state;
    Scatter *p;
    World *w;
    int n, f, x, y, z;
    float k;

    p = (Scatter *)work;
    wind_vector_from_angles(&p->u.d.dir, p->reach, p->speed.y, p->speed.x);
    p->speed.y += (1.0f / 4096.0f) * ((15 & rand_lfsr()) - 5);
    p->dist = math_vec3_length(&p->u.d.dir) * 4096.0f;
    {
        int a, b;
        if (3 & rand_lfsr()) {
            a = p->gust_phase_a = ((rand_lfsr() & 511) + (p->gust_phase_a + 3)) & 4095;
            b = p->gust_phase_b = ((rand_lfsr() & 31) + p->gust_phase_b) & 4095;
        } else {
            a = p->gust_phase_a = (p->gust_phase_a + (unsigned char)rand_lfsr() - 63) & 4095;
            b = p->gust_phase_b = (p->gust_phase_b + (syTmrGenGetCount() & 127)) & 4095;
        }
        p->shake = f = ((math_sin12_fixed(a) * 11 + math_sin12_fixed(b) * 5) / 16 + 3584) / 2;
    }
    x = p->phase_x = (p->phase_x + (unsigned char)syTmrGenGetCount()) & 4095;
    y = p->phase_y = ((unsigned char)rand_lfsr() + (p->phase_y + 31)) & 4095;
    z = p->phase_z = ((p->phase_z + (rand_lfsr() & 127)) + 11) & 4095;
    x = math_sin12_fixed(x);
    y = math_sin12_fixed(y);
    z = math_sin12_fixed(z);
    x = (int)(x * 0.75f);
    z = (int)(z * 0.75f);
    y += (int)p->u.d.dir.y;
    x += (int)p->u.d.dir.x;
    z += (int)p->u.d.dir.z;
    n = p->u.start[2];
    if (n != 0) {
        float g;
        register int dy, dx, dz, s;
        s = 8765 + math_sin12_fixed(n) * 2;
        g = math_sin_angle16(p->u.start[1] << 4);
        dz = (int)(g * (float)s);
        g *= 0.001953125f;
        dx = (int)((float)x * g);
        dy = (int)((float)z * g);
        x += dx;
        y += dy;
        z += dz;
    }
    if (n == 0) {
        if ((unsigned char)rand_lfsr() == 0) {
            p->u.start[1] = 816;
            p->u.start[2] = 1;
        }
    } else {
        p->u.start[2] += (rand_lfsr() & 511) + 255;
        p->u.start[1] += (rand_lfsr() & 3) + 6;
        if (p->u.start[1] > 2048) p->u.start[1] = p->u.start[2] = 0;
    }
    w = &g_match;
    k = (float)f;
    k *= 1.0f / 4096.0f;
    x = (int)((float)x * k);
    y = (float)y * k;
    z = (int)((float)z * k);
    w->wind.x = x * 0.00081f;
    w->wind.y = y * 0.00081f;
    w->wind.z = z * 0.00081f;
}

/* Stops the shake. */
void wind_clear(void)
{
    g_match.wind.x = 0.0f;
    g_match.wind.y = 0.0f;
    g_match.wind.z = 0.0f;
}
