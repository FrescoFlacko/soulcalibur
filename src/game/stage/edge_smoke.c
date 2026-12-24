/* @unit 8c077120-8c078580 @fill NOP:00 -round=zero -speed */
/* Cold mist: smoke along the ring's edge and the fighters' breath. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30[4];
} Task;
typedef struct {
    int unk_00[12];
    int format;
} Image;
typedef struct {
    float x, z, x2, z2;
    float size, at; /* 0x10 */
    int unk_18[4];
} Part;
typedef struct {
    float m[12];
    float x, y, z, w;
} Place;
typedef struct Actor {
    char unk_0000[0x5c00];
    float mouth_open; /* 0x5C00 */
    int unk_5C04[2];
    int side; /* 0x5C0C */
    int unk_5C10[8];
    int character; /* 0x5C30 */
    char unk_5C34[0x104];
    struct Actor *opponent; /* 0x5D38 */
    char unk_5D3C[0x5c];
    int active; /* 0x5D98 */
    char unk_5D9C[0x10];
    Place *pose_matrices; /* 0x5DAC */
    char unk_5DB0[0x1c04];
    Vec3 last_move; /* 0x79B4 */
    char unk_79C0[0xf8];
    float end_frame, frame; /* 0x7AB8 */
    char unk_7AC0[0x4d4];
    int unk_7F94[0x1d2];
} Actor;
typedef struct {
    char unk_000[0x100];
    Place place;
} Body;
typedef struct {
    char unk_0000[0x1d4];
    Place *bones;
    char unk_01D8[0x4404];
} Frame;
typedef struct {
    Body *body;
    char unk_0004[0x45d8];
} Pose;
typedef struct {
    char unk_000[0x13c];
    float eye_x, eye_y, eye_z;
} Camera;
typedef struct {
    Image *first;
    int second;
} Pair;
typedef struct {
    int pose;
    Actor *actor;
    Image *first;
    int second, image;
} Glow;
typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    unsigned short frame;
    int *draw; /* 0x3C */
    int image;
    int ta0, ta1, ta2, ta3; /* 0x44 */
    union {
        int all;
        unsigned char part[4];
    } color;
    int offset_color;
    int unk_5C[2];
    Vec4 speed; /* 0x64 */
    float rate, time, frame_step; /* 0x74 */
    int *owner; /* 0x80 */
    float fall;
} Spark;
typedef struct {
    Image *first;
    int second, base;
    unsigned short low, near, far, high;
    float bottom[2], top[2]; /* 0x14 */
} Ring;
typedef struct {
    Task task;
    Ring work[1];
} Fountain;
typedef struct {
    int index;
    float depth;
    int unk_08[2];
} Hit;
typedef struct {
    int active;
    char unk_04[0x86d8];
} Player;

extern Task *g_task_current;
extern void *g_task_current_work;
extern int g_task_paused, g_match_rule;
extern Camera g_camera_state;
extern Pose g_fighter_model_bones[];
extern Frame g_fighter_models[2];
extern Vec4 g_breath_mouth_offset_character_14, g_breath_mouth_offset, g_breath_velocity;
extern int g_smoke_uv_sheet, g_smoke_uv_sheet_count;
extern short g_ring_edge_count;
extern Vec4 g_wind_drift;
extern Actor g_fighters[2];
extern char k_task_name_edge_smoke[], k_task_name_breath_puff[], k_task_name_edge_smoke_spawner[],
    k_task_name_breath_emitter[], g_view_matrix[], g_vec4_origin[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern float math_vec3_length(Vec4 *), rand_lfsr_unit(void);
extern int rand(void);
extern void math_load_matrix_and_translate(char *, char *);
extern Hit g_particle_hit_spheres[];
extern Player g_fighters_active[2];
extern void task_destroy(Task *, int);
extern float math_sin_turns(float);
extern int math_point_in_cylinder(float *at, float *point, float radius, float low, float high);
extern float math_distance_3d(float *, float *);
extern int mission_has_shifting_wind(Actor *);
extern float rand_lcg_unit(void);
extern int smoke_texture_convert(int file, int first, Ring *ring, int base, int unused, float size);
extern void texture_build_glyph_uvs(int *, float, float);
extern Part *ring_get_edges(void);
extern void texture_free_stage_pages(void), wind_init_directional(void), task_run_all(void);
extern int task_adjust_pool_count(int), task_pool_init(int base, int count),
    archive_get_entry(int file, int index);
extern int syTmrGenGetCount(void), rand_lfsr(void);

#define SMOKE_FRAMES_SCALE 0.015625f /* 1/64 */
#define SMOKE_ALPHA 1.2f
#define FIGHTER_DEPTH_SCALE 2.5f
#define FOOT_ON_FLOOR 0.2f
#define SPARK_SIZE_LEAST 190
#define RING_SIZE_LEAST 388
#define MOST_RATE 0.33f
#define FRAME_END 32
#define FULL_ALPHA_F 255.0f

/* A puff of smoke on its way: it fades and ends after 32 frames. */
void edge_smoke_update(void)
{
    Task *task = g_task_current;
    Spark *p = g_task_current_work;
    float time, a;

    time = p->time;
    time += p->frame_step;
    p->frame = time;
    p->time = time;
    if (p->frame >= FRAME_END) {
        task_destroy(task, 0);
        return;
    }
    a = math_sin_turns(time * SMOKE_FRAMES_SCALE) * SMOKE_ALPHA;
    if (a > 1.0f)
        a = 1.0f;
    p->color.part[3] = a * p->rate * FULL_ALPHA_F;
    task->pos.x += p->speed.x;
    task->pos.y += p->speed.y;
    task->pos.z += p->speed.z;
}

#define SPEED_X_KEEP 0.93f
#define SPEED_Z_KEEP 0.93f
#define FRAME_STEP_GROWTH 1.01f
#define POS_Y_STEP 0.001f

/* The same, but it slows down and rises near a fighter. */
void edge_smoke_near_fighter_update(void)
{
    Task *t = g_task_current;
    Spark *p = g_task_current_work;
    Ring *ring;
    float time, a;
    unsigned i;
    int found;
    ring = ((Fountain *)t->parent)->work;

    time = p->time;
    time += p->frame_step;
    p->frame = time;
    p->time = time;
    if (p->frame >= FRAME_END) {
        task_destroy(t, 0);
        return;
    }
    a = math_sin_turns(time * SMOKE_FRAMES_SCALE) * SMOKE_ALPHA;
    if (a > 1.0f)
        a = 1.0f;
    p->color.part[3] = a * p->rate * FULL_ALPHA_F;
    found = 0;
    for (i = 0; i < 2; i++) {
        Place *bones = (Place *)g_fighter_model_bones[i].body;
        if (g_fighters_active[i].active &&
            math_point_in_cylinder(&bones[3].x, &t->pos.x, 0.7f, ring->bottom[i], ring->top[i])) {
            Hit *hit;
            int bone;
            for (hit = g_particle_hit_spheres, bone = hit->index; bone >= 0;
                 hit++, bone = hit->index) {
                if (math_distance_3d(&bones[bone].x, &t->pos.x) <
                    hit->depth * FIGHTER_DEPTH_SCALE) {
                    found = 1;
                    i = 2;
                    break;
                }
            }
        }
    }
    if (found) {
        p->speed.x *= SPEED_X_KEEP;
        p->speed.z *= SPEED_Z_KEEP;
        p->frame_step *= FRAME_STEP_GROWTH;
        t->pos.y += POS_Y_STEP;
    }
    t->pos.x += p->speed.x;
    t->pos.z += p->speed.z;
}

#define HIGH_OFFSET 0.4f
#define LOW_STEP 0.15f
#define HIGH_STEP 0.15f
#define CHILDREN_LIMIT 70
#define POS_X_RANGE 0.2f
#define POS_X_OFFSET 0.1f
#define POS_Z_RANGE 0.2f
#define POS_Z_OFFSET 0.1f
#define POS_Y_OFFSET (-0.08f)
#define SPEED_Y_RANGE 0.001f
#define WIDTH_SCALE 0.615f
#define HEIGHT_SCALE 0.615f
#define STRETCH_X_LEAST 1.5f
#define X_SCALE 0.7f
#define Z_SCALE 3.0f
#define DEPTH_SCALE 1.05f
#define FRAME_STEP_LEAST 0.11f
#define FRAME_STEP_RANGE 0.3f
#define COLOR 0xffffff

/* Notes how high both fighters reach and lets new smoke rise from the ring's edge or from a foot. */
void edge_smoke_spawner_update(void)
{
    Task *task = g_task_current;
    Ring *w = g_task_current_work;
    int i, n;
    Part *parts;

    for (i = 0; i < 2; i++) {
        Place *bones = g_fighter_models[i].bones;
        float high = bones[4].y + HIGH_OFFSET;
        float low = bones[16].y;
        if (high > low) {
            if (low > bones[19].y)
                low = bones[19].y;
            low -= LOW_STEP;
        } else {
            float swap = low;
            low = high;
            high = swap;
            if (bones[19].y > high)
                high = bones[19].y;
            high += HIGH_STEP;
        }
        w->bottom[i] = low;
        w->top[i] = high;
    }
    parts = ring_get_edges();
    if (task->children <= CHILDREN_LIMIT) {
        for (n = (rand() & 1) + 3; n > 0; n--) {
            Task *s = task_create(SC_TASK_KIND_SPRITE_FACING, 1, edge_smoke_update,
                                  k_task_name_edge_smoke);
            if (s) {
                Spark *spark = (Spark *)(s + 1);
                int k;
                Part *p = parts;
                float along, x, z, speed;
                if (0.8f > rand_lfsr_unit()) {
                    if (!(rand() & 1) || !mission_has_shifting_wind(&g_fighters[0]) ||
                        !mission_has_shifting_wind(&g_fighters[1])) {
                    ring:
                        k = w->low + rand_lfsr() % (w->high - w->low + 1);
                        p += k;
                        along = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
                        if (k > w->near)
                            x = (rand_lfsr_unit() - 0.5f) * 0.5f;
                        else
                            x = -(rand_lfsr_unit() * 0.5f);
                        if (k < w->far)
                            z = (rand_lfsr_unit() - 0.5f) * 0.5f;
                        else
                            z = -(rand_lfsr_unit() * 0.5f);
                        s->pos.x = p->x + (p->x2 - p->x) * along + x;
                        s->pos.z = p->z + (p->z2 - p->z) * along + z;
                        speed = 0.75f + (rand() & SC_RAND_MAX) * 0.000007629628f;
                    } else {
                        int who = rand() & 1;
                        Actor *a = &g_fighters[who];
                        int bone;
                        if (!a->active || fabsf(a->pose_matrices[19].y) > FOOT_ON_FLOOR ||
                            fabsf(a->pose_matrices[16].y) > FOOT_ON_FLOOR) {
                            a = a->opponent;
                            if (!a->active || fabsf(a->pose_matrices[19].y) > FOOT_ON_FLOOR ||
                                fabsf(a->pose_matrices[16].y) > FOOT_ON_FLOOR)
                                goto ring;
                        }
                        bone = (rand() & 1) ? SC_NODE_FOOT_2 : SC_NODE_FOOT_1;
                        if (fabsf(a->pose_matrices[bone].y) > FOOT_ON_FLOOR)
                            bone ^= 1;
                        s->pos.x = a->pose_matrices[bone].x + rand_lfsr_unit() * POS_X_RANGE -
                                   POS_X_OFFSET;
                        s->pos.y =
                            a->pose_matrices[bone].y - (rand() & SC_RAND_MAX) * 0.0000061037013f;
                        s->pos.z =
                            a->pose_matrices[bone].z - rand_lcg_unit() * POS_Z_RANGE - POS_Z_OFFSET;
                        speed = 1.97192f + (rand() & SC_RAND_MAX) * 0.000022888883f;
                    }
                    s->pos.y = POS_Y_OFFSET + rand_lfsr_unit() * 0.25f;
                    spark->speed.x = g_wind_drift.x * speed;
                    spark->speed.z = g_wind_drift.z * speed;
                    spark->speed.y = rand_lfsr_unit() * SPEED_Y_RANGE;
                    spark->sx = ((rand_lfsr() & SC_ROLL_128) + SPARK_SIZE_LEAST) * WIDTH_SCALE;
                    spark->sy = ((rand_lfsr() & SC_ROLL_128) + SPARK_SIZE_LEAST) * HEIGHT_SCALE;
                    if (rand_lfsr() & SC_ROLL_16) {
                        spark->stretch_x = 1.0f;
                        spark->stretch_y = 1.0f;
                    } else {
                        spark->stretch_x = spark->stretch_y = rand_lfsr_unit() + STRETCH_X_LEAST;
                    }
                    spark->depth_scale = 1.0f;
                    spark->rate = 0.13f + rand_lfsr_unit() * 0.13f;
                    spark->frame_step = 0.5f + rand_lfsr_unit() * 0.5f;
                    goto rest;
                } else {
                    int m;
                    float v;

                    s->run = edge_smoke_near_fighter_update;
                    m = w->near + rand_lfsr() % (w->far - w->near - 1) + 1;
                    p += m;
                    along = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
                    x = (rand_lfsr_unit() - 0.5f) * X_SCALE;
                    z = (rand_lfsr_unit() - 0.5f) * Z_SCALE;
                    s->pos.x = p->x + (p->x2 - p->x) * along + x;
                    s->pos.z = p->z + (p->z2 - p->z) * along + z;
                    s->pos.y = POS_Y_OFFSET + rand_lfsr_unit() * 0.25f;
                    v = 1.95f + (rand() & SC_RAND_MAX) * 0.00006561479f;
                    spark->speed.x = g_wind_drift.x * v;
                    spark->speed.z = g_wind_drift.z * v;
                    spark->speed.y = rand_lfsr_unit() * SPEED_Y_RANGE;
                    spark->sx = ((rand_lfsr() & SC_ROLL_256) + RING_SIZE_LEAST) * WIDTH_SCALE;
                    spark->sy = ((rand_lfsr() & SC_ROLL_256) + RING_SIZE_LEAST) * HEIGHT_SCALE;
                    spark->stretch_x = 1.0f;
                    spark->stretch_y = 1.0f;
                    spark->depth_scale = DEPTH_SCALE;
                    spark->rate = 0.1f + rand_lfsr_unit() * 0.16f;
                    spark->frame_step = FRAME_STEP_LEAST + rand_lfsr_unit() * FRAME_STEP_RANGE;
                    goto rest;
                }
            rest:
                s->pos.w = 1.0f;
                spark->kind = 2;
                spark->reload_view = 0;
                spark->on_ground = 0;
                spark->turn = syTmrGenGetCount() & 1;
                spark->frame = 0;
                spark->time = 0.0f;
                spark->draw = &spark->ta0;
                spark->image = w->base;
                spark->ta0 = SC_PVR_TA_SPRITE;
                spark->ta1 = SC_PVR_ISP_NO_DEPTH_WRITE;
                spark->ta2 = w->first->format | SC_PVR_TSP_BLEND;
                spark->ta3 = w->second;
                spark->color.all = COLOR;
                spark->offset_color = 0;
            }
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

#define SPEED_Y_LIMIT (-0.0001f)
#define SPEED_Y_KEEP_LEAST 0.9f
#define SPEED_Y_KEEP_RANGE 0.1f
#define BREATH_PUFF_SPEED_Y_STEP_SCALE 0.00025f
#define STRETCH_X_STEP 0.22f
#define STRETCH_Y_STEP 0.22f
#define TIME_STEP_RANGE 0.3f
#define ALPHA_SCALE 250.0f

/* Carries a puff of breath along, slowing it down and fading it. */
void breath_puff_update(void)
{
    Task *task = g_task_current;
    Spark *spark = g_task_current_work;
    float time, s, gx, gz;

    task->pos.x += spark->speed.x;
    task->pos.y += spark->speed.y;
    task->pos.z += spark->speed.z;
    if (fabsf(spark->speed.x) > 0.0001f)
        spark->speed.x *= 0.75f + (rand() & SC_RAND_MAX) * 0.000007629628f;
    else
        spark->speed.x *= 0.9f + (rand() & SC_RAND_MAX) * 0.0000030518507f;
    if (fabsf(spark->speed.z) > 0.0001f)
        spark->speed.z *= 0.75f + rand_lfsr_unit() * 0.25f;
    else
        spark->speed.z *= 0.9f + rand_lfsr_unit() * 0.1f;
    if (spark->speed.y < SPEED_Y_LIMIT)
        spark->speed.y *= SPEED_Y_KEEP_LEAST + rand_lfsr_unit() * SPEED_Y_KEEP_RANGE;
    spark->speed.y += spark->fall * BREATH_PUFF_SPEED_Y_STEP_SCALE;
    spark->speed.x += ((gx = g_wind_drift.x) * 0.5f + gx * rand_lfsr_unit()) * 0.1f;
    spark->speed.z +=
        ((gz = g_wind_drift.z) * 0.5f + gz * (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * 0.1f;
    spark->stretch_x += STRETCH_X_STEP;
    spark->stretch_y += STRETCH_Y_STEP;
    time = spark->time;
    time += spark->frame_step - rand_lfsr_unit() * TIME_STEP_RANGE;
    spark->frame = time;
    spark->time = time;
    if (spark->frame >= FRAME_END) {
        task_destroy(task, 0);
        return;
    }
    s = math_sin_turns(0.1f + time * 0.0125f) * SMOKE_ALPHA;
    if (s > 1.0f)
        s = 1.0f;
    spark->color.part[3] = s * spark->rate * ALPHA_SCALE;
}

#define MOUTH_OPEN_LIMIT 0.1f
#define HEAT_KEEP_RANGE 0.12f
#define HEAT_KEEP_LEAST 0.8f
#define FAR_LIMIT 1.15f
#define HEAT_LIMIT 0.15f
#define WIDTH 9.224999f
#define HEIGHT 9.224999f
#define FRAME_STEP 0.7111111f
#define SPEED_X_STEP_SCALE 0.8f
#define BREATH_EMITTER_SPEED_Y_STEP_SCALE 0.3f
#define SPEED_Z_STEP_SCALE 0.8f
#define HEAT_STEP 0.1f
#define FALL 0.3f
#define WAIT 3

/* Lets a fighter's breath show in the cold air, while the camera is far enough. */
void breath_emitter_update(void)
{
    Task *task = g_task_current;
    Glow *glow = g_task_current_work;
    Actor *actor = glow->actor;
    float far, half, top, heat;
    Vec4 to_mouth, one, two;

    if (g_match_rule != SC_RULE_CHARACTER_PROFILES) {
        Place *place = &g_fighter_model_bones[actor->side].body->place;
        to_mouth.x = place->x - g_camera_state.eye_x;
        to_mouth.y = place->y - g_camera_state.eye_y;
        to_mouth.z = place->z - g_camera_state.eye_z;
        far = math_vec3_length(&to_mouth);
    } else {
        far = 0.1f;
    }
    if (!g_task_paused && actor->active) {
        half = actor->end_frame * 0.5f;
        top = half + 2.0f;
        if (!(actor->mouth_open > MOUTH_OPEN_LIMIT) && actor->frame > half && top > actor->frame)
            actor->mouth_open = 2.0f;
        heat = actor->mouth_open;
        heat *= rand_lfsr_unit() * HEAT_KEEP_RANGE + HEAT_KEEP_LEAST;
        actor->mouth_open = heat;
        if (far > FAR_LIMIT && !task->wait && heat > HEAT_LIMIT) {
            Task *puff_task = task_create(SC_TASK_KIND_SPRITE_FACING, 1, breath_puff_update,
                                          k_task_name_breath_puff);
            if (puff_task) {
                Spark *puff = (Spark *)(puff_task + 1);
                Vec4 *from;
                puff->owner = actor->unk_7F94;
                puff->sx = WIDTH;
                puff->sy = HEIGHT;
                puff->stretch_x = 1.0f;
                puff->stretch_y = 1.0f;
                puff->depth_scale = DEPTH_SCALE;
                puff->kind = 2;
                puff->reload_view = 0;
                puff->on_ground = 0;
                puff->turn = rand() & SC_ROLL_4;
                puff->draw = &puff->ta0;
                puff->image = glow->image;
                if (puff->rate > MOST_RATE)
                    puff->rate = MOST_RATE;
                puff->time = 0.0f;
                puff->frame_step = FRAME_STEP;
                puff->ta0 = SC_PVR_TA_SPRITE;
                puff->ta1 = SC_PVR_ISP_NO_DEPTH_WRITE;
                puff->ta2 = glow->first->format | SC_PVR_TSP_BLEND;
                puff->ta3 = glow->second;
                puff->color.all = COLOR;
                puff->offset_color = 0;
                if (actor->character != SC_CHAR_LIZARDMAN) {
                    puff->rate = heat * 0.17f + 0.005f;
                    from = &g_breath_mouth_offset;
                } else {
                    puff->rate = heat * 0.031415925f + 0.000765f;
                    from = &g_breath_mouth_offset_character_14;
                }
                ld_ext(&g_fighter_model_bones[glow->pose].body->place);
                ftrv((float *)from, (float *)&puff_task->pos);
                ftrv((float *)&g_breath_velocity, (float *)&puff->speed);
                puff->speed.x += actor->last_move.x * SPEED_X_STEP_SCALE;
                puff->speed.y += actor->last_move.y * BREATH_EMITTER_SPEED_Y_STEP_SCALE;
                puff->speed.z += actor->last_move.z * SPEED_Z_STEP_SCALE;
                heat += HEAT_STEP;
                puff->speed.x *= heat;
                puff->speed.y *= heat;
                puff->speed.z *= heat;
                if (puff->speed.y > 0.0f) {
                    puff->fall = FALL;
                    puff->speed.y *= 0.5f;
                } else {
                    puff->fall = 1.0f;
                }
            }
            task->wait = WAIT;
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

#define SMOKE_TEXTURE_CONVERT_SCALE 1.15f
#define SMOKE_UV_SHEET_COUNT 32

/* Makes the ring's picture; returns the end of the memory used. */
int smoke_texture_create(int base, int file, Ring **ring, int *where)
{
    Ring *r = *ring;
    int at;

    smoke_texture_convert(file, 1, r, base, 0, SMOKE_TEXTURE_CONVERT_SCALE);
    at = (base + SC_ALIGN_32) & ~SC_ALIGN_32;
    base = at + 0x200;
    g_smoke_uv_sheet_count = SMOKE_UV_SHEET_COUNT;
    g_smoke_uv_sheet = at;
    if (where)
        *where = at;
    texture_build_glyph_uvs(&g_smoke_uv_sheet, 256.0f, 256.0f);
    g_task_current_work = r;
    return base;
}

/* Starts the smoke around the ring's edge and finds which of the edges lie near the middle. */
int edge_smoke_spawner_create(int base, int file)
{
    Task *task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, edge_smoke_spawner_update,
                             k_task_name_edge_smoke_spawner);
    Ring *ring = ((Fountain *)task)->work;
    int low = 99, near = 99, high = 0, far = 0;
    Part *p;
    short count;
    int n, i;

    p = ring_get_edges();
    count = g_ring_edge_count;
    i = 0;
    for (n = count; n > 0; n--) {
        float at = p->at - p->size * 0.5f;
        if ((at > 0.375f && at < 1.125f) || (at < 0.375f && at < 0.125f)) {
            if ((at > 0.47222221f && at < 1.0277778f) || (at < 0.47222221f && at < 0.027777792f)) {
                if (near > i)
                    near = i;
                if (low > i)
                    low = i;
                if (far < i)
                    far = i;
                if (high < i)
                    high = i;
            } else {
                if (low > i)
                    low = i;
                if (high < i)
                    high = i;
            }
        }
        i++;
        p++;
    }
    ring->low = low;
    ring->near = near;
    ring->high = high;
    ring->far = far;
    base = smoke_texture_create(base, file, &ring, &ring->base);
    return base;
}

/* Gives both fighters visible breath. */
void breath_emitters_create(Pair *from, int image)
{
    int i;
    for (i = 0; i < 2; i++) {
        Task *task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, breath_emitter_update,
                                 k_task_name_breath_emitter);
        Glow *glow = (Glow *)(task + 1);

        glow->second = from->second;
        glow->first = from->first;
        glow->image = image;
        glow->pose = g_fighters[i].side;
        glow->actor = &g_fighters[i];
        glow->actor->mouth_open = 0.0f;
    }
}

#define TASK_POOL_SIZE 170
#define WIND_DRIFT_X 0.007f
#define WIND_DRIFT_Z 0.011f

/* Starts the stage's effects; returns the end of the memory used. */
int stage_cold_mist_setup(int base, int file)
{
    int count;
    Ring *ring;

    texture_free_stage_pages();
    count = task_adjust_pool_count(TASK_POOL_SIZE);
    g_wind_drift.x = WIND_DRIFT_X;
    g_wind_drift.y = 0.0f;
    g_wind_drift.z = WIND_DRIFT_Z;
    g_wind_drift.w = 0.0f;
    wind_init_directional();
    base = task_pool_init(base, count);
    base = edge_smoke_spawner_create(base, archive_get_entry(file, 0));
    ring = g_task_current_work;
    breath_emitters_create((Pair *)ring, ring->base);
    return base;
}

/* Starts the random numbers somewhere else each time. */
void stage_cold_mist_update(void)
{
    int n;
    task_run_all();
    for (n = syTmrGenGetCount() & SC_ROLL_64; n > 0; n--)
        rand_lfsr();
}
