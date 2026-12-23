/* @unit 8c05fdc0-8c060160 -round=zero -speed */
#include "game/wind.h"
typedef struct { char unk_000[0x2cc]; Vec3 wind; } World;
typedef struct { char unk_00[0x30]; Vec3 pos; } Body;
typedef struct {
    char unk_0000[0x5c30]; int character; char unk_5C34[0x17c]; Body *body;
    char unk_5DB4[0x1e50]; int unk_7C04; char unk_7C08[0x4c]; int unk_7C54, unk_7C58; char unk_7C5C[0xf8];
    float unk_7D54; char unk_7D58[0x984];
} Player;
extern World g_match;
extern Player g_fighters[];
extern int syTmrGenGetCount(void), math_sin12_fixed(int);
extern void math_vec3_normalize(Vec3 *);
typedef struct { float x, y, z, w; } Vec4f;
void wind_update_between_fighters(void)
{
    int b, t, a; int x, y, z; int m, n; float f; Player *v, *u; World *o; Vec4f d, e;
    register int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    if (rand_lfsr() & 3) {
        a = p->gust_phase_a = ((rand_lfsr() & 511) + p->gust_phase_a + 3) & 4095, b = p->gust_phase_b = ((rand_lfsr() & 31) + p->gust_phase_b) & 4095;
    } else {
        a = p->gust_phase_a = ((unsigned char)rand_lfsr() + p->gust_phase_a - 63) & 4095, b = p->gust_phase_b = ((syTmrGenGetCount() & 127) + p->gust_phase_b) & 4095;
    }
    t = math_sin12_fixed(a) * 11, t += math_sin12_fixed(b) * 5;
    t /= 16; t = (t + 3584) / 2;
    *(float *)p->strength = (float)t;
    x = p->noise_phase_x = ((syTmrGenGetCount() & 1023) + p->noise_phase_x) & 4095,
    y = p->noise_phase_y = ((rand_lfsr() & 1023) + p->noise_phase_y + 128) & 4095;
    z = p->noise_phase_z = ((rand_lfsr() & 511) + p->noise_phase_z + 31) & 4095;
    x = math_sin12_fixed(x) * 2;
    y = math_sin12_fixed(y);
    z = math_sin12_fixed(z) * 2;
    if (g_fighters[1].character == 19) {
        u = &g_fighters[0], v = &g_fighters[1];
    } else if (g_fighters[0].character == 19) {
        u = &g_fighters[1], v = &g_fighters[0];
    } else {
        u = &g_fighters[0], v = &g_fighters[1];
        m = (u->unk_7C54 != 0) + (u->unk_7C04 != 0) - (u->unk_7C58 != 0) + (u->unk_7D54 > v->unk_7D54);
        n = (v->unk_7C54 != 0) + (v->unk_7C04 != 0) - (v->unk_7C58 != 0) + (v->unk_7D54 > u->unk_7D54);
        if (m < n) { u = &g_fighters[1], v = &g_fighters[0]; }
    }
    d.x = v->body->pos.x - u->body->pos.x;
    d.y = v->body->pos.y - u->body->pos.y;
    d.z = v->body->pos.z - u->body->pos.z;
    d.w = 0.0f;
    f = math_vec3_length((Vec3 *)&d);
    math_vec3_normalize((Vec3 *)&d);
    f = 43210.0f / (f * f * 0.765f);
    d.x *= f;
    d.y = d.y * f;
    d.z = d.z * f;
    p->u.d.dir.x = p->u.d.dir.x * 0.3f + d.x * 0.7f;
    p->u.d.dir.y = p->u.d.dir.y * 0.3f + d.y * 0.7f;
    p->u.d.dir.z = p->u.d.dir.z * 0.3f + d.z * 0.7f,
    x = (((int)p->u.d.dir.x + x) * t) >> 12;
    y = (((int)p->u.d.dir.y + y) * t) >> 12;
    z = -((((int)p->u.d.dir.z + z) * t) >> 12);
    (o = &g_match)->wind.x = x * 0.00081f, o->wind.y = y * 0.00081f, o->wind.z = z * 0.00081f;
}
