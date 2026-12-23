/* @unit 8c060bc0-8c060da0 @fill 00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    int kind, time;
    float speed, x, z;
    char unk_14[16];
    float reach, phase_x, phase_y, phase_z, unk_34, gust_phase_a, gust_phase_b;
    char unk_40[8];
    float angle, dist, unk_50;
} Blow;
typedef struct { char unk_00[48]; float x, y, z, w; } Bone;
typedef struct { Bone b[8], c[8], d[80], e[8]; } BSet;
typedef struct { char unk_0000[0x1d4]; Bone *was, *now; char unk_01DC[0x4400]; } Pose;
typedef struct Actor {
    char unk_0000[0x5c0c];
    int pose;
    char unk_5C10[0x128];
    struct Actor *other;
    char unk_5D3C[0x2244];
    Blow blow;
} Actor;
extern Pose g_fighter_models[];
extern float rand_lfsr_unit(void), math_atan2_turns(float, float);
extern int rand_lfsr(void);

/* Sets both actors up for a throw, along the way the limb `kind` moves. */
void wind_start_blow_gust(Actor *a, unsigned kind)
{
    char *b; int n;
    Bone *p, *q;
    Blow *other;
    float x, y, z;
    n = a->pose;
    if (kind < 6) {
        p = &((BSet *)g_fighter_models[n].was)->e[0];
        q = &((BSet *)g_fighter_models[n].now)->e[0];
    } else if (kind == 6) {
        p = &((BSet *)g_fighter_models[n].was)->e[1];
        q = &((BSet *)g_fighter_models[n].now)->e[1];
    } else if (kind == 7) {
        p = &((BSet *)g_fighter_models[n].was)->c[0];
        q = &((BSet *)g_fighter_models[n].now)->c[0];
    } else {
        p = &((BSet *)g_fighter_models[n].was)->d[0];
        q = &((BSet *)g_fighter_models[n].now)->d[0];
    }
    x = q->x - p->x;
    y = q->y; y -= p->y;
    z = q->z - p->z;
    b = (char *)&a->blow;
    other = &a->other->blow;
    ((Blow *)b)->kind = 7;
    ((Blow *)b)->time = 20;
    ((Blow *)b)->speed = sqrtf(x * x + y * y + z * z) * 0.75f;
    x *= 0.75f;
    z *= 0.75f;
    x += ((Blow *)b)->x * 0.25f;
    ((Blow *)b)->x = x;
    z += ((Blow *)b)->z * 0.25f;
    ((Blow *)b)->z = z;
    ((Blow *)b)->reach = ((Blow *)b)->dist = (rand_lfsr_unit() * 333.0f + 777.0f) * 0.9f;
    ((Blow *)b)->angle = (float)((int)(math_atan2_turns(((Blow *)b)->x, ((Blow *)b)->z) * 65536.0f) & 0xffff);
    ((Blow *)b)->phase_x = (float)rand_lfsr();
    ((Blow *)b)->phase_y = (float)rand_lfsr();
    ((Blow *)b)->phase_z = (float)rand_lfsr();
    ((Blow *)b)->gust_phase_a = (float)rand_lfsr();
    ((Blow *)b)->gust_phase_b = (float)rand_lfsr();
    *other = *(Blow *)b;
    ((Blow *)b)->speed *= 0.35f;
    ((Blow *)b)->dist *= 0.35f;
}
