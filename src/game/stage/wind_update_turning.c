/* @unit 8c060160-8c0605a0 @fill NOP -round=zero -speed */
typedef struct { float x, y, z, w; } Vec3;
typedef struct { int yaw, pitch, yawTime, pitchTime; } Sign;
typedef struct { int a, b, c; } Turn;
typedef struct {
    int unk_00[2];
    float reach;
    int unk_0C[4];
    int wait;
    int unk_20[5];
    float yaw, pitch;
    int unk_3C[2];
    Sign sign;
    Turn turn;
    int unk_60;
    Turn phase;
} Scatter;
typedef struct { char unk_000[716]; float x, y, z; } World;
extern Scatter g_wind_state;
extern World g_match;
extern int rand_lfsr(void), syTmrGenGetCount(void);
extern int math_sin12_fixed(int);
extern float math_floor(float);
extern void wind_vector_from_angles(Vec3 *v, int r, float yaw, float pitch);
#define K 0.000244140625f

/* Shakes the camera: picks a random direction and strength and adds them to its position. */
void wind_update_turning(void)
{
    Turn *e, *c;
    float x, yaw, pitch;
    int s1, s0, s2;
    Vec3 v;
    int t, n;
    int m0, m1, m2;
    int d;
    int mask;
    Scatter *h = &g_wind_state, *g;
    Turn *b;
    Sign *a;
    Vec3 *o;
    o = &v;
    g = h; if (0) g = h + 1; /* SHC regalloc barrier */
    a = &h->sign;
    b = &h->phase;
    yaw = (float)(rand_lfsr() & 3);
    if (a->yaw) yaw = -yaw;
    g->yaw = g->yaw + (yaw * K);
    if (0) g->yaw = 0.0f; /* SHC regalloc barrier */
    if (g->yaw > -9.0f / 4096.0f) g->yaw = (float)(-(rand_lfsr() & 7) - 9) * K;
    else if (g->yaw < -63.0f) g->yaw = (float)((rand_lfsr() & 7) - 63) * K;
    a->yawTime -= (float)(rand_lfsr() & 3) * K;
    if (a->yawTime <= 0) {
        a->yaw = (int)((float)((unsigned)(syTmrGenGetCount() & 256) >> 8) * K);
        a->yawTime = (int)((float)(rand_lfsr() & 63) * K);
    }
    pitch = (float)(rand_lfsr() & 5);
    if (a->pitch) pitch = -pitch;
    x = g->pitch + pitch * K;
    x = x - math_floor(x);
    g->pitch = x;
    a->pitchTime = a->pitchTime - (rand_lfsr() & 3);
    if (a->pitchTime <= 0) {
        a->pitch = (unsigned)(syTmrGenGetCount() & 256) >> 8;
        a->pitchTime = rand_lfsr() & 63;
    }
    d = (int)g->reach * ((math_sin12_fixed(b->b) + math_sin12_fixed(b->c)) / 2) >> (((syTmrGenGetCount() & 768) != 0) + 13);
    if (rand_lfsr() & 3) {
        b->b += (rand_lfsr() & 63) + 7;
        b->c += (syTmrGenGetCount() & 511) + 9;
    } else {
        b->b += (syTmrGenGetCount() & 255) + 11;
        b->c += (rand_lfsr() & 127) + 3;
    }
    wind_vector_from_angles(o, d + 987, yaw, pitch),
    mask = 4095,
    c = &g->turn;
    if (syTmrGenGetCount() & 112) {
        s0 = c->a = ((int)((char *)c->a + 1) + (syTmrGenGetCount() & 475)) & mask;
        s1 = c->b = (c->b + (rand_lfsr() & 255) + 67) & mask;
        s2 = c->c = (c->c + (rand_lfsr() & 511) + 31) & mask;
    } else {
        s0 = c->a = (c->a + (rand_lfsr() & 987) + 19) & mask;
        s1 = c->b = ((int)((char *)c->b + 7) + (syTmrGenGetCount() & 987)) & mask;
        s2 = c->c = (c->c + (rand_lfsr() & 255)) & mask;
    }
    n = 4;
    if (0) s1 = m0; /* SHC regalloc barrier */
    m0 = math_sin12_fixed(s0) / n;
    m1 = math_sin12_fixed(s1) / n,
    m2 = math_sin12_fixed(s2) / n;
    m0 = m0 * d;
    m1 = m1 * d;
    if (0) m0++; /* SHC regalloc barrier */
    g_match.x = (o->x + (float)(m0 >> 12)) * 0.00081f;
    m2 = m2 * d;
    g_match.y = (o->y + (float)(m1 >> 12)) * 0.00081f;
    g_match.z = (o->z + (float)(m2 >> 12)) * 0.00081f;
    if ((e = &g->phase, g->wait) <= 0) {
        yaw = g->yaw;
        pitch = g->pitch;
        t = e->a;
        if (t < 1024) t += 3072; else t += 1024;
        d = (int)g->reach * (math_sin12_fixed(t) + 4096) >> 12;
        e->a += rand_lfsr() & 53;
        if (e->a > 2048) g->wait = (rand_lfsr() + 99) & 511;
        wind_vector_from_angles(o, d, yaw, pitch);
        g_match.x += o->x * 0.00081f;
        g_match.y += o->y * 0.00081f;
        g_match.z += o->z * 0.00081f;
    } else {
        e->a = 0;
        g->wait -= rand_lfsr() & 3;
    }
}
