/* @unit 8c07f340-8c07fd60 -round=zero -speed */
/* The spray and the ripples of the fountains. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_00[5];
    float angle; /* 0x14 */
    int unk_18[3];
    Vec4 *ring; /* 0x24 */
    int unk_28[3];
    char part[8]; /* 0x34 */
    float depth_scale;
    int unk_40[3];
    unsigned char unk_4C, unk_4D, red, alpha;
    Vec4 *frames; /* 0x50 */
    float phase, rate, glow, size[2]; /* 0x54 */
    int index; /* 0x68 */
} Halo;
typedef struct {
    int unk_00[20];
    int hidden[18];
    float angle;
    int unk_9C[3];
    int away;
} Fire;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth; /* 0x0C */
    short id, life; /* 0x10 */
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
    Fire work[1];
} Task;
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern float rand_lfsr_unit(void);
extern int rand(void);

typedef struct {
    int kind;
    float size, rate, life; /* 0x04 */
    Vec4 at; /* 0x10 */
    int unk_20[6];
    short unk_38, frame; /* 0x38 */
    int unk_3C[2];
    float spin; /* 0x44 */
    float dx, dy, dz; /* 0x48 */
    float phase; /* 0x54 */
    Vec4 middle; /* 0x58 */
    union {
        int all;
        struct {
            unsigned char b, g, r, a;
        } part;
    } color; /* 0x68 */
    float time; /* 0x6C */
} Ember;
typedef struct {
    int parameter;
    float x, y, z;
    float bx, by, bz;
    float cx, cy, cz;
    float dx, dy;
    int unk_30[4];
} Sprite;
typedef struct {
    int parameter, isp, tsp, texture, base, offset, unk_18[2];
} Header;
extern Task *g_task_current;
extern char k_task_name_fountain_spray_split[];
extern Ember *g_task_current_work;
extern void fountain_spray_update(void);
extern float math_sin_turns(float), math_get_last_cos(void);
extern void mem_copy_blocks32(float *from, float *to, int size);
#define R() (rand() & 0x7fff)

extern char g_view_matrix[], g_vec4_origin[];
extern Vec4 g_stage_effect_depth;
extern void math_load_matrix_and_translate(char *, char *), render_unpack_uv16(Vec4 *, char *);
extern float math_floor(float);

void fountain_view_task(void)
{
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

/* Lays out twelve points in a ring that waves up and down. */
void fountain_ripple_shape_ring(Vec4 *v, float size)
{
    float sine, cosine, at;
    for (at = 0.0f; at < 1.0f; at += 0.08333333f) {
        fsca((int)(at * SC_ANGLE_UNITS_MAX), &sine, &cosine);
        v->x = sine * size;
        v->z = cosine * size;
        v->y = math_sin_turns(at * 3.0f + size) * 0.035f;
        v->w = 1.0f;
        v++;
    }
}

#define RIPPLE_FRAMES 16
#define RIPPLE_FRAMES_F 16.0f
#define RIPPLE_WIDTH_STEP 0.05f
#define RIPPLE_HEIGHT_STEP 0.025f
#define RIPPLE_WIDTH 2.3f
#define RIPPLE_HEIGHT 2.1f
#define FLOOR_BOWL_TOP 3.5299998f
#define BASIN_WATER (-1.53f)
#define GRAVITY 0.0392f
#define FASTEST_FALL (-0.17f)
#define SMALLEST_SIZE 0.68f
#define DEPTH_FACTOR 1.02f

/* Two ripples around the fountain, one inside the other, that grow and fade. */
void fountain_ripple_update(void)
{
    Task *task = g_task_current;
    Halo *halo = (Halo *)g_task_current_work;
    Fire *fire = task->parent->work;
    float a, k;
    if (fire->hidden[halo->index]) {
        task->id = 0;
        return;
    }
    task->id = 5;
    a = halo->phase;
    a += halo->rate + rand_lfsr_unit() * 0.03f;
    if ((int)a >= RIPPLE_FRAMES)
        a -= RIPPLE_FRAMES_F;
    halo->phase = a;
    render_unpack_uv16(&halo->frames[(int)a], halo->part);
    halo->depth_scale = g_stage_effect_depth.x * DEPTH_FACTOR;
    halo->size[0] += RIPPLE_WIDTH_STEP;
    halo->size[1] += RIPPLE_HEIGHT_STEP;
    fountain_ripple_shape_ring(halo->ring, halo->size[0]);
    fountain_ripple_shape_ring(halo->ring + 12, halo->size[1]);
    a = halo->angle;
    if (task->unk_3C)
        a += (rand_lfsr_unit() * 0.2f + 0.9f) * 0.0021505375f;
    else
        a -= (rand_lfsr_unit() * 0.2f + 0.9f) * 0.0021505375f;
    halo->angle = a - math_floor(a);
    k = halo->glow;
    if (k < 0.25f)
        k += 0.05f;
    else
        k += 0.0035714284f;
    if (k > 0.5f) {
        halo->size[0] = RIPPLE_WIDTH;
        halo->size[1] = RIPPLE_HEIGHT;
        k = 0.0f;
    }
    halo->glow = k;
    k = math_sin_turns(k) * 200.0f;
    halo->alpha = halo->red = (int)k;
}

#define X_WAVE_RATE 0.000018311105f
#define FOUNTAIN_SPRAY_SPLIT_SPIN_KEEP_RANGE 0.2f
#define LIFE_LEAST 4

/* Throws off smaller drops around the task's parent. */
void fountain_spray_split(void)
{
    Task *task = g_task_current, *n;
    Ember *ember;
    Fire *fire;
    int i, count;
    float x, z, s;
    g_task_current = task->parent;
    count = rand() % 1 + 1;
    for (i = 0; i < count; i++) {
        n = task_create(SC_TASK_KIND_PRIMITIVES, 0, fountain_spray_update,
                        k_task_name_fountain_spray_split);
        if (n) {
            mem_copy_blocks32(&task->x, &n->x, 240 - (int)&((Task *)0)->x / (int)sizeof(char));
            ember = (Ember *)n->work;
            fire = g_task_current->work;
            x = math_sin_turns(R() * X_WAVE_RATE + fire->angle);
            z = math_get_last_cos();
            s = R() * 0.000018311105f + 0.4f;
            x *= s;
            z *= s;
            ember->dx = x * (R() * 0.000021362956f + 0.2f) * 0.14285714f;
            ember->dy = (rand_lfsr_unit() * 0.65f + 0.3f) * 0.14285714f;
            ember->dz = z * (0.7f * rand_lfsr_unit() + 0.2f) * 0.14285714f;
            ember->time *= 1.0f - 0.0000061037013f * R();
            ember->spin *= 1.0f - rand_lfsr_unit() * FOUNTAIN_SPRAY_SPLIT_SPIN_KEEP_RANGE;
            n->life = task->life * rand() / 25206 + LIFE_LEAST;
            ember->at.z = -1.0f;
        }
    }
    g_task_current = task;
}

extern int g_task_paused;
extern Sprite *g_task_sq_ptr;
extern float math_hypot_2d(float, float), math_sin_angle16(int);
extern void task_destroy(Task *, int);

#define Y_MOST 3.4299996f
#define DISTANCE_LIMIT 2.3f
#define FOUNTAIN_SPRAY_SPIN_KEEP_RANGE 0.15f
#define PHASE_STEP_RANGE 0.325f
#define PHASE_STEP_LEAST 0.35f
#define FRAME_LIMIT 9
#define FACTOR 0.9f
#define FACTOR_SWAY 0.375f
#define FACTOR_LEAST 0.25f
#define LIFE_LIMIT 8
#define HEADER_PVR_PARAMETER 0xa0840000
#define SPRITE_PVR_PARAMETER 0xf0000000
#define SIZE_KEEP 0.8f

/* One drop of spray: it falls, bounces off the rim, ends in the water and draws itself with a trail. */
void fountain_spray_update(void)
{
    int turn;
    Sprite *sprite;
    Ember *drop;
    Task *task = g_task_current;
    float y, away_z, away_x, distance, factor, z, size;
    Task *parent = task->parent;
    Fire *fire = parent->work;
    int zero = 0, two, visible_id;
    Vec4 old;
    drop = g_task_current_work;
    old = drop->at;
    if (!g_task_paused) {
        if (!(task->life || task->unk_3C)) {
            old.z = 0.0f;
            task_destroy(task, 0);
            return;
        }
        task->x += drop->dx;
        task->y += drop->dy;
        task->z += drop->dz;
        y = task->y;
        if (y < FLOOR_BOWL_TOP && y > Y_MOST) {
            away_x = task->x - drop->middle.x;
            away_z = task->z - drop->middle.z;
            distance = math_hypot_2d(away_x, away_z);
            if (distance < DISTANCE_LIMIT) {
                task->y = 3.48f;
                drop->dx = away_x * (R() * 0.000009155553f + 0.3f) * 0.16666666f;
                drop->dy = (rand_lfsr_unit() * 0.3f + 0.2f) * 0.2f;
                drop->dz = away_z * (rand_lfsr_unit() * 0.3f + 0.3f) * 0.16666666f;
                fountain_spray_split();
                drop->time *= 1.1f - R() * 0.0000061037013f;
                drop->spin *= 1.0f - rand_lfsr_unit() * FOUNTAIN_SPRAY_SPIN_KEEP_RANGE;
            }
        }
        if (y < BASIN_WATER) {
            two = 2;
            old.z = 0.0f;
            if (!task->unk_3C) {
                task->unk_3C = 1;
                drop->dx = 0.0f;
                drop->dy = 0.0f;
                drop->dz = 0.0f;
                drop->phase = 0.0f;
                task->id = two;
            }
            visible_id = 2;
            task->id = fire->away ? zero : visible_id;
            drop->phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
            drop->frame = (int)drop->phase;
            if ((unsigned short)drop->frame < FRAME_LIMIT)
                return;
            old.z = 0.0f;
            task_destroy(task, 0);
            return;
        }
        factor = FACTOR;
        drop->dx *= factor;
        drop->dz *= factor;
        drop->dy -= (factor += rand_lfsr_unit() * 0.1f) * GRAVITY;
        if (drop->dy < FASTEST_FALL)
            drop->dy = FASTEST_FALL;
        if (fire->away)
            return;
        turn = task->unk_38;
        factor = (math_sin_angle16(turn) + 1.0f) * FACTOR_SWAY + FACTOR_LEAST;
        task->unk_38 = (unsigned short)((rand() >> 1) + 0x1e61 + task->unk_38);
        drop->color.part.r = (int)(drop->size * factor);
        drop->color.part.g = (int)(drop->rate * factor);
        drop->color.part.b = (int)(drop->life * factor);
        if (task->life > LIFE_LIMIT)
            drop->color.part.a = (int)drop->time;
        else
            drop->color.part.a = (int)(drop->time * math_sin_angle16(task->life << 11));
    } else if (task->unk_3C)
        return;
    ftrv(&task->x, (float *)&drop->at);
    z = drop->at.z;
    if (z > 0.0f) {
        float x, y;
        size = drop->spin;
        z = 1.0f / z;
        drop->at.z = z * g_stage_effect_depth.x;
        drop->at.x = drop->at.x * z + SC_VIEW_CENTER_X;
        drop->at.y = drop->at.y * z + SC_VIEW_CENTER_Y;
        size *= z;
    clamp: /* SHC regalloc barrier */
        if (size < SMALLEST_SIZE)
            size = SMALLEST_SIZE;
        sprite = g_task_sq_ptr;
        ((Header *)sprite)->parameter = HEADER_PVR_PARAMETER;
        ((Header *)sprite)->isp = SC_PVR_ISP_NO_DEPTH_WRITE;
        ((Header *)sprite)->tsp = SC_PVR_TSP_ADD_UNSMOOTHED;
        ((Header *)sprite)->texture = zero;
        ((Header *)sprite)->offset = zero;
        ((Header *)sprite)->base = drop->color.all;
        prefetch(sprite);
        sprite = (Sprite *)((char *)sprite + 32);
        sprite->z = sprite->bz = sprite->cz = drop->at.z;
        sprite->parameter = SPRITE_PVR_PARAMETER;
        x = drop->at.x;
        y = drop->at.y;
        sprite->x = sprite->cx = x;
        sprite->bx = x + size;
        sprite->dx = x - size;
        sprite->y = y - size;
        sprite->by = y;
        prefetch(sprite);
        sprite->cy = y + size;
        sprite->dy = y;
        prefetch((char *)sprite + 32);
        sprite++;
        if (!g_task_paused && old.z > 0.0f) {
            float along, wide, high, ghost_x, ghost_y;
            high = old.y - y;
            wide = old.x - x;
            for (along = 0.0f; along < 1.0f; along += 0.34f) {
                ghost_x = along * wide + x;
                ghost_y = y + along * high;
                sprite->x = sprite->cx = ghost_x;
                sprite->bx = ghost_x + size;
                sprite->dx = ghost_x - size;
                sprite->y = ghost_y - size;
                sprite->by = ghost_y;
                prefetch(sprite);
                sprite->cy = ghost_y + size;
                sprite->dy = ghost_y;
                prefetch((char *)sprite + 32);
                sprite++;
                size *= SIZE_KEEP;
            }
        }
        g_task_sq_ptr = sprite;
    }
}
