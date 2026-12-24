/* @unit 8c05fdc0-8c060160 -round=zero -speed */
/* Wind that blows along the line between the fighters. */
#include "game/wind.h"
#include "game/sc_gameplay_defs.h"
typedef struct {
    char unk_000[0x2cc];
    Vec3 wind;
} World;
typedef struct {
    char unk_00[0x30];
    Vec3 pos;
} Body;
typedef struct {
    char unk_0000[0x5c30];
    int character;
    char unk_5C34[0x17c];
    Body *root_matrix;
    char unk_5DB4[0x1e50];
    int attack;
    char unk_7C08[0x4c];
    int is_running, reaction;
    char unk_7C5C[0xf8];
    float life;
    char unk_7D58[0x984];
} Player;
extern World g_match;
extern Player g_fighters[];
extern int syTmrGenGetCount(void), math_sin12_fixed(int);
extern void math_vec3_normalize(Vec3 *);
typedef struct {
    float x, y, z, w;
} Vec4f;

/* The strength of the wind is made of two slow waves around a middle value. */
#define GUST_WAVE_A 11
#define GUST_WAVE_B 5
#define GUST_WAVES 16
#define GUST_MIDDLE 3584
#define WIND_KEEP 0.3f
#define WIND_FOLLOW 0.7f
#define WIND_SCALE 0.00081f
#define GUST_STEP_LEAST 3
#define GUST_STEP_BACK 63
#define NEARNESS 43210.0f
#define NEARNESS_FALLOFF 0.765f
#define FIXED_SHIFT 12

#define Y_LEAST 128
#define Z_LEAST 31

void wind_update_between_fighters(void)
{
    int b, t, a;
    int x, y, z;
    int m, n;
    float f;
    Player *player, *u;
    World *world;
    Vec4f d, e;
    register int work = (int)&g_wind_state;
    Scatter *p = (Scatter *)work;
    if (rand_lfsr() & SC_ROLL_4) {
        a = p->gust_phase_a =
            ((rand_lfsr() & SC_ROLL_512) + p->gust_phase_a + GUST_STEP_LEAST) & SC_ANGLE_12_MASK,
        b = p->gust_phase_b = ((rand_lfsr() & SC_ROLL_32) + p->gust_phase_b) & SC_ANGLE_12_MASK;
    } else {
        a = p->gust_phase_a =
            ((unsigned char)rand_lfsr() + p->gust_phase_a - GUST_STEP_BACK) & SC_ANGLE_12_MASK,
        b = p->gust_phase_b =
            ((syTmrGenGetCount() & SC_ROLL_128) + p->gust_phase_b) & SC_ANGLE_12_MASK;
    }
    t = math_sin12_fixed(a) * GUST_WAVE_A, t += math_sin12_fixed(b) * GUST_WAVE_B;
    t /= GUST_WAVES;
    t = (t + GUST_MIDDLE) / 2;
    *(float *)p->strength = (float)t;
    x = p->noise_phase_x =
        ((syTmrGenGetCount() & SC_ROLL_1024) + p->noise_phase_x) & SC_ANGLE_12_MASK,
    y = p->noise_phase_y =
        ((rand_lfsr() & SC_ROLL_1024) + p->noise_phase_y + Y_LEAST) & SC_ANGLE_12_MASK;
    z = p->noise_phase_z =
        ((rand_lfsr() & SC_ROLL_512) + p->noise_phase_z + Z_LEAST) & SC_ANGLE_12_MASK;
    x = math_sin12_fixed(x) * 2;
    y = math_sin12_fixed(y);
    z = math_sin12_fixed(z) * 2;
    if (g_fighters[1].character == SC_CHAR_INFERNO) {
        u = &g_fighters[0], player = &g_fighters[1];
    } else if (g_fighters[0].character == SC_CHAR_INFERNO) {
        u = &g_fighters[1], player = &g_fighters[0];
    } else {
        u = &g_fighters[0], player = &g_fighters[1];
        m = (u->is_running != 0) + (u->attack != 0) - (u->reaction != SC_REACTION_NONE) +
            (u->life > player->life);
        n = (player->is_running != 0) + (player->attack != 0) -
            (player->reaction != SC_REACTION_NONE) + (player->life > u->life);
        if (m < n) {
            u = &g_fighters[1], player = &g_fighters[0];
        }
    }
    d.x = player->root_matrix->pos.x - u->root_matrix->pos.x;
    d.y = player->root_matrix->pos.y - u->root_matrix->pos.y;
    d.z = player->root_matrix->pos.z - u->root_matrix->pos.z;
    d.w = 0.0f;
    f = math_vec3_length((Vec3 *)&d);
    math_vec3_normalize((Vec3 *)&d);
    f = NEARNESS / (f * f * NEARNESS_FALLOFF);
    d.x *= f;
    d.y = d.y * f;
    d.z = d.z * f;
    p->u.d.dir.x = p->u.d.dir.x * WIND_KEEP + d.x * WIND_FOLLOW;
    p->u.d.dir.y = p->u.d.dir.y * WIND_KEEP + d.y * WIND_FOLLOW;
    p->u.d.dir.z = p->u.d.dir.z * WIND_KEEP + d.z * WIND_FOLLOW,
    x = (((int)p->u.d.dir.x + x) * t) >> FIXED_SHIFT;
    y = (((int)p->u.d.dir.y + y) * t) >> FIXED_SHIFT;
    z = -((((int)p->u.d.dir.z + z) * t) >> FIXED_SHIFT);
    (world = &g_match)->wind.x = x * WIND_SCALE, world->wind.y = y * WIND_SCALE,
             world->wind.z = z * WIND_SCALE;
}
