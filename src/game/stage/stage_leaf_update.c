/* @unit 8c07afa0-8c07bb20 -round=zero -speed */
/* A falling leaf. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    int unk_00[3];
    int texture; /* 0x0C */
    int unk_10[13];
    unsigned life; /* 0x44 */
    float chance, height; /* 0x48 */
    float low[2], high[2]; /* 0x50 */
    int deep; /* 0x60 */
    float floor; /* 0x64 */
} Source;
typedef struct {
    float a, b, c;
    short kind;
    char unk_0E, unk_0F;
    char unk_10, unk_11, unk_12;
    unsigned char shade; /* 0x13 */
    Source *source; /* 0x14 */
    unsigned char blue, green, red, alpha; /* 0x18 */
    unsigned unk_1C;
    int unk_20[2];
    float height;
    int unk_2C;
    void *shape; /* 0x30 */
    char unk_34[68];
    float x, y, z; /* 0x78 */
    int unk_84;
    unsigned rest; /* 0x88 */
    int age; /* 0x8C */
    int unk_90;
    int texture; /* 0x94 */
} Leaf;
typedef struct {
    float xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw, x, y, z, w;
} Place;
typedef struct {
    int index;
    float depth;
    int unk_08[2];
} Hit;
typedef struct {
    int active;
    char unk_04[0x86d8];
} Player;
typedef struct {
    Place *bones;
    char unk_04[17880];
} Body;
typedef struct {
    char unk_0000[0x414];
    float wind_x, wind_y, wind_z;
    char unk_0420[0x86dc - 0x420];
} Mover;
extern Task *g_task_current;
extern Leaf *g_task_current_work;
extern Hit g_particle_hit_spheres[];
extern Player g_fighters_active[2];
extern Body g_fighter_model_bones[2];
extern Mover g_fighters[2];
extern int g_system_demo_kind;
extern Vec3 g_wind_vector;
extern int syTmrGenGetCount(void), rand_lfsr(void), rand(void);
extern float rand_lfsr_unit(void);
extern int ring_is_outside(float x, float z);
extern void task_destroy(Task *, int);
extern int math_point_in_cylinder(float *at, float *point, float radius, float low, float high);
extern float math_distance_3d(float *, float *);

#define MILLI(n) ((n)*0.001f)

#define FIGHTER_REACH_DEMO 2.4f
#define FIGHTER_REACH 1.2f
#define GONE_BELOW (-1.5f)
#define KILL_CHANCE_AGE 0x600
#define ANGLE_12_SCALE 4095.0f
#define QUARTER_TURN_BITS 1023
#define QUARTER_TURN_12 1024
#define DRAG_SHIFT 7
#define FALL_WAVE_SIZE 10
#define FALL_WAVE_SHIFT 10
#define FALL_WAVE_SCALE 0.001f
#define SIGN_BIT 0x80000000
#define WIND_SHARE 0.01f
#define MOVE_SCALE 0.0625f
#define SHADOW_ALPHA (100.0f / 255.0f)
#define NEAR_FLOOR 0.016f
#define BELOW_FLOOR (-0.15f)
#define TUMBLE_CHANCE 0.19f
#define TUMBLE_TURN 3.0f
#define STILL_KEEP 0.1f
#define REST_FRAMES 32
#define MELT_ALPHA_STEP 7
#define FULL_LIGHT 255
#define FULL_LIGHT_F 255.0f
#define HIGH_DARKENING 6.4f
#define LOW_DARKENING 100.0f
#define LEAF_Y_KEEP 0.8f
#define LEAF_STEP_RANGE 0.2f
#define TURN_X_OFFSET 0.009521484375f
#define TURN_Y_OFFSET 0.006591796875f
#define TURN_Z_OFFSET 0.003173828125f
#define VEL_X_STEP_SCALE 0.0078125f
#define VEL_Z_STEP_SCALE 0.0078125f
#define VEL_X_MOST 0.016f
#define VEL_X_LEAST (-0.016f)
#define VEL_X_KEEP 0.921875f
#define VEL_Z_MOST 0.016f
#define VEL_Z_LEAST (-0.016f)
#define VEL_Z_KEEP 0.921875f
#define TURN_X_STEP_LEAST 66
#define TURN_X_STEP_SCALE 0.000244140625f
#define TURN_Z_STEP_LEAST 66
#define TURN_Z_STEP_SCALE 0.000244140625f
#define LEAF_X_SCALE 0.35f
#define LEAF_Z_KEEP 0.08f

/* A leaf on its way: it drifts, runs into the fighters, and lands. */
void stage_leaf_update(void)
{
    unsigned covered;
    int part;
    int inside;
    Task *t = g_task_current;
    Leaf *leaf = g_task_current_work;
    Source *s = (Source *)(t->parent + 1);
    float vel_z;
    int who = 2;
    unsigned u;
    float wind_x_abs;
    unsigned i;
    float reach = g_system_demo_kind ? FIGHTER_REACH_DEMO : FIGHTER_REACH;
    Vec3 *wind;
    float x;
    float turn_y;
    float vel_x;
    float vel_y;
    float turn_x;
    float y;
    unsigned state;
    float z;
    float leaf_height;
    float wind_x;
    float wind_z;
    unsigned v;
    unsigned col;
    float turn_z;
    float wind_z_abs;

    /* Old leaves disappear once they are out of sight. */
    s->texture = leaf->texture;
    leaf->age++;
    if (leaf->age > s->life) {
        float leaf_height = leaf->height;
        if (leaf_height < GONE_BELOW || leaf_height > s->height) {
            if (rand_lfsr() - leaf->age < KILL_CHANCE_AGE)
                goto end;
        }
    }
    wind = &g_wind_vector;
    /* A fighter who touches the leaf pushes it. */
    state = 0;
    for (i = 0; i < 2; i++) {
        Place *bones = g_fighter_model_bones[i].bones;
        if (g_fighters_active[i].active &&
            math_point_in_cylinder(&bones[3].x, &t->pos.x, reach, s->low[i], s->high[i])) {
            Hit *hit;
            int bone;
            who = i ^ 1;
            for (hit = g_particle_hit_spheres, bone = hit->index; bone >= 0;
                 hit++, bone = hit->index) {
                if (math_distance_3d(&bones[bone].x, &t->pos.x) < hit->depth) {
                    int above = t->pos.y - bones[bone].y;
                    int size = hit->depth;
                    if (above > 0.7f * size) {
                        if (above > 0.9f * size)
                            state = 3;
                        else
                            state = 2;
                    } else
                        state = 1;
                    break;
                }
            }
            if (state) {
                i = 2;
                if (t->pos.y > MILLI(50)) {
                    if (state > 1) {
                        if (state == 3)
                            leaf->y = 0.0f;
                        else
                            leaf->y *= LEAF_Y_KEEP;
                    }
                    leaf->a = leaf->a + rand_lfsr_unit() * 0.6f;
                    leaf->c += rand_lfsr_unit() * LEAF_STEP_RANGE;
                    leaf->x *= -0.5f;
                    leaf->z *= -0.5f;
                } else {
                    leaf->x = 0.0f;
                    leaf->z = 0.0f;
                }
            }
        }
    }
    /* Turn a little, then add the wind and the resistance of the air. */
    vel_x = rand_lfsr_unit();
    vel_y = rand_lfsr_unit();
    vel_z = rand_lfsr_unit();
    turn_x = leaf->a;
    turn_y = leaf->b;
    turn_z = leaf->c;
    turn_x = turn_x + vel_x * 0.031005859375f + TURN_X_OFFSET;
    turn_y = turn_y + vel_y * 0.031005859375f + TURN_Y_OFFSET;
    turn_z = turn_z + vel_z * 0.031005859375f + TURN_Z_OFFSET;
    u = (unsigned)(turn_x * ANGLE_12_SCALE) & QUARTER_TURN_BITS;
    v = (unsigned)(turn_z * ANGLE_12_SCALE) & QUARTER_TURN_BITS;
    if (who == 2) {
        wind_x = wind->x;
        wind_z = wind->z;
        wind_x_abs = fabsf(wind_x);
        wind_z_abs = fabsf(wind_z);
    } else {
        wind_x = g_fighters[who].wind_x;
        wind_z = g_fighters[who].wind_z;
    }
    leaf->x = leaf->x + wind_x * WIND_SHARE;
    leaf->z = leaf->z + wind_z * WIND_SHARE;
    y = t->pos.y;
    vel_x = leaf->x;
    vel_z = leaf->z;
    if (y > 0.08f) {
        unsigned p = u >> DRAG_SHIFT;
        unsigned q = (QUARTER_TURN_12 - v) >> DRAG_SHIFT;
        vel_x -= (p + 1.0f) * vel_x * VEL_X_STEP_SCALE;
        vel_z -= (q + 1.0f) * vel_z * VEL_Z_STEP_SCALE;
    } else {
        if (vel_x > VEL_X_MOST || vel_x < VEL_X_LEAST)
            vel_x *= VEL_X_KEEP;
        if (vel_z > VEL_Z_MOST || vel_z < VEL_Z_LEAST)
            vel_z *= VEL_Z_KEEP;
    }
    if (!state) {
        unsigned sign = SIGN_BIT;
        int p, q;
        part = vel_x * SC_MILLI;
        p = part;
        q = leaf->x * SC_MILLI;
        p &= sign;
        q &= sign;
        if (p != q)
            vel_x = 0.0f;
        p = vel_z * SC_MILLI;
        q = leaf->z * SC_MILLI;
        p = p & sign;
        q &= sign;
        if (p != q)
            vel_z = 0.0f;
    }
    /* Falling. */
    vel_y = leaf->y;
    vel_y +=
        rand_lfsr_unit() * 0.127f -
        ((((u + v) & QUARTER_TURN_BITS) * FALL_WAVE_SIZE) >> FALL_WAVE_SHIFT) * FALL_WAVE_SCALE +
        MILLI(-55);
    if (t->pos.y < 0.5f && vel_y < leaf->y && rand_lfsr_unit() < 0.05f)
        vel_y = leaf->y + (vel_y - leaf->y) * 3.0f;
    if (vel_y > MILLI(752))
        vel_y = MILLI(752);
    else if (vel_y < MILLI(-48))
        vel_y = MILLI(-48);
    x = t->pos.x;
    y = t->pos.y;
    z = t->pos.z;
    leaf->x = vel_x;
    leaf->y = vel_y;
    leaf->z = vel_z;
    if (vel_x > MILLI(15) || vel_x < MILLI(-15))
        t->pos.x = x + vel_x * MOVE_SCALE;
    if (vel_z > MILLI(15) || vel_z < MILLI(-15))
        t->pos.z = z + vel_z * MOVE_SCALE;
    if (vel_y > MILLI(15) || vel_y < MILLI(-15))
        t->pos.y = y - vel_y * MOVE_SCALE;
    y = t->pos.y;
    if (y < 1.0f) {
        covered = ring_is_outside(t->pos.x, t->pos.z);
        inside = covered;
        if (inside || y < 0.0f)
            leaf->shade = 0;
        else {
            float alpha = leaf->alpha * (SHADOW_ALPHA);
            unsigned shade_level;
            shade_level = (1.0f - y) * alpha;
            leaf->shade = shade_level;
        }
    }
    /* On the floor: tumble on in a strong wind, else lie still and fade. */
    if (y < NEAR_FLOOR) {
        if (!inside && y > -0.5f) {
            if (y < BELOW_FLOOR)
                goto end;
            turn_x = 0.0f;
            vel_x = fabsf(vel_x);
            vel_z = fabsf(vel_z);
            if (vel_x > MILLI(40) || vel_z > MILLI(40)) {
                unsigned random;
                t->pos.y = MILLI(26);
                random = rand_lfsr();
                turn_x += ((random & 255) + TURN_X_STEP_LEAST) * TURN_X_STEP_SCALE;
                random = (random >> 8) & 127;
                turn_z += (random + TURN_Z_STEP_LEAST) * TURN_Z_STEP_SCALE;
                if (!leaf->rest) {
                    if (vel_x > MILLI(180))
                        leaf->x = leaf->x * LEAF_X_SCALE;
                    if (vel_z > MILLI(180))
                        leaf->z = leaf->z * 0.35f;
                    leaf->rest++;
                }
                if ((rand() & SC_ROLL_32768) * SC_RAND_TO_UNIT < TUMBLE_CHANCE) {
                    switch (rand_lfsr() & SC_ROLL_4) {
                    case 0:
                        leaf->x = -(leaf->x * TUMBLE_TURN);
                        break;
                    case 1:
                        leaf->z += leaf->x * TUMBLE_TURN;
                        break;
                    case 2:
                        leaf->z -= leaf->x * TUMBLE_TURN;
                        break;
                    case 3:
                        leaf->x *= 0.08f;
                        break;
                    }
                }
                if (rand_lfsr_unit() < TUMBLE_CHANCE) {
                    switch (rand() & SC_ROLL_4) {
                    case 0:
                        leaf->z = -(leaf->z * TUMBLE_TURN);
                        break;
                    case 1:
                        leaf->x += leaf->z * TUMBLE_TURN;
                        break;
                    case 2:
                        leaf->x -= leaf->z * TUMBLE_TURN;
                        break;
                    case 3:
                        leaf->z *= LEAF_Z_KEEP;
                        break;
                    }
                }
                leaf->y = MILLI(-2304);
            } else {
                t->pos.y = 0.0f;
                turn_z = 0.0f;
                turn_y = leaf->b;
                leaf->x *= 0.1f;
                leaf->z = leaf->z * STILL_KEEP;
                leaf->y = 0.0f;
            }
        } else {
            leaf->shade = 0;
            if (!s->deep) {
                if (y < s->floor) {
                    if (++leaf->rest > REST_FRAMES)
                        goto end;
                    turn_x = 0.0f;
                    turn_z = (unsigned)((syTmrGenGetCount() & SC_ROLL_128) - 64) * 0.000244140625f;
                    leaf->x = leaf->y = leaf->z = 0.0f;
                } else if (leaf->rest)
                    leaf->rest = leaf->rest - 1;
            } else if (y < 0.0f) {
                x = y * 102.4f + FULL_LIGHT_F;
                if (x < 1.0f)
                    goto end;
                leaf->alpha = (int)x;
            }
        }
    } else if (leaf->rest)
        leaf->rest--;
    /* Darker near the floor, and high up. */
    col = FULL_LIGHT;
    if (leaf->rest)
        leaf->alpha = -((char)leaf->rest * MELT_ALPHA_STEP) + col;
    leaf->a = turn_x;
    leaf->b = turn_y;
    leaf->c = turn_z;
    y = t->pos.y;
    if (y > 2.0f) {
        y -= 2.0f;
        if (y > 20.0f)
            y = 20.0f;
        col = FULL_LIGHT_F - y * HIGH_DARKENING;
        goto paint;
    }
    if (y > 0.5f) {
    paint:
        leaf->green = leaf->blue = col;
        leaf->red = col;
    } else if (s->deep) {
        if (y < 0.0f)
            y = 0.0f;
        col = FULL_LIGHT_F - (0.5f - y) * LOW_DARKENING;
        leaf->blue = col;
        leaf->green = col;
        leaf->red = col;
        goto done;
    }
done:
    return;
end:
    task_destroy(t, 0);
}
