/* @unit 8c0608c0-8c060bc0 @fill NOP -round=zero -speed */
/* The gust around one fighter, as it dies down. */
#include "game/sc_gameplay_defs.h"
typedef struct {
    float x;
    float y;
    float z;
} Vec3;
typedef struct {
    float x;
    float y;
    float z;
    float w;
} Vec4;
typedef struct {
    int kind;
    float angle;
    float dist;
    char unk_0C[0x10];
    union {
        int start[3];
        struct {
            int pad[2];
            Vec3 dir;
        } d;
    } u;
    float weight;
    Vec3 speed;
    int unk_40;
    int unk_44;
    int unk_48;
    int unk_4C;
    int unk_50;
    int unk_54;
    int unk_58;
    int unk_5C;
    int unk_60;
    int unk_64;
    int unk_68;
    int unk_6C;
} Scatter;
extern int rand_lfsr(void);
extern float math_vec3_length(Vec3 *v);
extern float math_floor(float x);
typedef struct {
    char unk_00[8];
    float scale;
    float yaw;
    float pitch;
    Vec3 out;
    char unk_20[4];
    float reach;
    Vec3 phase;
    char unk_34[4];
    float gust_phase_a;
    float gust_phase_b;
    char unk_40[12];
    float dist;
    float strength;
} Wander;
extern void wind_vector_from_angles(Vec3 *v, int r, float yaw, float pitch);
extern int syTmrGenGetCount(void);
extern int math_sin12_fixed(int);

#define GUST_WAVE_A 11
#define GUST_WAVE_B 5
#define GUST_WAVES 16
#define GUST_MIDDLE 3584
#define GUST_STEP_LEAST 3.0f
#define GUST_STEP_BACK 63
#define REACH_SCALE 1536.0f
#define REACH_NONE 8
#define YAW_STEP_SCALE 0.001f
#define PITCH_STEP_SCALE 0.001f
#define Y_LEAST 128
#define Z_LEAST 31
#define OUT_X_SCALE 0.00081f
#define OUT_Y_SCALE 0.00081f
#define OUT_Z_SCALE 0.00081f

void wind_update_fighter_gust(Wander *w)
{
    float yaw = w->yaw, pitch = w->pitch;
    int r, a, b;
    int x, y, z;
    int ix, iy, iz;
    float f, k, t;
    float fx, fy, fz;
    Vec4 v;
    Vec3 *d = (Vec3 *)&v;

    w->yaw += yaw * YAW_STEP_SCALE;
    w->pitch += pitch * PITCH_STEP_SCALE;
    yaw -= math_floor(yaw);
    pitch -= math_floor(pitch);
    r = w->reach * REACH_SCALE;
    if (r <= REACH_NONE) {
        w->out.x = 0.0f;
        w->out.y = 0.0f;
        w->out.z = 0.0f;
        return;
    }
    wind_vector_from_angles(d, r, pitch - 0.5f, yaw);
    w->dist = math_vec3_length(d);
    if (rand_lfsr() & SC_ROLL_4) {
        a = (int)(w->gust_phase_a + (rand_lfsr() & SC_ROLL_512) + GUST_STEP_LEAST) &
            SC_ANGLE_12_MASK;
        w->gust_phase_a = a;
        b = (int)(w->gust_phase_b + (rand_lfsr() & SC_ROLL_32)) & SC_ANGLE_12_MASK;
        w->gust_phase_b = b;
    } else {
        a = ((int)w->gust_phase_a + (unsigned char)rand_lfsr() - GUST_STEP_BACK) & SC_ANGLE_12_MASK;
        w->gust_phase_a = a;
        b = ((int)w->gust_phase_b + (syTmrGenGetCount() & SC_ROLL_128)) & SC_ANGLE_12_MASK;
        w->gust_phase_b = b;
    }
    f = (((math_sin12_fixed(a) * GUST_WAVE_A) + (math_sin12_fixed(b) * GUST_WAVE_B)) / GUST_WAVES +
         GUST_MIDDLE) /
        2;
    w->strength = f;
    x = w->phase.x = ((int)w->phase.x + (syTmrGenGetCount() & SC_ROLL_1024)) & 4095u;
    y = w->phase.y = ((int)w->phase.y + (rand_lfsr() & SC_ROLL_1024) + Y_LEAST) & SC_ANGLE_12_MASK;
    z = w->phase.z = ((int)w->phase.z + (rand_lfsr() & SC_ROLL_512) + Z_LEAST) & SC_ANGLE_12_MASK;
    x = math_sin12_fixed(x) * 2;
    y = math_sin12_fixed(y);
    z = math_sin12_fixed(z) << 1;
    k = f;
    k = k * (1.0f / 12288.0f);
    ix = (d->x + x) * k, iy = (d->y + y) * k;
    iz = (d->z + z) * k;
    t = w->scale;
    fx = ix;
    fx *= t;
    fy = t * iy * 0.5f;
    fz = iz * t;
    w->out.x = fx * OUT_X_SCALE;
    w->out.y = fy * OUT_Y_SCALE;
    w->out.z = fz * OUT_Z_SCALE;
}
