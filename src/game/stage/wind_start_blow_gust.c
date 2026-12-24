/* @unit 8c060bc0-8c060da0 @fill 00 -round=zero -speed */
/* Starts the gust a swinging limb or weapon makes. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int kind, time;
    float speed, x, z;
    char unk_14[16];
    float reach, phase_x, phase_y, phase_z, unk_34, gust_phase_a, gust_phase_b;
    char unk_40[8];
    float angle, dist, unk_50;
} Blow;
typedef struct {
    char unk_00[48];
    float x, y, z, w;
} Bone;
typedef struct {
    Bone b[8], c[8], d[80], e[8];
} BSet;
typedef struct {
    char unk_0000[0x1d4];
    Bone *was, *now;
    char unk_01DC[0x4400];
} Pose;
typedef struct Actor {
    char unk_0000[0x5c0c];
    int side;
    char unk_5C10[0x128];
    struct Actor *opponent;
    char unk_5D3C[0x2244];
    Blow first_hit_shake; /* the fields of a gust; other files see this memory as a Shake */
} Actor;
extern Pose g_fighter_models[];
extern float rand_lfsr_unit(void), math_atan2_turns(float, float);
extern int rand_lfsr(void);

#define BLOW_KEEP 0.75f
#define OLD_BLOW_SHARE 0.25f
#define REACH_RANGE 333.0f
#define REACH_LEAST 777.0f
#define REACH_SCALE 0.9f
#define TIME 20
#define X_KEEP 0.75f
#define Z_KEEP 0.75f
#define SPEED_KEEP 0.35f
#define DIST_KEEP 0.35f

/* Starts a gust on both fighters, along the way the limb `kind` moves. */
void wind_start_blow_gust(Actor *a, unsigned kind)
{
    char *b;
    int n;
    Bone *p, *bone;
    Blow *other;
    float x, y, z;
    n = a->side;
    if (kind < 6) {
        p = &((BSet *)g_fighter_models[n].was)->e[0];
        bone = &((BSet *)g_fighter_models[n].now)->e[0];
    } else if (kind == 6) {
        p = &((BSet *)g_fighter_models[n].was)->e[1];
        bone = &((BSet *)g_fighter_models[n].now)->e[1];
    } else if (kind == 7) {
        p = &((BSet *)g_fighter_models[n].was)->c[0];
        bone = &((BSet *)g_fighter_models[n].now)->c[0];
    } else {
        p = &((BSet *)g_fighter_models[n].was)->d[0];
        bone = &((BSet *)g_fighter_models[n].now)->d[0];
    }
    x = bone->x - p->x;
    y = bone->y;
    y -= p->y;
    z = bone->z - p->z;
    b = (char *)&a->first_hit_shake;
    other = &a->opponent->first_hit_shake;
    ((Blow *)b)->kind = 7;
    ((Blow *)b)->time = TIME;
    ((Blow *)b)->speed = sqrtf(x * x + y * y + z * z) * BLOW_KEEP;
    x *= X_KEEP;
    z *= Z_KEEP;
    x += ((Blow *)b)->x * OLD_BLOW_SHARE;
    ((Blow *)b)->x = x;
    z += ((Blow *)b)->z * OLD_BLOW_SHARE;
    ((Blow *)b)->z = z;
    ((Blow *)b)->reach = ((Blow *)b)->dist =
        (rand_lfsr_unit() * REACH_RANGE + REACH_LEAST) * REACH_SCALE;
    ((Blow *)b)->angle =
        (float)((int)(math_atan2_turns(((Blow *)b)->x, ((Blow *)b)->z) * SC_ANGLE_UNITS) & 0xffff);
    ((Blow *)b)->phase_x = (float)rand_lfsr();
    ((Blow *)b)->phase_y = (float)rand_lfsr();
    ((Blow *)b)->phase_z = (float)rand_lfsr();
    ((Blow *)b)->gust_phase_a = (float)rand_lfsr();
    ((Blow *)b)->gust_phase_b = (float)rand_lfsr();
    *other = *(Blow *)b;
    ((Blow *)b)->speed *= SPEED_KEEP;
    ((Blow *)b)->dist *= DIST_KEEP;
}
