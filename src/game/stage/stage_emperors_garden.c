/* @unit 8c068680-8c069d60 -round=zero -speed */
/* Sets up the Emperor's Garden and its falling petals. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int state;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38;
    unsigned int age;
} Task;

typedef struct {
    int unk_00[12];
    float x, y, z, w;
} Joint;

typedef struct {
    char unk_00[0x1d4];
    Joint *joints;
    char unk_1d8[0x45dc - 0x1d8];
} PlayerEntry;

typedef struct {
    char unk_00[0x414];
    float wind_x;
    float wind_y;
    float wind_z;
    char unk_420[0x5d98 - 0x420];
    int active;
    char unk_5d9c[0x86dc - 0x5d9c];
} FighterEntry;

typedef struct {
    int bone;
    float radius;
    int unk_08, unk_0C;
} HitSphere;

typedef struct {
    int a, b, c, d;
} AreaQuad;
typedef struct {
    void *image;
    int ta2, ta3;
    int kind, most;
    int timer; /* 0x14 */
    int fail_cnt; /* 0x18 */
    int quiet; /* 0x1C */
    unsigned int life; /* 0x20 */
    float rate; /* 0x24 */
    float max_z; /* 0x28 */
    float min_y[2]; /* 0x2C */
    float max_y[2]; /* 0x34 */
    union {
        struct {
            float area_x, area_y, area_z, area_size;
        } f;
        AreaQuad quad;
    } q;
    void *table; /* 0x4C */
} Work;

typedef struct {
    char pad[64];
    Work work;
} ParentTask;

typedef struct {
    float rx, ry, rz; /* 0x00 */
    short ta_list;
    unsigned char rotation_mode, fade_ease;
    unsigned char point_count, unk_11, own_points, alpha2; /* 0x10 */
    int unk_14;
    unsigned char blue, unk_19, unk_1A, alpha;
    unsigned char offset_blue, offset_green, offset_red, unk_1F;
    float px, py, pz; /* 0x20 */
    int unk_2C;
    void *table; /* 0x30 */
    char unk_34[0x44];
    float vx, vy, vz; /* 0x78 */
    int unk_84;
    unsigned int ground_cnt; /* 0x88 */
    unsigned int age; /* 0x8C */
    int unk_90;
    int flag94; /* 0x94 */
} Petal;

typedef struct {
    float x, y, z;
} Wind;

typedef struct {
    float m[12];
    float tx, ty, tz, tw;
} Mat4;

typedef struct {
    char unk_00[0xfc];
    float view_pitch, view_yaw, view_roll; /* 0xFC */
    char unk_108[0x34];
    float eye_x, eye_y, eye_z; /* 0x13C */
} CamData;

extern Task *g_task_current;
extern void *g_task_current_work;
extern int g_task_paused;
extern int g_task_active_count;
extern int g_task_capacity;
extern int g_system_mode;
extern int g_system_demo_kind;
extern Wind g_wind_vector;
extern PlayerEntry g_fighter_models[];
extern FighterEntry g_fighters[];
extern HitSphere g_particle_hit_spheres[];
extern CamData g_camera_state;
extern unsigned int *g_vertex_buffer_desc;
extern char k_task_name_stage_petal[];

extern int rand_lfsr(void);
extern float rand_lfsr_unit(void);
extern int math_point_in_cylinder(float *a, float *b, float r, float miny, float maxy);
extern float math_distance_3d(float *a, float *b);
extern float math_hypot_2d(float dx, float dz);
extern int ring_is_outside(float x, float z);
extern float floorf(float v);
extern void task_destroy(Task *t, int flag);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern int syTmrGenGetCount(void);
extern int rand(void);
extern float math_sin_turns(float a);
extern float math_get_last_cos(void);
extern void math_mtx_rot_zyx(float *m, float ax, float ay, float az);
extern unsigned int syTmrGetCount(void);

#define FIGHTER_REACH_DEMO 1.9f
#define FIGHTER_REACH 1.2f
#define KILL_CHANCE_AGE 1536
#define STICK_HEIGHT 0.7f
#define STICK_TOP 0.9f
#define FALL_KEEP 0.8f
#define FLOOR_TOP 0.0499999933f
#define ROLL_ON_HIT_X 0.6f
#define ROLL_ON_HIT_Z 0.2f

/* The petal turns as it moves. */
#define TURN_NOISE (133.0f / 4096.0f)
#define TURN_STEP_X (99.0f / 4096.0f)
#define TURN_STEP_Y (97.0f / 4096.0f)
#define TURN_STEP_Z (93.0f / 4096.0f)
#define ANGLE_12_SCALE 4095.0f
#define QUARTER_TURN_BITS 1023
#define QUARTER_TURN_12 1024
#define DRAG_SHIFT 7
#define DRAG_STEP (1.0f / 128.0f)
#define FIGHTER_NEARNESS_SCALE 0.1f
#define SLOWEST_SIDE_SPEED 0.016f
#define SIGN_BIT 0x80000000
#define FALL_WAVE_SIZE 12
#define FALL_WAVE_SHIFT 10
#define FALL_WAVE_SCALE 0.001f
#define FASTEST_FALL 0.30399998f
#define FASTEST_RISE (-0.016f)
#define STILL_SPEED 0.0149999995f
#define MOVE_SCALE 0.0625f
#define SHADOW_ALPHA (80.0f / 255.0f)
#define NEAR_FLOOR 0.016f
#define BELOW_FLOOR (-0.15f)
#define RESTING_HEIGHT 0.025999998f
#define RESTING_FALL (-2.3039998f)
#define DEEPEST (-0.7f)
#define REST_FRAMES 32
#define MELT_ALPHA_STEP 7
#define FADE_IN_ALPHA_STEP 6.3749998f /* 255/40 */
#define SHADE_PER_HEIGHT 20.0f
#define SHADE_MOST 255

#define VEL_X_KEEP (59.0f / 64.0f)
#define VEL_Z_KEEP (59.0f / 64.0f)

#define SCREEN_X_LIMIT 660.0f
#define SCREEN_Y_LIMIT 500.0f
#define VIEW_Z_LIMIT (-1.5f)
#define OLD_Y_LIMIT 0.08f
#define VEL_Y_STEP_OFFSET 0.058999994f
#define AGE_LIMIT 40
#define FULL_ALPHA 255

/* Moves one falling petal: it turns at random, is brushed aside by fighters, drifts with the wind and theirs, falls
 * slower the flatter it lies, and rests on the ground until it fades. Petals that leave the screen or live too long
 * are removed. */
void stage_petal_update(void)
{
    Task *t = g_task_current;
    Petal *petal = (Petal *)g_task_current_work;
    float y;
    float vel_y;
    Work *w = &((ParentTask *)t->parent)->work;
    Wind *wind;
    int hit_player = 2;
    float rad;
    int hit;
    unsigned int i;
    HitSphere *col;
    float rand_x, rand_y, rand_z;
    float turn_x, turn_y, turn_z;
    float next_x, next_y, next_z;
    unsigned int ang_x, ang_z;
    float vel_x, vel_z;

    /* SHC regalloc barrier */
    if (0U) {
        if (g_task_paused && (petal = 0)) {
        }
        *(int *)g_task_paused = g_task_active_count;
    } /* SHC regalloc barrier */
    if (g_system_demo_kind)
        rad = FIGHTER_REACH_DEMO;
    else
        rad = FIGHTER_REACH;

    for (;;) {
        break;
    } /* SHC regalloc barrier */
    petal->age++;
    /* Too old: remove it once nobody sees it. */
    if (petal->age > w->life) {
        if (petal->flag94) {
            float view_z = petal->pz;
            float invz, screen_x, screen_y;
            if (view_z < 0.0f) {
                goto kill;
            } else {
                invz = 1.0f / view_z;
                screen_x = petal->px * invz + SC_VIEW_CENTER_X;
                screen_y = petal->py * invz + SC_VIEW_CENTER_Y;
                if (screen_x > SCREEN_X_LIMIT)
                    goto kill;
                /* SHC regalloc barrier */
                if (screen_y > SCREEN_Y_LIMIT) {
                    if (0U) {
                        *(volatile float *)&g_task_paused = screen_y;
                        *(volatile float *)&g_task_paused = screen_y;
                    }
                    for (;;) {
                        break;
                    }
                    goto kill;
                }
            }
        }
        {
            float view_z = petal->pz;
            if (view_z < VIEW_Z_LIMIT || view_z > w->max_z) {
                if ((int)(rand_lfsr() - petal->age) < KILL_CHANCE_AGE)
                    goto kill;
            }
        }
    }

    /* Does it touch a fighter? 1 is low on a joint, 2 near the top, 3 at the top. */
    wind = &g_wind_vector;
    hit = 0;
    i = 0;
    /* SHC regalloc barrier */
    if (0U) {
        *(volatile float *)&g_task_paused = 0.7f;
        *(volatile float *)&g_task_paused = 0.7f;
        *(volatile float *)&g_task_paused = 0.9f;
        *(volatile float *)&g_task_paused = 0.9f;
        *(volatile int *)&g_task_paused = (int)rand_lfsr_unit;
        *(volatile int *)&g_task_paused = 2;
    } /* SHC regalloc barrier */
    for (; i < 2; i = i + 1) {
        Joint *joints = g_fighter_models[i].joints;
        if (g_fighters[i].active &&
            math_point_in_cylinder(&joints[3].x, &t->x, rad, w->min_y[i], w->max_y[i])) {
            int bone;
            col = g_particle_hit_spheres;
            hit_player = i ^ 1;
            bone = col->bone;
            while (bone >= 0) {
                if (math_distance_3d(&joints[bone].x, &t->x) < col->radius) {
                    int above_int = (int)(t->y - joints[bone].y);
                    int radius = (int)col->radius;
                    float above = (float)above_int;
                    float radius_f = (float)radius;
                    /* SHC regalloc barrier */
                    if (0U) {
                        *(volatile int *)&g_task_paused = radius;
                        *(volatile float *)&g_task_paused = radius_f;
                    } /* SHC regalloc barrier */
                    if (above > radius_f * STICK_HEIGHT) {
                        /* SHC regalloc barrier */
                        if (0U) {
                            *(volatile float *)&g_task_paused = 0.7f;
                        } /* SHC regalloc barrier */
                        if (above > radius_f * STICK_TOP)
                            hit = 3;
                        else
                            hit = 2;
                    } else {
                        hit = 1;
                    }
                    break;
                }
                col++;
                bone = col->bone;
            }
            /* SHC regalloc barrier */
            if (0U) {
                *(volatile int *)&g_task_paused = (int)col + (int)col;
            } /* SHC regalloc barrier */
            if (hit) {
                i = 2;
                if (t->y > FLOOR_TOP) {
                    if ((unsigned int)hit > 1) {
                        if (hit == 3)
                            petal->vy = 0.0f;
                        else
                            petal->vy *= FALL_KEEP;
                    }
                    {
                        Petal *self = petal;
                        self->rx += rand_lfsr_unit() * ROLL_ON_HIT_X;
                        self->rz += rand_lfsr_unit() * ROLL_ON_HIT_Z;
                        self->vx *= -0.5f;
                        self->vz *= -0.5f;
                    }
                } else {
                    petal->vx = 0.0f;
                    petal->vz = 0.0f;
                }
            }
        }
    }

    /* SHC regalloc barrier */
    if (0U) {
        *(volatile int *)&g_task_paused =
            (int)i + (int)i + (int)hit + (int)hit + (int)hit + (int)hit;
        *(volatile float *)&g_task_paused = rad;
    } /* SHC regalloc barrier */
    rand_x = rand_lfsr_unit();
    rand_y = rand_lfsr_unit();
    rand_z = rand_lfsr_unit();
    {
        Petal *self = petal;
        turn_y = self->ry;
        if (0U) {
            *(volatile float *)&g_task_paused = turn_y;
        } /* SHC regalloc barrier */
        turn_z = self->rz;
        turn_x = self->rx;
        next_x = turn_x + rand_x * (TURN_NOISE) + (TURN_STEP_X);
        next_y = turn_y + rand_y * (TURN_NOISE) + (TURN_STEP_Y);
        next_z = turn_z + rand_z * (TURN_NOISE) + (TURN_STEP_Z);
        ang_x = (unsigned int)(next_x * ANGLE_12_SCALE) & QUARTER_TURN_BITS;
        ang_z = (unsigned int)(next_z * ANGLE_12_SCALE) & QUARTER_TURN_BITS;
        /* SHC regalloc barrier */
        if (0U) {
            *(volatile int *)&g_task_paused = 1023;
            *(volatile int *)&g_task_paused = 1023;
            *(volatile int *)&g_task_paused = 1023;
        } /* SHC regalloc barrier */
        if (0U) {
            math_get_last_cos();
            *(volatile int *)&g_task_paused = (int)self;
            *(volatile int *)&g_task_paused = (int)ang_x + (int)ang_x;
            *(volatile int *)&g_task_paused = (int)ang_z + (int)ang_z;
            *(volatile float *)&g_task_paused = turn_z;
        }
    }

    /* The wind, plus the wind from the weapon of a fighter that is near. */
    if (hit_player == 2) {
        turn_x = wind->x;
        turn_z = wind->z;
    } else {
        Joint *joint = g_fighter_models[hit_player].joints + 96;
        float nearness = math_hypot_2d(t->x - joint->x, t->z - joint->z) * FIGHTER_NEARNESS_SCALE;
        nearness = 1.0f - nearness;
        if (nearness > 0.0f) {
            next_x = g_fighters[hit_player].wind_x * nearness + wind->x;
            next_z = wind->z + g_fighters[hit_player].wind_z * nearness;
        } else {
            next_x = wind->x;
            next_z = wind->z;
        }
    }

    {
        Petal *self = petal;
        float old_y;
        self->vx += turn_x * (DRAG_STEP);
        for (;;) {
            break;
        } /* SHC regalloc barrier */
        self->vz += turn_z * (DRAG_STEP);
        old_y = t->y;
        vel_x = self->vx;
        vel_z = self->vz;
        if (0U) {
            *(volatile float *)&g_task_paused = vel_x;
        } /* SHC regalloc barrier */
        if (old_y > OLD_Y_LIMIT) {
            unsigned int drag_x = ang_x >> DRAG_SHIFT;
            unsigned int drag_z = (QUARTER_TURN_12 - ang_z) >> DRAG_SHIFT;
            vel_x -= ((float)drag_x + 1.0f) * vel_x * (DRAG_STEP);
            vel_z -= ((float)drag_z + 1.0f) * vel_z * (DRAG_STEP);
            if (0U) {
                *(volatile int *)&g_task_paused = drag_x;
            } /* SHC regalloc barrier */
        } else {
            if (vel_x > SLOWEST_SIDE_SPEED || vel_x < -SLOWEST_SIDE_SPEED)
                vel_x *= (VEL_X_KEEP);
            if (vel_z > SLOWEST_SIDE_SPEED || vel_z < -SLOWEST_SIDE_SPEED)
                vel_z *= (VEL_Z_KEEP);
        }
    }

    /* The wind alone never turns a petal round. */
    if (!hit) {
        int a = (int)(vel_x * SC_MILLI) & SIGN_BIT;
        int b = (int)(petal->vx * SC_MILLI) & SIGN_BIT;
        if (0U) {
            *(volatile int *)&g_task_paused = b;
        } /* SHC regalloc barrier */
        if (a != b)
            vel_x = 0.0f;
        {
            int c = (int)(vel_z * SC_MILLI);
            int nearness = (int)(petal->vz * SC_MILLI);
            if (0U) {
                *(volatile int *)&g_task_paused = c;
            } /* SHC regalloc barrier */
            if ((c & SIGN_BIT) != (nearness & SIGN_BIT))
                vel_z = 0.0f;
        }
        if (0U) {
            *(volatile float *)&g_task_paused = 1000.0f;
        } /* SHC regalloc barrier */
    }

    /* Fall. */
    vel_y = petal->vy;

    {
        vel_y +=
            (rand_lfsr_unit() * 0.14f -
             (float)((((ang_x + ang_z) & QUARTER_TURN_BITS) * FALL_WAVE_SIZE) >> FALL_WAVE_SHIFT) *
                 FALL_WAVE_SCALE -
             VEL_Y_STEP_OFFSET) *
            0.5f;
        if (vel_y > FASTEST_FALL)
            vel_y = FASTEST_FALL;
        else if (vel_y < FASTEST_RISE)
            vel_y = FASTEST_RISE;
    }

    {
        float old_x = t->x, old_y = t->y, old_z = t->z;
        if (0U) {
            *(volatile float *)&g_task_paused = old_z + old_z + old_x;
        } /* SHC regalloc barrier */
        {
            Petal *self = petal;
            self->vx = vel_x;
            self->vy = vel_y;
            self->vz = vel_z;
        }
        /* SHC regalloc barrier */
        if (0U) {
            *(volatile float *)&g_task_paused = 0.0149999995f;
            *(volatile float *)&g_task_paused = 0.0149999995f;
            *(volatile float *)&g_task_paused = 0.0149999995f;
            *(volatile float *)&g_task_paused = 0.0625f;
            *(volatile float *)&g_task_paused = 0.0625f;
        } /* SHC regalloc barrier */
        if (vel_x > STILL_SPEED || vel_x < -STILL_SPEED)
            t->x = old_x + vel_x * MOVE_SCALE;
        if (vel_z > STILL_SPEED || vel_z < -STILL_SPEED)
            t->z = old_z + vel_z * MOVE_SCALE;
        if (vel_y > STILL_SPEED || vel_y < -STILL_SPEED)
            t->y = old_y - vel_y * MOVE_SCALE;
    }

    y = t->y;
    if (y < 1.0f) {
        if (y < 0.0f) {
            petal->alpha2 = 0;
        } else {
            float f = (float)petal->alpha * (SHADOW_ALPHA);
            unsigned int a = (unsigned int)((1.0f - y) * f);
            petal->alpha2 = (unsigned char)a;
        }
    }

    /* On the ground it slides or lies still; past the edge it sinks. */
    if (y < NEAR_FLOOR) {
        if (y > -0.5f && !petal->flag94 && !ring_is_outside(t->x, t->z)) {
            if (y < BELOW_FLOOR) {
                goto kill;
            } else {
                next_x = 0.0f;
                {
                    float avx = fabsf(vel_x);
                    float avz = fabsf(vel_z);
                    if (avx > SLOWEST_SIDE_SPEED || avz > SLOWEST_SIDE_SPEED) {
                        if (0U) {
                            *(volatile float *)&g_task_paused = avx;
                        } /* SHC regalloc barrier */
                        t->y = RESTING_HEIGHT;
                        next_z += rand_lfsr_unit();
                        next_z -= floorf(next_z);
                        petal->vy = RESTING_FALL;
                    } else {
                        t->y = 0.0f;
                        next_z = 0.0f;
                        next_y = petal->ry;
                        petal->vy = 0.0f;
                    }
                }
            }
        } else {
            petal->alpha2 = 0;
            if (y < DEEPEST) {
                Petal *self;
                if (++petal->ground_cnt > REST_FRAMES)
                    goto kill;
                next_x = 0.0f;
                next_z = (float)((unsigned int)((syTmrGenGetCount() & SC_ROLL_128) - 64)) *
                         (1.0f / SC_FIXED_ONE);
                self = petal;
                if (0U)
                    math_sin_turns(0.0f); /* SHC regalloc barrier */
                self->vz = 0.0f;
                self->vy = 0.0f;
                self->vx = 0.0f;
            } else if (petal->ground_cnt) {
                petal->ground_cnt--;
            }
        }
    } else if (petal->ground_cnt) {
        petal->ground_cnt--;
    }

    if (petal->ground_cnt) {
        petal->alpha = (unsigned char)(255 - petal->ground_cnt * MELT_ALPHA_STEP);
    } else if (petal->flag94) {
        t->age++;
        if (t->age < AGE_LIMIT) {
            petal->alpha = (unsigned char)((float)t->age * FADE_IN_ALPHA_STEP);
        } else {
            petal->alpha = FULL_ALPHA;
        }
    }

    {
        Petal *self = petal;
        self->rx = next_x;
        self->ry = next_y;
        self->rz = next_z;
    }

    if (t->y > 0.0f) {
        unsigned int c = (int)(t->y * SHADE_PER_HEIGHT);
        if (c > SHADE_MOST)
            c = SHADE_MOST;
        {
            Petal *self = petal;
            self->offset_blue = (unsigned char)c;
            self->offset_green = (unsigned char)c;
            self->offset_red = (unsigned char)c;
        }
    } else {
        *(int *)&petal->offset_blue = 0;
    }
    goto done;

kill:
    task_destroy(t, 0);
    return;
done:;
}

#define SPAWN_TURN_RANGE 0.222222224f
#define SPAWN_HALF_TURN 0.111111112f /* 40 degrees */
#define SPAWN_SIDE_TURN_RANGE 0.77777785f
#define SPAWN_SIDE_HALF_TURN 0.388888896f
#define SPAWN_HEIGHT 7.0f
#define SPAWN_SIDE_HEIGHT 8.0f
#define SPAWN_VIEW_TURN (28.0f / 360.0f)
#define SPAWN_VIEW_RISE 0.47f
#define SPAWN_AREA 10.0f
#define WIND_SHARE (1.0f / 256.0f)
#define SPEED_PAIR_SCALE (1.0f / 65535.0f)
#define ENBU_SPAWNERS 6
#define ENBU_CHANCE 0.65f
#define ENBU_PETALS 245
#define STAGE_CHANCE 0.4f
#define STAGE_PETALS 62.0f
#define STAGE_PETALS_LOAD_SHARE 0.2f
#define AREA_SPAWNERS 8
#define AREA_CHANCE 0.01f
#define STAGE_POOL 70
#define ENBU_POOL 253
#define WATER_DIRECTION 0.4f
#define WATER_SPEED 0.0005f
#define ROLL_RANGE (1.0f / 32767.0f)
#define SQ_AREA 0xe0000000
#define TOP_OFFSET 0.4f
#define LOW_STEP 0.15f
#define TOP_STEP 0.15f
#define TIMER_STEP_DIVISOR 8
#define WAIT 300
#define DIST_GROWTH 17.0f
#define TRIES 3
#define PETAL_TASK_X_OFFSET 18.0f
#define PETAL_TASK_Z_OFFSET 18.0f
#define POINT_COUNT 3
#define TIMER 7

/* Creates the falling petals. It measures how high each fighter reaches, which the petals use to tell whether they
 * are touched, and every few frames puts a new petal in view of the camera, or anywhere over the ring. The openings
 * use a fixed area instead and petals of their own kind. */
void stage_petal_spawner_update(void)
{
    Task *task = g_task_current;
    Work *w = (Work *)g_task_current_work;
    int paused = g_task_paused;
    int special;
    int i;
    int limit;
    Vec4 place;
    Mat4 mat;
    int tries;
    int timer;

    special = (g_system_mode == SC_MODE_OPENING_THEATER || g_system_mode == SC_MODE_OPENING);
    if (0U) {
        *(volatile int *)&g_task_paused = special + special;
    } /* SHC regalloc barrier */

    for (i = 0; i < 2; i = i + 1) {
        Joint *joint = g_fighter_models[i].joints;
        float low, top;
        top = (joint + 4)->y + TOP_OFFSET;
        low = (joint + 16)->y;
        if (top > low) {
            if (low > (joint + 19)->y)
                low = (joint + 19)->y;
            low -= LOW_STEP;
        } else {
            float swap = low;
            low = top;
            top = swap;
            if ((joint + 19)->y > top)
                top = (joint + 19)->y;
            top += TOP_STEP;
        }
        w->min_y[i] = low;
        w->max_y[i] = top;
        if (0)
            place.x = low; /* SHC regalloc barrier */
        if (0U)
            *(volatile float *)&place = 0.4f; /* SHC regalloc barrier */
    }

    for (;;) {
        break;
    } /* SHC regalloc barrier */
    /* Is there room, and is it time for the next one? */
    timer = w->timer;
    limit = g_task_capacity;
    if (special)
        limit >>= 1;
    limit -= g_task_active_count;
    if (!paused && limit > 16) {
        w->timer = timer - 1;
        if (timer <= 0 || w->quiet) {
            Task *petal_task =
                task_create(SC_TASK_KIND_FACE, 1, stage_petal_update, k_task_name_stage_petal);
            if (petal_task) {
                Petal *petal = (Petal *)(petal_task + 1);
                g_task_active_count++;
                w->timer = (syTmrGenGetCount() & w->most) + w->kind;
                if (w->kind)
                    w->timer += task->children / TIMER_STEP_DIVISOR;
                if (special) {
                    petal_task->wait = WAIT;
                    petal_task->state = 2;
                    petal->flag94 = 1;
                    w->timer += (rand() & SC_ROLL_4) + 2;
                }
                w->fail_cnt = 0;
                /* Most petals start in front of the camera, a few behind it. */
                if (!w->quiet && !petal->flag94) {
                    CamData *cam = &g_camera_state;
                    float rnd = rand_lfsr_unit();
                    if (rnd > w->rate) {
                        float dist = rand_lfsr_unit();
                        float turn = rand_lfsr_unit();
                        float sine, cosine;
                        dist *= DIST_GROWTH;
                        turn *= SPAWN_TURN_RANGE;
                        turn -= SPAWN_HALF_TURN;
                        sine = math_sin_turns(turn);
                        cosine = math_get_last_cos();
                        place.x = dist * sine;
                        place.z = -(dist * cosine);
                        if (fabsf(turn) < SPAWN_VIEW_TURN) {
                            float rise = rand_lfsr_unit() * 2.0f;
                            place.y = rise + dist * SPAWN_VIEW_RISE;
                        } else {
                            place.y = rand_lfsr_unit() * SPAWN_HEIGHT + 1.0f;
                        }
                    } else {
                        float dist = rand_lfsr_unit();
                        float turn = rand_lfsr_unit();
                        float sine, cosine;
                        dist *= DIST_GROWTH;
                        turn *= SPAWN_SIDE_TURN_RANGE;
                        turn -= SPAWN_SIDE_HALF_TURN;
                        turn += 0.5f;
                        sine = math_sin_turns(turn);
                        cosine = math_get_last_cos();
                        place.x = dist * sine;
                        place.z = -(dist * cosine);
                        place.y = rand_lfsr_unit() * SPAWN_SIDE_HEIGHT + 1.0f;
                    }
                    place.w = 1.0f;
                    math_mtx_rot_zyx(mat.m, cam->view_pitch, cam->view_yaw, cam->view_roll);
                    mat.tx = cam->eye_x;
                    mat.ty = cam->eye_y;
                    mat.tz = cam->eye_z;
                    ld_ext((float(*)[4])mat.m);
                    ftrv((float *)&place, &petal_task->x);
                    if (0)
                        rand_lfsr_unit(); /* SHC regalloc barrier */
                } else {
                    tries = TRIES;
                    if (special) {
                        petal_task->w = 1.0f;
                        petal_task->x = w->q.f.area_x - (float)(rand() & SC_RAND_MAX) *
                                                            w->q.f.area_size *
                                                            (1.0f / SC_RAND_MAX_F);
                        petal_task->y =
                            w->q.f.area_y + (float)(rand() & SC_RAND_MAX) * (2.0f / SC_RAND_MAX_F);
                        petal_task->z = w->q.f.area_z +
                                        (float)(rand() & SC_RAND_MAX) * w->q.f.area_size *
                                            (1.0f / SC_RAND_MAX_F) -
                                        petal_task->x;
                    } else {
                        petal_task->y = (float)rand() * (8.0f / 32768.0f) + 1.0f;
                        petal_task->w = 1.0f;
                        do {
                            petal_task->x =
                                (float)rand() * (36.0f / 32768.0f) - PETAL_TASK_X_OFFSET;
                            petal_task->z =
                                (float)rand() * (36.0f / 32768.0f) - PETAL_TASK_Z_OFFSET;
                            if (0)
                                *(volatile float *)&place =
                                    (36.0f / 32768.0f); /* SHC regalloc barrier */
                        } while (fabsf(petal_task->x) > SPAWN_AREA ||
                                 (fabsf(petal_task->z) > SPAWN_AREA && tries-- > 0));
                        if (0)
                            *(volatile float *)&place = -18.0f; /* SHC regalloc barrier */
                    }
                }
                petal->rz = (float)rand_lfsr() * (ROLL_RANGE);
                petal->rx =
                    (float)(unsigned int)(unsigned short)syTmrGetCount() * (SPEED_PAIR_SCALE);
                petal->ry =
                    (float)(unsigned int)(unsigned short)syTmrGenGetCount() * (SPEED_PAIR_SCALE);
                {
                    Wind *wind = &g_wind_vector;
                    petal->vx = wind->x * (WIND_SHARE);
                    petal->vy = (float)((((syTmrGetCount() & 63) + 31) << 4)) * 0.001f;
                    petal->vz = wind->z * (WIND_SHARE);
                }
                petal->table = w->table;
                petal->ta_list = 2;
                petal->rotation_mode = 1;
                petal->point_count = POINT_COUNT;
                petal->fade_ease = 1;
                petal->own_points = 1;
                *(int *)&petal->blue = -1;
                *(int *)&petal->offset_blue = 0;
            } else {
                w->timer = TIMER;
                w->fail_cnt++;
            }
        }
    }

    /* When there is no room, petals vanish nearer to the camera. */
    w->max_z = -(float)w->fail_cnt * 0.5f + 13.0f;
    if (0U) { /* SHC regalloc barrier */
        int dead1 = *(volatile int *)&place;
        *(volatile int *)&place = dead1;
        {
            int dead2 = *(volatile int *)&place;
            *(volatile int *)&place = dead2;
        }
        {
            int dead3 = *(volatile int *)&place;
            *(volatile int *)&place = dead3;
        }
    }
    for (;;) {
        break;
    } /* SHC regalloc barrier */
    if (!w->quiet) {
        unsigned int *free_ptr = g_vertex_buffer_desc + 2;
        unsigned int *store_queue;
        unsigned int rest;
        *(unsigned int *)0xff000038 = *(unsigned int *)0xff00003c = *free_ptr >> 24;
        store_queue = (unsigned int *)((*free_ptr & SC_SQ_ADDRESS_MASK) | SQ_AREA);
        store_queue[0] = 0x8080008d;
        store_queue[1] = 0xcf400000;
        store_queue[2] = w->ta2;
        store_queue[3] = w->ta3;
        prefetch((void *)store_queue);
        store_queue += 8;
        rest = SC_SQ_KEEP_MASK;
        rest &= *free_ptr;
        rest |= (unsigned int)store_queue & SC_SQ_ADDRESS_MASK;
        *free_ptr = rest;
    }
}

typedef struct {
    int unk_00[2];
    unsigned unk_08;
    int unk_0C[4];
    unsigned address;
    int unk_20[4];
    int format;
    int unk_34[3];
} Image;
typedef struct {
    int unk_00[5];
    int palette[10];
    short width, height;
    int pixels[8];
} Picture;
typedef struct {
    int unk_00[56];
    int demo_kind;
} Setup;
typedef struct {
    int unk_000[107];
    int stage_id;
    int stage_base_index;
    int variant;
} Match;

extern void task_run_all(void), wind_update_steady(void);
extern int archive_get_entry(int file, int index);
extern int lz_decompress(int from, Picture *to);
extern unsigned short scroll_load_texture(int width, int height, int kind, int one, int *pixels);
extern void palette_load(int *palette, int first, int count, int);
extern float stage_get_effect_load(void);
extern Setup g_system;
extern Image g_texture_table[];
extern int g_petal_quad_points;
extern int g_task_prewarming, g_task_run_count;
extern char k_task_name_stage_petal_spawner[];
extern char k_fmt_matrix_row_x[], k_fmt_matrix_row_y[], k_fmt_matrix_row_z[], k_fmt_matrix_row_w[];
extern Match g_match;
extern void debug_text_print_stub(char *fmt, ...);
extern void texture_free_stage_pages(void), wind_init_diagonal_reverse(void);
extern int task_pool_init(int base, int n), koi_create(int base, int file);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);
extern int stage_leaves_create(int, int, int, float, int);


#define PETALS_PALETTE_START 336
#define PALETTE_COLORS 16
#define PVR_TSP_WORD 0x94b1a0c0
#define PVR_TEXTURE_WORD 0x2aa00000

int stage_petals_create(int base, int file)
{
    Work *w;
    int i, image;
    unsigned count;

    for (i = 0; i < (g_system.demo_kind < 0 ? ENBU_SPAWNERS : 1); i++) {
        Image *picture;
        Task *task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, stage_petal_spawner_update,
                                 k_task_name_stage_petal_spawner);
        w = (Work *)(task + 1);
        if (!i) {
            Picture *to = (Picture *)((base & ~31) - ((int)&((Picture *)0)->pixels & 31) + 64);
            int size = lz_decompress(archive_get_entry(file, 0), to);
            base = size + (int)to;
            {
                unsigned short id =
                    scroll_load_texture(to->width * 4, to->height, 1280, 1, to->pixels);
                image = id;
            }

            palette_load(to->palette, PETALS_PALETTE_START, PALETTE_COLORS, 0);
        }
        w->table = &g_petal_quad_points;
        picture = &g_texture_table[image];
        w->image = picture;
        w->ta2 = picture->format | PVR_TSP_WORD;
        w->ta3 = picture->address >> 3 & SC_PVR_TEXTURE_ADDRESS | PVR_TEXTURE_WORD;
        if (g_system.demo_kind < 0) {
            w->kind = 0;
            w->most = 1;
            w->life = 300;
            w->rate = ENBU_CHANCE;
            count = ENBU_PETALS;
        } else {
            w->kind = 4;
            w->most = 15;
            w->life = 45;
            w->rate = STAGE_CHANCE;
            count = (unsigned)((1.0f - stage_get_effect_load() * STAGE_PETALS_LOAD_SHARE) *
                               STAGE_PETALS);
        }
    }
    w->quiet = 1;
    g_task_prewarming = 1;
    wind_update_steady();
    for (i = (int)count; i > 0; i--) {
        g_task_run_count = 0;
        task_run_all();
    }
    g_task_prewarming = 0;
    w->quiet = 0;
    if (0U) {
        g_task_run_count = w->quiet;
    } /* SHC regalloc barrier */
    return base;
}

#define PETALS_IN_AREA_LIFE 300

void stage_petals_create_in_area(int image, int palette, int unused, int count, AreaQuad *quad,
                                 void *table)
{
    Image *picture = &g_texture_table[image];
    Task *saved = g_task_current;
    struct {
        unsigned pad;
        unsigned u;
    } ta3;
    Task *tasks[8];
    int i;

    ta3.u = ((picture->address >> 3) & SC_PVR_TEXTURE_ADDRESS) | picture->unk_08 | (palette << 21);
    for (i = 0; i < AREA_SPAWNERS; i++) {
        Task *task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, stage_petal_spawner_update,
                                 k_task_name_stage_petal_spawner);
        tasks[i] = task;
        if (task != 0) {
            Work *w = (Work *)(task + 1);
            w->table = table;
            w->image = picture;
            w->ta2 = picture->format | PVR_TSP_WORD;
            w->ta3 = ta3.u;
            w->kind = 0;
            w->most = 1;
            w->life = PETALS_IN_AREA_LIFE;
            w->rate = AREA_CHANCE;
            w->q.quad = *quad;
        }
    }
    count /= 32;
    while (count-- > 0) {
        for (i = 0; i < 7; i++) {
            if (tasks[i] != 0) {
                typedef struct {
                    Task hdr;
                    Work work[1];
                } SubTaskArr;
                Work *w;
                g_task_current = tasks[i];
                g_task_current_work = ((SubTaskArr *)g_task_current)->work;
                w = (Work *)(g_task_current + 1);
                w->quiet = 1;
                stage_petal_spawner_update();
                w->quiet = 0;
            }
        }
    }
    g_task_current = saved;
}

void debug_print_matrix(int x, int y, float *m)
{
    debug_text_print_stub(k_fmt_matrix_row_x, x, y++, m[0], m[4], m[8], m[12]);
    debug_text_print_stub(k_fmt_matrix_row_y, x, y++, m[1], m[5], m[9], m[13]);
    debug_text_print_stub(k_fmt_matrix_row_z, x, y++, m[2], m[6], m[10], m[14]);
    debug_text_print_stub(k_fmt_matrix_row_w, x, y, m[3], m[7], m[11], m[15]);
}

#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define WATER_STEP 0.4f
#define WATER_RANGE 0.03f
#define WATER_RATE 0.01f
#define LEAVES_BANK 21
#define LEAVES_HEIGHT (-0.6f)
#define EMPERORS_GARDEN_PALETTE_START 384

int stage_emperors_garden_setup(int base, int file)
{
    int p, n, sec6;
    float sine, c;

    texture_free_stage_pages();
    wind_init_diagonal_reverse();
    n = STAGE_POOL;
    if (g_system_demo_kind < 0)
        n = ENBU_POOL;
    p = task_pool_init(base, n);
    if (0) {
        p = n;
    } /* SHC regalloc barrier */
    for (;;) {
        break;
    } /* SHC regalloc barrier */
    p = koi_create(p, file);
    sec6 = archive_get_entry(file, 6);
    sine = math_sin_turns(WATER_DIRECTION);
    c = math_get_last_cos();
    sine *= WATER_SPEED;
    c *= WATER_SPEED;
    water_create(sec6, WATER_FIRST_TEXTURE, WATER_FRAMES, sine, c, WATER_STEP, WATER_RANGE,
                 WATER_RATE, 0.0f, SC_PVR_BLEND_ALPHA, 0);
    if (g_match.variant != 0 || g_match.stage_id == SC_STAGE_EMPERORS_GARDEN_AUTUMN) {
        p = stage_leaves_create(p, file, 0, LEAVES_HEIGHT, LEAVES_BANK);
    } else {
        palette_load((int *)archive_get_entry(file, 7), EMPERORS_GARDEN_PALETTE_START,
                     PALETTE_COLORS, 0);
        p = stage_petals_create(p, file);
    }
    return p;
}
