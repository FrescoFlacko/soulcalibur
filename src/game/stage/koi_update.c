/* @unit 8c078580-8c079100 -round=zero -speed */
/* A koi's swimming, leaping and splashing. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    unsigned char b, g, r, a;
} Color;

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;
    char unk_30[16];
} Task;

typedef struct {
    char unk_00[32];
    float sx, sy;
    float stretch_x, stretch_y, depth_scale;
    char ta_list, reload_view, on_ground, mirror;
    short wide_uvs, frame;
    char *ta;
    int points;
    float time, rate;
} Splash;

typedef struct {
    char unk_00[16];
    float rx, ry, rz;
    int unk_1C;
    int point_count;
    Vec4 *verts;
    int unk_28[4];
    int scroll_v;
    float depth_scale;
    Vec3 scale;
    Color color;
    Vec3 home;
    float dist;
    int turn_mode;
    float wag_phase;
    float radius;
    float turn_lock;
    float timer;
    float target_ry;
    float bob_phase;
    float state;
    Vec3 vel;
    int shared;
    char unk_90[32];
    Color color0;
} Fish;

typedef struct {
    float m[4][4];
} Matrix;

typedef struct {
    char unk_000[0x10c];
    float x;
    char unk_110[0x1c];
    float z;
} Cam;

extern Task *g_task_current;
extern Fish *g_task_current_work;
extern char k_task_name_koi_splash[];
extern char g_koi_splash_ta_params[];
extern Matrix g_view_matrix;
extern Cam g_camera_state;

extern void task_destroy(Task *, int);
extern int rand(void);
extern int rand_lfsr(void);
extern int syTmrGenGetCount(void);
extern float rand_lfsr_unit(void);
extern float math_floor(float);
extern float math_sin_turns(float);
extern float math_cos_turns(float);
extern int ring_is_outside(float, float);
extern float math_hypot_2d(float, float);
extern float math_atan2_turns(float, float);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);
extern void math_mtx_mul(Matrix *, Matrix *, Matrix *);
extern void render_project_points(Vec4 *, Vec4 *, int, float);
extern Task *task_create(int, int, void (*)(void), char *);

#define FRAME_END 32

void koi_splash_update(void)
{
    Task *task = g_task_current;
    Splash *splash = (Splash *)g_task_current_work;
    float time;
    int frame;

    time = splash->time;
    time += splash->rate;
    splash->time = time;
    frame = (int)time;
    if (frame >= FRAME_END) {
        task_destroy(task, 0);
        return;
    }
    splash->frame = frame;
}

#define KOI_DEPTH_START (-3.0f)
#define LOOK_AHEAD 15.0f
#define OLD_DIRECTION_SHARE 0.55f
#define NEW_DIRECTION_SHARE 0.45f
#define JUMP_ROLL 99
#define KOI_LIGHT 0.6f
#define TMP_PHASE_STEP_RANGE (0.005f / 32767.0f)
#define DIR_Z_STEP_RANGE (2.0f / 32767.0f)
#define TURN_LOCK_STEP_RANGE (0.2f / 32767.0f)
#define STEP_RANGE (13.0f / 4096.0f)
#define TIMER_RANGE (5.0f / 32767.0f)
#define POS_Y_STEP_RANGE (0.01f / 32767.0f)
#define KOI_FISH_STATE_STEP_RANGE (0.05f / 32767.0f)
#define KOI_FISH_PITCH_STEP_RANGE (0.01f / 32767.0f)
#define POS_Y_STEP_SWAY 0.001f
#define WAIT 10
#define TIMER_LIMIT 30.0f
#define TIMER_STEP 5.0f
#define TURN_LOCK_RANGE 3.0f
#define TURN_LOCK_LEAST 3.0f
#define TURN_LOCK_STEP_LEAST 0.9f
#define TIMER_STEP_RANGE 0.4f
#define TIMER_STEP_LEAST 0.7f
#define TIMER_LEAST 12
#define TARGET_RY_OFFSET 0.25f
#define SPEED_RANGE 0.2f
#define SPEED_LEAST 0.85f
#define POS_Y_LEAST (-1.3f)
#define STATE_STEP_OFFSET 0.0253f
#define STATE_KEEP 0.8f
#define VEL_Y_STEP_RANGE 0.005f
#define VEL_Y_STEP_LEAST 0.003f
#define FISH_PITCH_STEP_RANGE 0.025f
#define FISH_PITCH_STEP_OFFSET 0.005f
#define PITCH_LEAST (-0.24f)
#define POS_Y_MOST (-0.78f)
#define WIDTH 461.24994f
#define HEIGHT 0.74999997f
#define DEPTH_FACTOR 1.03f
#define FISH_PITCH 0.24f
#define VEL_Y (-0.031f)
#define TIME_LIMIT 24.0f
#define VEL_Y_KEEP_MOST 0.993f
#define VEL_Y_KEEP_RANGE 0.005f
#define VEL_Y_MOST (-0.004f)
#define KOI_FISH_PITCH_STEP_OFFSET 0.0023f
#define KOI_FISH_PITCH (-0.000001f)
#define WAG_SWAY 0.15f
#define DIST_SCALE 0.35f
#define AWAY_OFFSET 300.0f
#define AWAY_MOST 300.0f

/* Moves one koi. State 0: swim around a home spot, turning back at its edge or at the ring; 1: rise to the surface;
 * 2: leap, with a splash that shows the fish in the picture; 3: sink back. The fractions added to the state decide by
 * chance when the next one starts. At the end the tail wags, and the colour fades with depth. */
void koi_update(void)
{
    Matrix mat;
    Vec4 pts[3];
    float wag_step;
    int outside;
    float target;
    float tmp_phase;
    float dir_x;
    float dir_z;
    Task *task = g_task_current;
    Fish *fish = g_task_current_work;

    wag_step = 1.0f / 111.0f;

    switch ((int)fish->state) {
    /* Swimming about. */
    case 0:
        fish->state += (float)(rand() & SC_RAND_MAX) * (0.02f / SC_RAND_MAX_F);
        tmp_phase = fish->bob_phase;
        tmp_phase += (float)(rand() & SC_RAND_MAX) * (TMP_PHASE_STEP_RANGE);
        fish->bob_phase = tmp_phase - math_floor(tmp_phase);
        task->pos.y += math_sin_turns(tmp_phase) * POS_Y_STEP_SWAY;
    move:
        if (!ring_is_outside(task->pos.x, task->pos.z)) {
            task->pos.x = fish->home.x + rand_lfsr_unit() * 2.0f - 1.0f;
            task->pos.z =
                fish->home.z + (float)(rand() & SC_RAND_MAX) * (2.0f / SC_RAND_MAX_F) - 1.0f;
            task->pos.y = KOI_DEPTH_START;
            fish->state = 1.5f;
        }
        dir_x = task->pos.x + fish->vel.x * LOOK_AHEAD;
        dir_z = task->pos.z + fish->vel.z * LOOK_AHEAD;
        outside = !ring_is_outside(dir_x, dir_z);
        dir_x = task->pos.x - fish->home.x;
        dir_z = task->pos.z - fish->home.z;
        {
            /* Turn back near the ring or far from home. */
            float dist = math_hypot_2d(dir_x, dir_z);
            fish->dist = dist;
            if ((outside || dist > fish->radius) && fish->turn_lock == 0.0f) {
                float away;
                task->wait = WAIT;
                fish->turn_mode = 1;
                if (fish->timer < TIMER_LIMIT)
                    fish->timer += TIMER_STEP;
                dir_x += rand_lfsr_unit() * 2.0f - 1.0f;
                dir_z += (float)(rand() & SC_RAND_MAX) * (DIR_Z_STEP_RANGE)-1.0f;
                if (dir_z == 0.0f)
                    dir_z = 0.001f;
                if (dir_x == 0.0f)
                    dir_x = 0.001f;
                away = math_atan2_turns(dir_x, dir_z);
                away -= math_floor(away);
                away -= 0.5f;
                fish->target_ry = away;
                fish->turn_lock = rand_lfsr_unit() * TURN_LOCK_RANGE + TURN_LOCK_LEAST;
            } else {
                if (fish->turn_lock > 0.0f)
                    fish->turn_lock -= (float)(rand() & SC_RAND_MAX) * (TURN_LOCK_STEP_RANGE) +
                                       TURN_LOCK_STEP_LEAST;
                else
                    fish->turn_lock = 0.0f;
            }
        }
        if (fish->timer > 0.0f) {
            float heading;
            float step;
            target = fish->target_ry;
            heading = fish->ry;
            if (fish->turn_mode) {
                step = rand_lfsr_unit() * (STEP_RANGE) + (15.0f / SC_FIXED_ONE);
                wag_step = 1.2f / (111.0f - (step + -15.0f) * 5.0f);
            } else {
                step = (float)(rand() & SC_RAND_MAX) * (13.0f / SC_FIXED_ONE / SC_RAND_MAX_F) +
                       (10.0f / SC_FIXED_ONE);
            }
            if (heading > target)
                heading -= step;
            else
                heading += step;
            if (fabsf(heading) >= 1.0f)
                heading = (heading - math_floor(heading)) - 0.5f;
            fish->ry = heading;
            fish->timer -= rand_lfsr_unit() * TIMER_STEP_RANGE + TIMER_STEP_LEAST;
            if (fish->timer <= 0.0f) {
                int random;
                for (;;) {
                    break;
                } /* SHC regalloc barrier */
                random = rand_lfsr() ^ (syTmrGenGetCount() & 0x7fff);
                if (fish->turn_lock == 0.0f) {
                    fish->turn_mode = ((random & 15) < 2);
                    fish->timer =
                        (float)(((rand_lfsr() & SC_ROLL_64) + TIMER_LEAST) >> fish->turn_mode);
                    fish->target_ry = heading + rand_lfsr_unit() * 0.5f - TARGET_RY_OFFSET;
                } else {
                    fish->timer = (float)(rand() & SC_RAND_MAX) * (TIMER_RANGE) + 2.0f;
                }
            }
        }
        {
            float flat, speed;
            fsca((int)(fish->ry * SC_ANGLE_UNITS_MAX), &dir_x, &dir_z);
            dir_x = NEW_DIRECTION_SHARE * dir_x + fish->vel.x * OLD_DIRECTION_SHARE;
            dir_z = NEW_DIRECTION_SHARE * dir_z + fish->vel.z * OLD_DIRECTION_SHARE;
            flat = math_cos_turns(fish->rx);
            dir_x *= flat;
            dir_z *= flat;
            if ((int)fish->state != 3) {
                speed = (fish->turn_mode ? (fish->timer * 0.025f + 0.89f)
                                         : (rand_lfsr_unit() * SPEED_RANGE + SPEED_LEAST)) *
                        (1.0f / 23.0f);
            } else {
                speed = (fish->turn_mode ? (fish->timer * 0.025f + 0.89f)
                                         : (rand_lfsr_unit() * SPEED_RANGE + SPEED_LEAST)) *
                        (1.0f / 13.0f);
            }
            task->pos.x += dir_x * speed;
            task->pos.z += dir_z * speed;
        }
        break;

    /* Rising to the surface. */
    case 1:
        if (task->pos.y < POS_Y_LEAST) {
            task->pos.y += (float)(rand() & SC_RAND_MAX) * (POS_Y_STEP_RANGE);
            fish->state +=
                (float)(rand() & SC_RAND_MAX) * (KOI_FISH_STATE_STEP_RANGE)-STATE_STEP_OFFSET;
            if (fish->state > 2.0f)
                fish->state = 1.99f;
            if ((rand_lfsr() & 0xff) == JUMP_ROLL)
                fish->state *= STATE_KEEP;
            fish->vel.y = 0.0f;
            goto move;
        } else {
            fish->vel.y += rand_lfsr_unit() * VEL_Y_STEP_RANGE + VEL_Y_STEP_LEAST;
            task->pos.y += fish->vel.y;
            fish->rx -= rand_lfsr_unit() * FISH_PITCH_STEP_RANGE - FISH_PITCH_STEP_OFFSET;
            if (fish->rx < PITCH_LEAST)
                fish->rx = PITCH_LEAST;
            if (task->pos.y > POS_Y_MOST)
                fish->state = 2.0f;
            wag_step = 1.0f / 24.0f;
            goto move;
        }

    /* Jumping out of the water. */
    case 2: {
        Task *splash_task;
        Splash *splash;
        if (fish->state == 2.0f) {
            math_mtx_rot_zyx(&mat, fish->rx, fish->ry, fish->rz);
            mat.m[3][0] = task->pos.x;
            mat.m[3][1] = task->pos.y;
            mat.m[3][2] = task->pos.z;
            math_mtx_mul(&mat, &g_view_matrix, &mat);
            ld_ext(mat.m);
            render_project_points(&fish->verts[1], pts, 3, 1.0f);
            splash_task =
                task_create(SC_TASK_KIND_SPRITE, 1, koi_splash_update, k_task_name_koi_splash);
            if (splash_task) {
                splash = (Splash *)(splash_task + 1);
                task->id = 0;
                splash_task->pos.x = task->pos.x;
                splash_task->pos.y = task->pos.y;
                splash_task->pos.z = task->pos.z;
                splash_task->pos.w = task->pos.w;
                splash->mirror = (pts[0].x < pts[2].x);
                splash->ta_list = 2;
                splash->time = 0.0f;
                splash->rate = 0.6f;
                splash->sx = WIDTH;
                splash->sy = HEIGHT;
                splash->stretch_x = 1.0f;
                splash->stretch_y = 1.0f;
                splash->depth_scale = fish->depth_scale * DEPTH_FACTOR;
                splash->on_ground = 1;
                splash->reload_view = 1;
                splash->frame = 0;
                splash->ta = g_koi_splash_ta_params;
                splash->points = fish->shared;
            }
            fish->state += 0.5f;
            fish->rx = FISH_PITCH;
            task->pos.y = -1.0f;
            fish->vel.y = VEL_Y;
        }
        splash_task = task->next;
        splash = (Splash *)(splash_task + 1);
        if (splash->time > TIME_LIMIT) {
            Cam *cam = &g_camera_state;
            float rate = 0.22f;
            float shift_x = cam->x * rate;
            if (!splash->mirror) {
                task->pos.x -= shift_x;
                task->pos.z -= cam->z * rate;
            } else {
                task->pos.x += shift_x;
                task->pos.z += cam->z * rate;
            }
            fish->state = 3.0f;
            task->id = 5;
        }
    } break;

    /* Diving again. */
    case 3:
        task->pos.y += fish->vel.y;
        fish->vel.y *= VEL_Y_KEEP_MOST - rand_lfsr_unit() * VEL_Y_KEEP_RANGE;
        if (fish->vel.y >= VEL_Y_MOST)
            fish->vel.y = VEL_Y_MOST;
        wag_step = 1.0f / 24.0f;
        fish->rx -=
            (float)(rand() & SC_RAND_MAX) * (KOI_FISH_PITCH_STEP_RANGE)-KOI_FISH_PITCH_STEP_OFFSET;
        if (fish->rx < 0.0f) {
            fish->rx = KOI_FISH_PITCH;
            if (task->pos.y < -2.0f && (rand() & SC_ROLL_128))
                fish->state = 0.0f;
        }
        goto move;

    default:
        fish->state = 0.0f;
        break;
    }

    {
        float wag;
        float s, dist, away, dim;
        Vec4 *verts;
        /* Wag the tail, then colour by depth: deeper is darker and more transparent. */
        wag = fish->wag_phase;
        wag += wag_step;
        wag -= math_floor(wag);
        fish->wag_phase = wag;
        s = math_sin_turns(wag) * WAG_SWAY;
        verts = fish->verts;
        verts[1].x = s;
        verts[3].x = -(s * 0.25f);
        dist = s * DIST_SCALE;
        verts[6].x = s + dist;
        verts[7].x = s - dist;
        away = task->pos.y * (300.0f / 3.5f) + AWAY_OFFSET;
        if (away < 0.0f)
            away = 0.0f;
        if (away > AWAY_MOST)
            away = AWAY_MOST;
        fish->color.a = (int)away;
        dim = (-task->pos.y + KOI_LIGHT) * 0.25f;
        if (dim > 1.0f)
            dim = 1.0f;
        dim = 1.0f - dim;
        fish->color.r = (int)((float)fish->color0.r * dim);
        fish->color.g = (int)((float)fish->color0.g * dim);
        fish->color.b = (int)((float)fish->color0.b * dim);
    }
}
