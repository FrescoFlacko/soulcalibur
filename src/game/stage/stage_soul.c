/* @unit 8c08b1c0-8c08d0c0  @fill NOP:00 -round=zero -speed */
#include "game/stage_task.h"

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

/* A leaf blown around the stage. */
typedef struct { float f[4]; } Frame;
typedef struct {
    int unk_00[3];
    float size;                     /* 0x0C */
    float pitch, yaw, roll;         /* 0x10 */
    void *packet;                   /* 0x1C */
    unsigned char unk_20, unk_21, unk_22, unk_23;
    void *shape, *corners, *normals, *uv;       /* 0x24 */
    float uv_rect;
    int unk_38;
    float unk_3C;
    float scale_x, scale_y, scale_z;
    int unk_4C;
    int parameter, isp, tsp, tcw;      /* 0x50 */
    int unk_60[4];
    Frame *frames;                  /* 0x70 */
    float time;
    int turning;
    float unk_7C, unk_80, unk_84;
    Vec3 speed;                     /* 0x88 */
} Leaf;
typedef struct { float x, y, z, w; } Vec4;
typedef struct Star Star;

extern Task *g_task_current;
extern void *g_task_current_work;
extern int rand(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
extern void render_unpack_uv16(Frame *frame, float *out);
extern void task_destroy(Task *task, int mode);
extern Star *starfield_generate_random(Star **pool, int count);
extern void *starfield_create(void *caller, float a, float b, float c, float d, float e, float f,
                          float g, Star *stars, float h, float i);

void effect_soul_spark_update(void)
{
    Task *task = g_task_current;
    Leaf *work = (Leaf *)g_task_current_work;
    float time, drag;
    int frame;

    work->roll -= 0.141421356f;
    work->roll -= math_floor(work->roll);
    time = work->time;
    time += RANDOM(0.17f) + 0.6f;
    frame = time;
    if (frame >= 32) {
        frame %= 45;
        frame += 12;
        time -= math_floor(time);
        time += frame;
    }
    work->time = time;
    render_unpack_uv16(&work->frames[frame], &work->uv_rect);
    task->pos.x += work->speed.x;
    task->pos.y += work->speed.y;
    task->pos.z += work->speed.z;
    drag = rand_lfsr_unit() * 0.05f + 0.95f;
    work->speed.x *= drag;
    work->speed.y *= drag;
    work->speed.z *= drag;
    work->scale_x -= RANDOM(0.14414213f) + 0.01f;
    work->scale_y -= RANDOM(0.14414213f) + 0.01f;
    if (work->scale_z < 2.0f)
        work->scale_z += RANDOM(0.002236068f) + 0.1f;
    else
        work->scale_z += RANDOM(0.022236068f) + 0.025f;
    if (work->scale_x < 0.0001f || work->scale_y < 0.0001f)
        task_destroy(task, 0);
}

void *stage_soul_create_star_layers(void *caller, int count)
{
    int i;
    Star *stars;

    for (i = 0; i < 3; i++) {
        stars = starfield_generate_random((Star **)&caller, -count);
        caller = starfield_create(caller, (float)i * (1.0f / 24.0f), 0.0f, 0.328549117f, 0.9791666f, ((float)i * 7.0f + 44.0f) * 1.1574074e-05f,
                              0.0f, -((float)i * 0.333f), stars, -4000000.0f, -5000000.0f);
    }
    return caller;
}

/* The path of a twisting tube, 11 rings of 23 points. */
void aurora_build_vertices(Vec4 *out, float a, float b, float c)
{
    float sn, cs, depth, height, x, s, co, phase, width, wave, angle, k, c3, c4, c5, size, width2;
    int i, j;

    width = 0.0f;
    depth = -600.0f;
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = -599.0f;
    out->w = 1.0f;
    k = 5.0f;
    out++;
    for (i = 0; i < 11; i++) {
        width += i * 6.33333333f + 17.2727273f;
        if (k > 0.0f)
            depth += k * 3.825f + 69.5454545f;
        else
            depth += 69.5454545f - k * 10.0f;
        k -= 1.0f;
        phase = 0.0f;
        x = width * (math_sin_turns(a) * 0.2f + 1.0f);
        angle = b;
        fsca((int)(c * 65535.0f), &sn, &cs);
        sn *= x * 0.3934463f;
        cs *= x * 0.3934463f;
        height = x * (math_sin_turns(angle * 0.1f) * 0.1999f + 1.0f);
        wave = 765.0f / (29.5f - k * 4.12310563f);
        for (j = 0; j < 23; j++) {
            fsca((int)(phase * 65535.0f), &s, &co);
            out->x = sn + s * x;
            out->y = cs + co * height;
            out->z = depth + math_sin_turns(angle) * wave;
            out->w = 1.0f;
            phase += 1.0f / 23.0f;
            out++;
            angle += 2.0f / 23.0f;
        }
        a += 0.13689918f;
        b -= 0.360555128f;
        c -= 0.0853973106f;
    }
}

void aurora_clear_colors(int *out)
{
    int i, j;

    for (i = 0; i < 11; i++) {
        for (j = 0; j < 23; j++) {
            out[0] = 0;
            out[1] = 0;
            out += 2;
        }
    }
}

#define fabs(x)             _builtin_fabsf(x)
#define sqrt(x)             _builtin_sqrtf(x)

/* A disc of 11 rings of 23 vertices around a centre vertex. */
#define RINGS 11
#define NOISE(x) ((x) * 0x2C0B0)
#define SPOKES 23

typedef struct { float u, v; } TexCoord;
typedef union {
    unsigned int value;
    struct { unsigned char blue, green, red, alpha; } part;
} Colour;
typedef struct { Colour base, offset; } VertexColour;


void aurora_build_colors(Vec4 *vertex, VertexColour *out, float time)
{
    float v878211;
    Vec4 *centre = vertex;
    float v992939;
    Colour next;
    float phase, flicker, red, green, blue;
    float v0, v1, v2, v3;
    float fraction, rest;
 float r, g, b, light, dx, dy, dz, d;
    int seed, seed2, i, j, t, u;

    phase = time * 100.0f;
    phase -= math_floor(phase);
    flicker = math_sin_turns(phase) * 0.1f + 1.0f;
    out->base.value = 0xFFC9E0F8;
    vertex++;
    seed = time;
    red = flicker * 31.0f;
    v992939 = flicker * 51.0f;
    green = v992939;
    blue = flicker * 79.0f;
    out->offset.value = 0x43637F;
    out++;
    seed *= 43;
    seed2 = seed + 43;
    fraction = time - math_floor(time);
    rest = 1.0f - fraction;
    for (i = 0; i < RINGS; i++) {
        for (j = 0; j < SPOKES; j++) {
t = seed;
out->base.value = t * 0x2C0B0;
next.value = seed2 * 0x2C0B0;
            r = out->base.part.red * rest + next.part.red * fraction;
            g = out->base.part.green * rest + next.part.green * fraction;
            b = out->base.part.blue * rest + next.part.blue * fraction;
            light = -(vertex->z * 0.00219298224f);
            if (light > 1.0f)
                light = 1.0f;
            else if (i == 10)
                light = 0.0f;
            else if (i == 9)
                light *= 0.5f;
            light = 1.0f - light;
            light = 1.0f - light * light * 1.35f;
            if (light < 0.0f)
                light = 0.0f;
            light *= 0.37f;
            r *= light;
            g *= light;
            b *= light;
            dx = fabs(vertex->x - centre->x);
            dy = fabs(vertex->y - centre->y);
            dz = vertex->z - centre->z;
            d = sqrt(dx * dx * dx + dy * dy * dy + dz * dz);
            light = 141.42f / d;
            if (light > 1.2f)
                light = 1.2f;
            v878211 = light * light * light;
            v2 = v878211;
            switch (j & 7) {
            case 1:
            case 5:
                v2 *= 2.0f;
                break;
            case 0:
            case 3:
            case 7:
                v2 *= 0.6f;
                break;
            case 2:
            case 4:
                break;
            }
            v2 *= (255.0f - b) * 0.001953125f + 0.8f;

            if (v2 < 0.05f)
                v2 = 0.0f;
            r += red * v2;
            g += green * v2;
            b += blue * v2;
            out->offset.value = 0;
            if (r > 255.0f) {
                r = 255.0f;
out->offset.part.red = 0;
            }
            if (g > 255.0f) {
                g = 255.0f;
out->offset.part.green = 0;
            }
            if (b > 255.0f) {
                b = 255.0f;
out->offset.part.blue = 0;
            }
            out->base.part.red = r;
            out->base.part.green = g;
            out->base.part.blue = b;
            vertex++;
            seed++;
            out++;
            seed2++;
            if (i < 0)
                j = SPOKES;
        }
    }
    while (0) { if (blue > 0.0f) break; } /* SHC regalloc barrier */
    out->base.value = 0;
    out->offset.value = 0;
}

void aurora_build_uv(TexCoord *out)
{
    float s, c, radius, angle;
    int i, j;

    out->u = 0.5f;
    out->v = 0.5f;
    out++;
    for (i = 1; i <= 11; i++) {
        radius = (float)i * (0.5f / 11.0f);
        angle = 0.0f - (float)i * (0.5f / 22.0f);
        for (j = 0; j < SPOKES; j++) {
            fsca((int)(angle * 65535.0f), &s, &c);
            out->u = radius * s + 0.5f;
            out->v = radius * c + 0.5f;
            out++;
            angle += 0.043478258f;
        }
    }
}

void aurora_build_strips(unsigned char *out)
{
    int i, j;

    for (i = 0; i < SPOKES; i++) {
        *out++ = SPOKES;
        *out++ = 0;
        for (j = 0; j < RINGS; j++) {
            *out++ = j * SPOKES + i + 1;
            *out++ = j * SPOKES + (i + 1) % SPOKES + 1;
        }
    }
    *out = 0;
}

/* Work data of the two tunnel tasks below. The `if (0)` lines emit no code; they only settle register ties. */
typedef struct { char unk_00[8]; int format; char unk_0C[0x1C - 0x0C]; unsigned int address; char unk_20[0x30 - 0x20]; int flags; } Texture;
typedef struct {
    int unk_00[3];
    float size;                     /* 0x0C */
    float pitch, yaw, roll;         /* 0x10 */
    void *packet;                   /* 0x1C */
    unsigned char unk_20, unk_21, unk_22, unk_23;
    Vec4 *vertices;                 /* 0x24 */
    VertexColour *colours;
    TexCoord *uv;
    unsigned char *strips;          /* 0x30 */
    float unk_34, unk_38, unk_3C;
    float unk_40, unk_44, unk_48;
    int unk_4C;
    int parameter, isp, tsp, tcw;      /* 0x50 */
    int unk_60[4];
    Texture *texture;               /* 0x70 */
    int texture_word;
    float colour_time, twist_phase, depth_offset, bend_phase, x_phase, y_phase, z_phase;
} Tunnel;
typedef struct { char unk_00[104]; float pitch; char unk_6C[124 - 108]; float yaw; } Clock;
typedef struct { char unk_00[84]; Mtx view; Mtx last_view; } Camera;

extern Clock g_camera_state;
extern Camera g_render_state;
extern char k_task_name_soul_aurora[];
typedef struct { char unk_00[0x17AFE0]; char texture_buffer[32]; } Textures;
extern Textures *g_work_ram;
extern int g_palette_active[];
extern int g_palette_dirty_banks;
extern float rand_lcg_unit(void);
extern Task *task_create(int, int, void (*)(void), void *);
extern void texture_load_pal4(void *, int, int, void *, void *);
extern void palette_shift_from_color(int y, int height, float shade, int mode);

#define WORK(task) ((void *)((char *)(task) + 64))

#define WRAP(t) t -= math_floor(t); if (t < 0.0f) t = 1.0f - t;
/* The shorter way round the circle from `from` to `to`. */
#define TURN(from, to, step, way, K) \
    d = to - from; \
    if (d > 0.0f) { \
        e = from - to + 1.0f; \
        if (e > d) { step = K * d; way = d; } else { step = -(K * e); way = -e; } \
    } else { \
        d = -d; \
        e = to - from + 1.0f; \
        if (e > d) { step = -(K * d); way = -d; } else { step = K * e; way = e; } \
    }

/* What both tasks share once yaw has been turned. */
#define TAIL(K) \
    { \
        float d, e; \
        t = g_camera_state.pitch * 0.3f; \
        WRAP(t) \
        d = t - work->pitch; \
        if (d > 0.0f) { \
            e = work->pitch - t + 1.0f; \
            if (e > d) \
                work->pitch += K * d; \
            else \
                work->pitch -= K * e; \
        } else { \
            d = -d; \
            e = t - work->pitch + 1.0f; \
            if (e > d) \
                work->pitch -= K * d; \
            else \
                work->pitch += K * e; \
        } \
    } \
    work->pitch -= math_floor(work->pitch); \
    work->yaw -= math_floor(work->yaw); \
    work->roll -= math_floor(work->roll); \
    if (work->pitch < 0.0f) \
        work->pitch += 1.0f; \
    if (0.0f > work->yaw) \
        work->yaw += 1.0f; \
    aurora_build_vertices(work->vertices, work->twist_phase, work->depth_offset, work->bend_phase); \
    work->twist_phase += rand_lfsr_unit() * 0.00374165739f; \
    work->depth_offset -= rand_lcg_unit() * 0.00765f * 0.45f + 0.00765f * 0.4f; \
    work->bend_phase += RANDOM(0.00124463835f) + 0.0011063453f; \
    work->bend_phase -= math_floor(work->bend_phase); \
    work->twist_phase -= math_floor(work->twist_phase); \
    if (work->depth_offset < -10.0f) \
        work->depth_offset += 10.0f; \
    work->colour_time += RANDOM(0.0173205081f); \
    aurora_build_colors(work->vertices, work->colours, work->colour_time); \
    work->x_phase -= rand_lfsr_unit() * 0.0031415918f; \
    work->y_phase += RANDOM(0.0027182820f); \
    work->z_phase -= rand_lcg_unit() * 0.0033162279f; \
    work->x_phase -= math_floor(work->x_phase); \
    work->y_phase -= math_floor(work->y_phase); \
    work->z_phase -= math_floor(work->z_phase); \
    task->pos.x = math_sin_turns(work->x_phase) * 12.3f; \
    task->pos.y = math_sin_turns(work->y_phase) * 12.3f; \
    task->pos.z = math_sin_turns(work->z_phase) * 31.41592f;

void stage_soul_aurora_update(void)
{
    Task *task = g_task_current;
    Tunnel *work = (Tunnel *)g_task_current_work;
    float t, u, step, way, step2, way2;

    work->roll -= rand_lcg_unit() * 0.0000765f + 0.0000765f;
    {
        float d, e;
        t = g_camera_state.yaw * 0.75f;
        if (0) t += t; /* SHC regalloc barrier */
        WRAP(t)
        TURN(work->yaw, t, step, way, 0.0100000505f)
        u = g_camera_state.yaw;
        WRAP(u)
        TURN(work->yaw, u, step2, way2, 0.0100000505f)
    }
    if (fabs(step) > fabs(step2)) {
        step = step2;
        way = way2;
    }
    work->yaw += step;
    work->roll += way * 0.0173205081f;
    TAIL(0.0100000505f)
}

void title_aurora_update(void)
{
    Task *task = g_task_current;
    Tunnel *work = (Tunnel *)g_task_current_work;
    float t, u, step, way, step2, way2;
    g_render_state.last_view = g_render_state.view;
    work->roll += rand_lcg_unit() * 0.0007765f + 0.0007765f;
    {
        float d, e;
        t = g_camera_state.yaw;
        if (0) t += t; /* SHC regalloc barrier */
        WRAP(t)
        TURN(work->yaw, t, step, way, 0.23500002f)
        u = g_camera_state.yaw;
        if (0) step += step; /* SHC regalloc barrier */
        WRAP(u)
        TURN(work->yaw, u, step2, way2, 0.23500002f)
    }
    if (fabs(step) > fabs(step2)) {
        if (0) step2 += step2; /* SHC regalloc barrier */
        step = step2;
        way = way2;
    }
    work->yaw += step;
    work->roll += way * 0.0173205081f;
    TAIL(0.23500002f)
}

#define ALIGN(p) (((p) + 31) & ~31)
#define SETUP \
    work->size = -999.0f; \
    work->pitch = 0.0f; \
    work->yaw = 0.0f; \
    work->roll = 0.0f; \
    work->packet = &work->parameter; \
    work->unk_20 = 254; \
    n = work->unk_20 + 4; \
    work->unk_21 = 0; \
    work->unk_22 = 129; \
    work->unk_23 = 1; \
    work->vertices = (Vec4 *)ALIGN(buffer); \
    buffer += n * 16; \
    work->colours = (VertexColour *)ALIGN(buffer); \
    buffer += n * 8; \
    work->uv = (TexCoord *)ALIGN(buffer); \
    buffer += n * 8; \
    work->strips = (unsigned char *)ALIGN(buffer); \
    buffer += 553; \
    buffer = ALIGN(buffer); \
    work->unk_34 = 0.0f; \
    work->unk_38 = 0.0f; \
    work->unk_3C = 0.1f; \
    work->unk_40 = 1.0f; \
    work->unk_44 = 1.0f; \
    work->unk_48 = 1.0f; \
    work->colour_time = RANDOM(100.0f); \
    work->twist_phase = rand_lfsr_unit(); \
    work->depth_offset = rand_lcg_unit(); \
    work->x_phase = rand_lfsr_unit(); \
    work->y_phase = RANDOM(1.0f); \
    work->z_phase = rand_lcg_unit(); \
    work->parameter = 0x8088000E; \
    work->isp = 0x93800000; \
    work->tsp = work->texture->flags | 0x2091A0C0;

int stage_soul_aurora_create(void *owner, int unused, int buffer)
{
    Task *task;
    Tunnel *work;
    int n;

    task = task_create(5, 1, stage_soul_aurora_update, k_task_name_soul_aurora);
    work = (Tunnel *)WORK(task);
    task->pos.x = 0.0f;
    task->pos.y = 0.0f;
    task->pos.z = 0.0f;
    task->pos_w = 1.0f;
    texture_load_pal4(owner, 1, 19, &work->texture, g_work_ram->texture_buffer);
    palette_shift_from_color(304, 16, 0.5f, 15);
    SETUP
    work->tcw = work->texture_word;
    aurora_clear_colors((int *)work->colours);
    aurora_build_uv(work->uv);
    aurora_build_strips(work->strips);
    return buffer;
}

int title_aurora_create(Texture *texture, int buffer, int id)
{
    Task *task;
    Tunnel *work;
    int n;

    task = task_create(5, 1, title_aurora_update, k_task_name_soul_aurora);
    if (task) {
        int *from, *to, *to2, *end;

        work = (Tunnel *)WORK(task);
        task->wait = id;
        task->state = 2;
        task->pos.x = 0.0f;
        task->pos.y = 0.0f;
        task->pos.z = 0.0f;
        task->pos_w = 1.0f;
        work->texture = texture;
        work->texture_word = (texture->address >> 3 & 0x1FFFFF) | texture->format;
        from = g_palette_active;
        to2 = g_palette_active + 1280;
        to = g_palette_active + 256;
        for (end = g_palette_active + 272; to < end;) {
            *to = *to2 = *from++; to++; to2++;
            *to = *to2 = *from++; to++; to2++;
        }
        palette_shift_from_color(256, 16, 0.6f, 15);
        g_palette_dirty_banks |= 256;
        SETUP
        work->tcw = work->texture_word | 0x2000000;
        aurora_clear_colors((int *)work->colours);
        aurora_build_uv(work->uv);
        aurora_build_strips(work->strips);
    }
    return buffer;
}

/* A streak drawn from where it started to where it is. */
typedef struct {
    Vec3 speed;
    int unk_0C;
    Vec4 ends[2];                   /* 0x10 */
    Vec4 screen[2];                 /* 0x30, transformed */
    int color;                      /* 0x50 */
} Streak;

/* Throws up a burst of leaves. */
typedef struct { Texture *texture; int tcw; } Skin;
typedef struct {
    int state;
    int count;
    int unk_08;
    Frame *frames;
    Skin skin;                      /* 0x10 */
} Burst;

extern Task *g_stage_soul_burst_task;
extern char k_task_name_soul_spark[], k_task_name_soul_pixel[], k_task_name_soul_pixel_end[], k_task_name_soul_burst[], k_task_name_soul_leaf[];
extern char g_stage_soul_vertex_colors[], g_stage_soul_points[], g_stage_soul_uvs[], g_stage_soul_strip_indices[];
extern char g_view_matrix[], g_vec4_origin[];
extern int g_match_rule;
typedef struct { char unk_00[23600]; int selected_character, unk_5C34, costume; char unk_5C3C[34524 - 23612]; } Side;
extern Side g_fighters[];
extern void math_mtx_rot_zxy_inverse(Mtx *out, float pitch, float yaw, float roll);
extern void math_load_matrix_and_translate(void *work, void *data);
extern void task_run_all(void);
extern void effect_soul_pixel_update(void);
extern void effect_soul_pixel_end_update(void);
extern void stage_soul_leaf_update(void);
extern void texture_free_stage_pages(void);
extern void wind_init_directional(void);
extern float stage_get_effect_load(void);
extern int task_pool_init(int, int);
extern void *archive_get_entry(void *, int);
extern int texture_create_uv_grid(Frame **, int, int, int, int, int, int, int, int, int, int, int, int);

/* The `if (0)` and `while (0)` lines below emit no code; they only settle register ties. */
void stage_soul_burst_update(void)
{
    Streak *streak;
    Mtx turn;
    int i;
    float phase;
    Leaf *leaf;
    float pitch;
    int state;
    int n;
    Burst *burst;
    float step;
    Frame *frames;
    Task *parent;
    Task *task;
    float count;

    parent = g_task_current;
    burst = (Burst *)g_task_current_work;

    state = burst->state;
    if (state != 0) {
        if (state == 1) {
            frames = burst->frames;
            n = burst->count;
            step = 16.0f / n + 1.0f / n;
            phase = 16.0f * rand_lfsr_unit();
            count = n;
            for (i = 0; i < burst->count; i++) {
                task = task_create(5, 1, effect_soul_spark_update, k_task_name_soul_spark);
                if (task) {
                    leaf = (Leaf *)WORK(task);
                    task->pos.x = parent->pos.x;
                    if (0) step = phase; /* SHC regalloc barrier */
                    task->pos.y = parent->pos.y;
                    task->pos.z = parent->pos.z;
                    task->pos_w = 1.0f;
                    leaf->size = 0.8f;
                    pitch = phase * 0.03125f - 0.25f;
                    leaf->pitch = pitch + rand_lfsr_unit() * 0.01f - 0.005f;
                    leaf->yaw = phase + (rand() & 0x7FFF) * (0.01f / 32767.0f) - 0.005f;
                    leaf->roll = rand_lfsr_unit();
                    phase = phase + step;
                    if (phase > 16.0f) {
                        phase -= 16.0f;
                        phase += 1.0f / n;
                    }
                    math_mtx_rot_zxy_inverse(&turn, leaf->pitch, leaf->yaw, leaf->roll);
                    leaf->speed.x = turn.f[8] * 0.275f;
                    leaf->speed.y = turn.f[9] * 0.275f;
                    leaf->speed.z = turn.f[10] * 0.275f;
                    while (0) { leaf = leaf; }      /* compiled out: raises the register weight of leaf */
                    leaf->packet = &leaf->parameter;
                    leaf->unk_20 = 8;
                    leaf->unk_21 = 2;
                    leaf->unk_22 = 128;
                    leaf->unk_23 = 2;
                    leaf->shape = g_stage_soul_points;
                    leaf->corners = g_stage_soul_vertex_colors;
                    leaf->normals = g_stage_soul_uvs;
                    leaf->uv = g_stage_soul_strip_indices;
                    leaf->unk_3C = 1.0f;
                    leaf->scale_y = 4.0f;
                    leaf->scale_x = 4.0f;
                    leaf->scale_z = 0.05f;
                    leaf->unk_4C = 0;
                    leaf->frames = frames;
                    leaf->time = (rand() & 0x7FFF) * (45.0f / 32767.0f);
                    leaf->parameter = 0x8088000E;
                    leaf->isp = 0xC8000000;
                    leaf->tsp = burst->skin.texture->flags | 0x849180C0;
                    leaf->tcw = burst->skin.tcw;
                }
            }
            if (0) task = task_create(5, 1, 0, 0); /* SHC regalloc barrier */
            for (i = 2 * burst->count; 0 < i; i = i - 1) {
                task = task_create(8, 1, effect_soul_pixel_update, k_task_name_soul_pixel);
                if (task) {
                    streak = (Streak *)WORK(task);
                    task->pos.x = parent->pos.x;
                    task->pos.y = parent->pos.y;
                    task->pos.z = parent->pos.z;
                    task->pos_w = 1.0f;
                    math_mtx_rot_zxy_inverse(&turn, phase * 0.03125f - 0.25f, phase, 0.0f);
                    phase += step;
                    if (phase > 16.0f) {
                        phase -= 16.0f;
                        phase += 1.0f / n;
                    }
                    streak->speed.x = turn.f[8] * 0.175f;
                    streak->speed.y = turn.f[9] * 0.175f;
                    streak->speed.z = turn.f[10] * 0.175f;
                    streak->color = 0xFFE8E8FF;
                }
            }
            task_create(8, 1, effect_soul_pixel_end_update, k_task_name_soul_pixel_end);
        }
        state++;
        burst->state = state;
    }
}

typedef struct { int state; int frames; Task *owner; } Flash;
typedef struct { Task task; int work[3]; } Full;
void stage_soul_burst_trigger(Task *task, int frames)
{
    if (g_stage_soul_burst_task) {
        g_stage_soul_burst_task->pos.x = F32(task, 0x30);
        g_stage_soul_burst_task->pos.y = F32(task, 0x34);
        g_stage_soul_burst_task->pos.z = F32(task, 0x38);
        g_stage_soul_burst_task->pos_w = 1.0f;
        ((Full *)g_stage_soul_burst_task)->work[0] = 1;
        ((Full *)g_stage_soul_burst_task)->work[1] = frames;
        ((Full *)g_stage_soul_burst_task)->work[2] = (int)task;
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

void stage_soul_draw(void)
{
    task_run_all();
}

void *stage_soul_init(int buffer, void *owner)
{
    Task *task, *parent;
    Burst *burst;
    Leaf *leaf;
    Frame *frames;
    Skin skin;
    int count, size, i;
    void *result;
    float scale, t;

    texture_free_stage_pages();
    wind_init_directional();
    buffer = task_pool_init(buffer, 300);
    if ((g_fighters[0].selected_character == 19 && g_fighters[0].costume == 2)
        || (g_fighters[1].selected_character == 19 && g_fighters[1].costume == 2) || g_match_rule == 13) {
        if (g_match_rule == 13)
            count = 200;
        else
            count = 119;
        size = 512;
    } else {
        t = stage_get_effect_load();
        if (0) t += t * t; /* SHC regalloc barrier */
        scale = 1.0f;
        scale -= t * 0.25f;

        count = scale * 100.0f;
        size = scale * 256.0f;
        if (count <= 0)
            count = 1;
        if (size <= 0)
            size = 1;
    }
    parent = task_create(8, 1, stage_soul_burst_update, k_task_name_soul_burst);
    g_stage_soul_burst_task = g_task_current = parent;
    burst = (Burst *)WORK(parent);
    buffer = stage_soul_aurora_create(archive_get_entry(owner, 1), 19, buffer);
    texture_load_pal4(archive_get_entry(owner, 0), 1, 18, &skin, g_work_ram->texture_buffer);
    buffer = texture_create_uv_grid(&frames, buffer, 45, 10, 34, 14, 18, 9, 256, 256, 8, 6, 0);
    burst->frames = frames;
    burst->skin = skin;
    palette_shift_from_color(288, 16, 0.5f, 4);
    result = stage_soul_create_star_layers((void *)buffer, size);
    i = 0;
    if (0) result = 0; /* SHC regalloc barrier */
    for (; i < count; i++) {
        task = task_create(5, 1, stage_soul_leaf_update, k_task_name_soul_leaf);
        if (0) { leaf->pitch = 0.0f; leaf->yaw = 0.0f; } /* SHC regalloc barrier */
        leaf = (Leaf *)WORK(task);
        task->pos.x = RANDOM(35.0f) - 17.5f;
        task->pos.z = rand_lfsr_unit() * 35.0f - 17.5f;
        task->pos.y = rand_lfsr_unit() * 4.8f + 0.1f;
        leaf->size = 0.8f;
        leaf->pitch = 0.0f;
        leaf->yaw = 0.0f;
        leaf->roll = 0.0f;
        leaf->packet = &leaf->parameter;
        leaf->unk_20 = 8;
        leaf->unk_21 = 2;
        leaf->unk_22 = 128;
        leaf->unk_23 = 2;
        leaf->shape = g_stage_soul_points;
        leaf->corners = g_stage_soul_vertex_colors;
        leaf->normals = g_stage_soul_uvs;
        leaf->uv = g_stage_soul_strip_indices;
        leaf->unk_3C = 1.0f;
        leaf->scale_z = 1.0f;
        leaf->scale_y = 1.0f;
        leaf->scale_x = 1.0f;
        leaf->unk_4C = 0;
        leaf->frames = frames;
        leaf->time = RANDOM(45.0f);
        leaf->parameter = 0x8088000E;
        leaf->isp = 0xC8000000;
        leaf->tsp = skin.texture->flags | 0x849180C0;
        leaf->tcw = skin.tcw;
    }
    return result;
}
