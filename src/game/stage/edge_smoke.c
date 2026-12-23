/* @unit 8c077120-8c078580 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                               /* 0x20 */
    int unk_30[4];
} Task;
typedef struct { int unk_00[12]; int format; } Image;
typedef struct {
    float x, z, x2, z2;
    float size, at;                         /* 0x10 */
    int unk_18[4];
} Part;
typedef struct { float m[12]; float x, y, z, w; } Place;
typedef struct Actor {
    char unk_0000[0x5c00];
    float heat;                             /* 0x5C00 */
    int unk_5C04[2];
    int pose;                               /* 0x5C0C */
    int unk_5C10[8];
    int kind;                               /* 0x5C30 */
    char unk_5C34[0x104];
    struct Actor *other;                    /* 0x5D38 */
    char unk_5D3C[0x5c];
    int shown;                              /* 0x5D98 */
    char unk_5D9C[0x10];
    Place *bones;                           /* 0x5DAC */
    char unk_5DB0[0x1c04];
    Vec3 speed;                             /* 0x79B4 */
    char unk_79C0[0xf8];
    float tall, height;                     /* 0x7AB8 */
    char unk_7AC0[0x4d4];
    int unk_7F94[0x1d2];
} Actor;
typedef struct { char unk_000[0x100]; Place place; } Body;
typedef struct { char unk_0000[0x1d4]; Place *bones; char unk_01D8[0x4404]; } Frame;
typedef struct { Body *body; char unk_0004[0x45d8]; } Pose;
typedef struct { char unk_000[0x13c]; float x, y, z; } Camera;
typedef struct { Image *first; int second; } Pair;
typedef struct { int pose; Actor *actor; Image *first; int second, image; } Glow;
typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    unsigned short frame;
    int *draw;                              /* 0x3C */
    int image;
    int ta0, ta1, ta2, ta3;                 /* 0x44 */
    union { int all; unsigned char part[4]; } color;
    int offset_color;
    int unk_5C[2];
    Vec4 speed;                             /* 0x64 */
    float rate, time, frame_step;               /* 0x74 */
    int *owner;                             /* 0x80 */
    float fall;
} Spark;
typedef struct {
    Image *first;
    int second, base;
    unsigned short low, near, far, high;
    float bottom[2], top[2];                /* 0x14 */
} Ring;
typedef struct { Task task; Ring work[1]; } Fountain;
typedef struct { int index; float depth; int unk_08[2]; } Hit;
typedef struct { int active; char unk_04[0x86d8]; } Player;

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
extern char k_task_name_edge_smoke[], k_task_name_breath_puff[], k_task_name_edge_smoke_spawner[], k_task_name_breath_emitter[], g_view_matrix[], g_vec4_origin[];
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
extern int task_adjust_pool_count(int), task_pool_init(int base, int count), archive_get_entry(int file, int index);
extern int syTmrGenGetCount(void), rand_lfsr(void);

/* A spark on its way: it fades and ends after 32 frames. */
void edge_smoke_update(void)
{
    Task *t = g_task_current;
    Spark *p = g_task_current_work;
    float time, a;

    time = p->time;
    time += p->frame_step;
    p->frame = time;
    p->time = time;
    if (p->frame >= 32) {
        task_destroy(t, 0);
        return;
    }
    a = math_sin_turns(time * 0.015625f) * 1.2f;
    if (a > 1.0f) a = 1.0f;
    p->color.part[3] = a * p->rate * 255.0f;
    t->pos.x += p->speed.x;
    t->pos.y += p->speed.y;
    t->pos.z += p->speed.z;
}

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
    if (p->frame >= 32) {
        task_destroy(t, 0);
        return;
    }
    a = math_sin_turns(time * 0.015625f) * 1.2f;
    if (a > 1.0f) a = 1.0f;
    p->color.part[3] = a * p->rate * 255.0f;
    found = 0;
    for (i = 0; i < 2; i++) {
        Place *bones = (Place *)g_fighter_model_bones[i].body;
        if (g_fighters_active[i].active && math_point_in_cylinder(&bones[3].x, &t->pos.x, 0.7f, ring->bottom[i], ring->top[i])) {
            Hit *hit;
            int bone;
            for (hit = g_particle_hit_spheres, bone = hit->index; bone >= 0; hit++, bone = hit->index) {
                if (math_distance_3d(&bones[bone].x, &t->pos.x) < hit->depth * 2.5f) {
                    found = 1;
                    i = 2;
                    break;
                }

            }
        }
    }
    if (found) {
        p->speed.x *= 0.93f;
        p->speed.z *= 0.93f;
        p->frame_step *= 1.01f;
        t->pos.y += 0.001f;
    }
    t->pos.x += p->speed.x;
    t->pos.z += p->speed.z;
}

/* Notes how high both fighters reach and throws up new sparks from the ring or from a foot. */
void edge_smoke_spawner_update(void)
{
    Task *t = g_task_current;
    Ring *w = g_task_current_work;
    int i, n;
    Part *parts;

    for (i = 0; i < 2; i++) {
        Place *bones = g_fighter_models[i].bones;
        float high = bones[4].y + 0.4f;
        float low = bones[16].y;
        if (high > low) {
            if (low > bones[19].y) low = bones[19].y;
            low -= 0.15f;
        } else {
            float swap = low;
            low = high;
            high = swap;
            if (bones[19].y > high) high = bones[19].y;
            high += 0.15f;
        }
        w->bottom[i] = low;
        w->top[i] = high;
    }
    parts = ring_get_edges();
    if (t->children <= 70) {
        for (n = (rand() & 1) + 3; n > 0; n--) {
            Task *s = task_create(2, 1, edge_smoke_update, k_task_name_edge_smoke);
            if (s) {
                Spark *d = (Spark *)(s + 1);
                int k;
                Part *p = parts;
                float along, x, z, speed;
                if (0.8f > rand_lfsr_unit()) {
                    if (!(rand() & 1) || !mission_has_shifting_wind(&g_fighters[0]) || !mission_has_shifting_wind(&g_fighters[1])) {
                    ring:
                        k = w->low + rand_lfsr() % (w->high - w->low + 1);
                        p += k;
                        along = (rand() & 0x7fff) * 0.00003051851f;
                        if (k > w->near) x = (rand_lfsr_unit() - 0.5f) * 0.5f;
                        else x = -(rand_lfsr_unit() * 0.5f);
                        if (k < w->far) z = (rand_lfsr_unit() - 0.5f) * 0.5f;
                        else z = -(rand_lfsr_unit() * 0.5f);
                        s->pos.x = p->x + (p->x2 - p->x) * along + x;
                        s->pos.z = p->z + (p->z2 - p->z) * along + z;
                        speed = 0.75f + (rand() & 0x7fff) * 0.000007629628f;
                    } else {
                        int who = rand() & 1;
                        Actor *a = &g_fighters[who];
                        int bone;
                        if (!a->shown || fabsf(a->bones[19].y) > 0.2f || fabsf(a->bones[16].y) > 0.2f) {
                            a = a->other;
                            if (!a->shown || fabsf(a->bones[19].y) > 0.2f || fabsf(a->bones[16].y) > 0.2f) goto ring;
                        }
                        bone = (rand() & 1) ? 19 : 16;
                        if (fabsf(a->bones[bone].y) > 0.2f) bone ^= 1;
                        s->pos.x = a->bones[bone].x + rand_lfsr_unit() * 0.2f - 0.1f;
                        s->pos.y = a->bones[bone].y - (rand() & 0x7fff) * 0.0000061037013f;
                        s->pos.z = a->bones[bone].z - rand_lcg_unit() * 0.2f - 0.1f;
                        speed = 1.97192f + (rand() & 0x7fff) * 0.000022888883f;
                    }
                    s->pos.y = -0.08f + rand_lfsr_unit() * 0.25f;
                    d->speed.x = g_wind_drift.x * speed;
                    d->speed.z = g_wind_drift.z * speed;
                    d->speed.y = rand_lfsr_unit() * 0.001f;
                    d->sx = ((rand_lfsr() & 127) + 190) * 0.615f;
                    d->sy = ((rand_lfsr() & 127) + 190) * 0.615f;
                    if (rand_lfsr() & 15) {
                        d->stretch_x = 1.0f;
                        d->stretch_y = 1.0f;
                    } else {
                        d->stretch_x = d->stretch_y = rand_lfsr_unit() + 1.5f;
                    }
                    d->depth_scale = 1.0f;
                    d->rate = 0.13f + rand_lfsr_unit() * 0.13f;
                    d->frame_step = 0.5f + rand_lfsr_unit() * 0.5f;
                    goto rest;
                } else {
                    int m;
                    float v;

                    s->run = edge_smoke_near_fighter_update;
                    m = w->near + rand_lfsr() % (w->far - w->near - 1) + 1;
                    p += m;
                    along = (rand() & 0x7fff) * 0.00003051851f;
                    x = (rand_lfsr_unit() - 0.5f) * 0.7f;
                    z = (rand_lfsr_unit() - 0.5f) * 3.0f;
                    s->pos.x = p->x + (p->x2 - p->x) * along + x;
                    s->pos.z = p->z + (p->z2 - p->z) * along + z;
                    s->pos.y = -0.08f + rand_lfsr_unit() * 0.25f;
                    v = 1.95f + (rand() & 0x7fff) * 0.00006561479f;
                    d->speed.x = g_wind_drift.x * v;
                    d->speed.z = g_wind_drift.z * v;
                    d->speed.y = rand_lfsr_unit() * 0.001f;
                    d->sx = ((rand_lfsr() & 255) + 388) * 0.615f;
                    d->sy = ((rand_lfsr() & 255) + 388) * 0.615f;
                    d->stretch_x = 1.0f;
                    d->stretch_y = 1.0f;
                    d->depth_scale = 1.05f;
                    d->rate = 0.1f + rand_lfsr_unit() * 0.16f;
                    d->frame_step = 0.11f + rand_lfsr_unit() * 0.3f;
                    goto rest;
                }
            rest:
                s->pos.w = 1.0f;
                d->kind = 2;
                d->reload_view = 0;
                d->on_ground = 0;
                d->turn = syTmrGenGetCount() & 1;
                d->frame = 0;
                d->time = 0.0f;
                d->draw = &d->ta0;
                d->image = w->base;
                d->ta0 = 0xa0800009;
                d->ta1 = 0xcc000000;
                d->ta2 = w->first->format | 0x9491a0c0;
                d->ta3 = w->second;
                d->color.all = 0xffffff;
                d->offset_color = 0;
            }
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

/* Carries a spark along, slowing it down and fading it. */
void breath_puff_update(void)
{
    Task *t = g_task_current;
    Spark *d = g_task_current_work;
    float time, s, gx, gz;

    t->pos.x += d->speed.x;
    t->pos.y += d->speed.y;
    t->pos.z += d->speed.z;
    if (fabsf(d->speed.x) > 0.0001f) d->speed.x *= 0.75f + (rand() & 0x7fff) * 0.000007629628f;
    else d->speed.x *= 0.9f + (rand() & 0x7fff) * 0.0000030518507f;
    if (fabsf(d->speed.z) > 0.0001f) d->speed.z *= 0.75f + rand_lfsr_unit() * 0.25f;
    else d->speed.z *= 0.9f + rand_lfsr_unit() * 0.1f;
    if (d->speed.y < -0.0001f) d->speed.y *= 0.9f + rand_lfsr_unit() * 0.1f;
    d->speed.y += d->fall * 0.00025f;
    d->speed.x += ((gx = g_wind_drift.x) * 0.5f + gx * rand_lfsr_unit()) * 0.1f;
    d->speed.z += ((gz = g_wind_drift.z) * 0.5f + gz * (rand() & 0x7fff) * 0.00003051851f) * 0.1f;
    d->stretch_x += 0.22f;
    d->stretch_y += 0.22f;
    time = d->time;
    time += d->frame_step - rand_lfsr_unit() * 0.3f;
    d->frame = time;
    d->time = time;
    if (d->frame >= 32) {
        task_destroy(t, 0);
        return;
    }
    s = math_sin_turns(0.1f + time * 0.0125f) * 1.2f;
    if (s > 1.0f) s = 1.0f;
    d->color.part[3] = s * d->rate * 250.0f;
}

/* Throws sparks off an actor that has been hit, while the camera is far enough. */
void breath_emitter_update(void)
{
    Task *t = g_task_current;
    Glow *w = g_task_current_work;
    Actor *a = w->actor;
    float far, half, top, heat;
    Vec4 to, one, two;

    if (g_match_rule != 13) {
        Place *p = &g_fighter_model_bones[a->pose].body->place;
        to.x = p->x - g_camera_state.x;
        to.y = p->y - g_camera_state.y;
        to.z = p->z - g_camera_state.z;
        far = math_vec3_length(&to);
    } else {
        far = 0.1f;
    }
    if (!g_task_paused && a->shown) {
        half = a->tall * 0.5f;
        top = half + 2.0f;
        if (!(a->heat > 0.1f) && a->height > half && top > a->height) a->heat = 2.0f;
        heat = a->heat;
        heat *= rand_lfsr_unit() * 0.12f + 0.8f;
        a->heat = heat;
        if (far > 1.15f && !t->wait && heat > 0.15f) {
            Task *n = task_create(2, 1, breath_puff_update, k_task_name_breath_puff);
            if (n) {
                Spark *d = (Spark *)(n + 1);
                Vec4 *from;
                d->owner = a->unk_7F94;
                d->sx = 9.224999f;
                d->sy = 9.224999f;
                d->stretch_x = 1.0f;
                d->stretch_y = 1.0f;
                d->depth_scale = 1.05f;
                d->kind = 2;
                d->reload_view = 0;
                d->on_ground = 0;
                d->turn = rand() & 3;
                d->draw = &d->ta0;
                d->image = w->image;
                if (d->rate > 0.33f) d->rate = 0.33f;
                d->time = 0.0f;
                d->frame_step = 0.7111111f;
                d->ta0 = 0xa0800009;
                d->ta1 = 0xcc000000;
                d->ta2 = w->first->format | 0x9491a0c0;
                d->ta3 = w->second;
                d->color.all = 0xffffff;
                d->offset_color = 0;
                if (a->kind != 14) {
                    d->rate = heat * 0.17f + 0.005f;
                    from = &g_breath_mouth_offset;
                } else {
                    d->rate = heat * 0.031415925f + 0.000765f;
                    from = &g_breath_mouth_offset_character_14;
                }
                ld_ext(&g_fighter_model_bones[w->pose].body->place);
                ftrv((float *)from, (float *)&n->pos);
                ftrv((float *)&g_breath_velocity, (float *)&d->speed);
                d->speed.x += a->speed.x * 0.8f;
                d->speed.y += a->speed.y * 0.3f;
                d->speed.z += a->speed.z * 0.8f;
                heat += 0.1f;
                d->speed.x *= heat;
                d->speed.y *= heat;
                d->speed.z *= heat;
                if (d->speed.y > 0.0f) {
                    d->fall = 0.3f;
                    d->speed.y *= 0.5f;
                } else {
                    d->fall = 1.0f;
                }
            }
            t->wait = 3;
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

/* Makes the ring's picture; returns the end of the memory used. */
int smoke_texture_create(int base, int file, Ring **ring, int *where)
{
    Ring *r = *ring;
    int at;

    smoke_texture_convert(file, 1, r, base, 0, 1.15f);
    at = (base + 31) & ~31;
    base = at + 0x200;
    g_smoke_uv_sheet_count = 32;
    g_smoke_uv_sheet = at;
    if (where) *where = at;
    texture_build_glyph_uvs(&g_smoke_uv_sheet, 256.0f, 256.0f);
    g_task_current_work = r;
    return base;
}

/* Starts the ring around the stage and finds which of its parts lie near the middle. */
int edge_smoke_spawner_create(int base, int file)
{
    Task *task = task_create(8, 1, edge_smoke_spawner_update, k_task_name_edge_smoke_spawner);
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
                if (near > i) near = i;
                if (low > i) low = i;
                if (far < i) far = i;
                if (high < i) high = i;
            } else {
                if (low > i) low = i;
                if (high < i) high = i;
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

/* Gives both actors a glow. */
void breath_emitters_create(Pair *from, int image)
{
    int i;
    for (i = 0; i < 2; i++) {
        Task *n = task_create(8, 1, breath_emitter_update, k_task_name_breath_emitter);
        Glow *g = (Glow *)(n + 1);

        g->second = from->second;
        g->first = from->first;
        g->image = image;
        g->pose = g_fighters[i].pose;
        g->actor = &g_fighters[i];
        g->actor->heat = 0.0f;
    }
}

/* Starts the stage's effects; returns the end of the memory used. */
int stage_cold_mist_setup(int base, int file)
{
    int count;
    Ring *ring;

    texture_free_stage_pages();
    count = task_adjust_pool_count(170);
    g_wind_drift.x = 0.007f;
    g_wind_drift.y = 0.0f;
    g_wind_drift.z = 0.011f;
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
    for (n = syTmrGenGetCount() & 63; n > 0; n--) rand_lfsr();
}
