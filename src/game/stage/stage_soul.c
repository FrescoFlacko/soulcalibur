/* @unit 8c08b1c0-8c08d0c0  @fill NOP:00 -round=zero -speed */
/* Sets up and runs the Chaos stage: aurora, star layers and bursts of souls. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

/* A soul blown around the stage. */
typedef struct {
    float f[4];
} Frame;
typedef struct {
    int unk_00[3];
    float size; /* 0x0C */
    float pitch, yaw, roll; /* 0x10 */
    void *packet; /* 0x1C */
    unsigned char unk_20, unk_21, unk_22, unk_23;
    void *shape, *corners, *normals, *uv; /* 0x24 */
    float uv_rect;
    int unk_38;
    float unk_3C;
    float scale_x, scale_y, scale_z;
    int unk_4C;
    int parameter, isp, tsp, tcw; /* 0x50 */
    int unk_60[4];
    Frame *frames; /* 0x70 */
    float time;
    int turning;
    float unk_7C, unk_80, unk_84;
    Vec3 speed; /* 0x88 */
} Leaf;
typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct Star Star;

extern Task *g_task_current;
extern void *g_task_current_work;
extern int rand(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern void render_unpack_uv16(Frame *frame, float *out);
extern void task_destroy(Task *task, int mode);
extern Star *starfield_generate_random(Star **pool, int count);
extern void *starfield_create(void *caller, float a, float b, float c, float d, float e, float f,
                              float g, Star *stars, float h, float i);

#define ROLL_STEP 0.141421356f
#define TIME_STEP_RANGE 0.17f
#define TIME_STEP_LEAST 0.6f
#define FRAME_END 32
#define DRAG_RANGE 0.05f
#define DRAG_LEAST 0.95f
#define SCALE_X_STEP_RANGE 0.14414213f
#define SCALE_X_STEP_LEAST 0.01f
#define SCALE_Y_STEP_RANGE 0.14414213f
#define SCALE_Y_STEP_LEAST 0.01f
#define SCALE_X_LIMIT 0.0001f
#define SCALE_Y_LIMIT 0.0001f

void effect_soul_spark_update(void)
{
    Task *task = g_task_current;
    Leaf *work = (Leaf *)g_task_current_work;
    float time, drag;
    int frame;

    work->roll -= ROLL_STEP;
    work->roll -= math_floor(work->roll);
    time = work->time;
    time += RANDOM(TIME_STEP_RANGE) + TIME_STEP_LEAST;
    frame = time;
    if (frame >= FRAME_END) {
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
    drag = rand_lfsr_unit() * DRAG_RANGE + DRAG_LEAST;
    work->speed.x *= drag;
    work->speed.y *= drag;
    work->speed.z *= drag;
    work->scale_x -= RANDOM(SCALE_X_STEP_RANGE) + SCALE_X_STEP_LEAST;
    work->scale_y -= RANDOM(SCALE_Y_STEP_RANGE) + SCALE_Y_STEP_LEAST;
    if (work->scale_z < 2.0f)
        work->scale_z += RANDOM(0.002236068f) + 0.1f;
    else
        work->scale_z += RANDOM(0.022236068f) + 0.025f;
    if (work->scale_x < SCALE_X_LIMIT || work->scale_y < SCALE_Y_LIMIT)
        task_destroy(task, 0);
}

#define STAR_LAYERS 3
#define LIGHT_FALLOFF 1.35f
#define LIGHT_REACH 141.42f
#define VIEW_YAW_SHARE 0.75f
#define AURORA_FOLLOW 0.0100000505f
#define TITLE_AURORA_FOLLOW 0.23500002f
#define BURST_TURNS 16.0f
#define LEAF_PITCH_STEP 0.03125f
#define BURST_FRAMES 45.0f
#define ENBU_LEAVES 200
#define STAGE_LEAVES 119
#define LEAVES_PER_SCALE 100.0f

void *stage_soul_create_star_layers(void *caller, int count)
{
    int i;
    Star *stars;

    for (i = 0; i < STAR_LAYERS; i++) {
        stars = starfield_generate_random((Star **)&caller, -count);
        caller = starfield_create(caller, (float)i * (1.0f / 24.0f), 0.0f, 0.328549117f, 0.9791666f,
                                  ((float)i * 7.0f + 44.0f) * 1.1574074e-05f, 0.0f,
                                  -((float)i * 0.333f), stars, -4000000.0f, -5000000.0f);
    }
    return caller;
}

#define AURORA_RINGS 11
#define AURORA_SPOKES 23
#define RING_WIDTH_STEP 6.33333333f
#define RING_WIDTH 17.2727273f
#define RING_DEPTH 69.5454545f
#define RING_CIRCLE 0.3934463f
#define RING_TURN_A 0.13689918f
#define RING_TURN_B 0.360555128f
#define RING_TURN_C 0.0853973106f
#define DEPTH (-600.0f)
#define OUT_Z (-599.0f)
#define X_SWAY 0.2f
#define HEIGHT_WAVE_RATE 0.1f
#define HEIGHT_SWAY 0.1999f
#define PHASE_STEP_DIVISOR 23.0f
#define ANGLE_STEP_DIVISOR 23.0f

/* The path of a twisting tube, 11 rings of 23 points. */
void aurora_build_vertices(Vec4 *out, float a, float b, float c)
{
    float sine, cosine, depth, height, x, sin_2, cos_2, phase, width, wave, angle, k, c3, c4, c5,
        size, width2;
    int i, j;

    width = 0.0f;
    depth = DEPTH;
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = OUT_Z;
    out->w = 1.0f;
    k = 5.0f;
    out++;
    for (i = 0; i < AURORA_RINGS; i++) {
        width += i * RING_WIDTH_STEP + RING_WIDTH;
        if (k > 0.0f)
            depth += k * 3.825f + RING_DEPTH;
        else
            depth += RING_DEPTH - k * 10.0f;
        k -= 1.0f;
        phase = 0.0f;
        x = width * (math_sin_turns(a) * X_SWAY + 1.0f);
        angle = b;
        fsca((int)(c * SC_ANGLE_UNITS_MAX), &sine, &cosine);
        sine *= x * RING_CIRCLE;
        cosine *= x * RING_CIRCLE;
        height = x * (math_sin_turns(angle * HEIGHT_WAVE_RATE) * HEIGHT_SWAY + 1.0f);
        wave = 765.0f / (29.5f - k * 4.12310563f);
        for (j = 0; j < AURORA_SPOKES; j++) {
            fsca((int)(phase * SC_ANGLE_UNITS_MAX), &sin_2, &cos_2);
            out->x = sine + sin_2 * x;
            out->y = cosine + cos_2 * height;
            out->z = depth + math_sin_turns(angle) * wave;
            out->w = 1.0f;
            phase += 1.0f / PHASE_STEP_DIVISOR;
            out++;
            angle += 2.0f / ANGLE_STEP_DIVISOR;
        }
        a += RING_TURN_A;
        b -= RING_TURN_B;
        c -= RING_TURN_C;
    }
}

void aurora_clear_colors(int *out)
{
    int i, j;

    for (i = 0; i < AURORA_RINGS; i++) {
        for (j = 0; j < AURORA_SPOKES; j++) {
            out[0] = 0;
            out[1] = 0;
            out += 2;
        }
    }
}

#define fabs(x) _builtin_fabsf(x)
#define sqrt(x) _builtin_sqrtf(x)

/* A disc of 11 rings of 23 vertices around a centre vertex. */
#define RINGS 11
#define NOISE(x) ((x)*0x2C0B0)
#define SPOKES 23

typedef struct {
    float u, v;
} TexCoord;
typedef union {
    unsigned int value;
    struct {
        unsigned char blue, green, red, alpha;
    } part;
} Colour;
typedef struct {
    Colour base, offset;
} VertexColour;


#define PHASE_SCALE 100.0f
#define FLICKER_SWAY 0.1f
#define RED_SCALE 31.0f
#define FLICKER_GREEN_SCALE 51.0f
#define BLUE_SCALE 79.0f
#define SEED_MULT 43
#define LIGHT_KEEP 0.37f
#define LIGHT_MOST 1.2f
#define GLOW_KEEP 0.6f
#define GLOW_LIMIT 0.05f
#define POINT_RED_LIMIT 255.0f
#define POINT_GREEN_LIMIT 255.0f
#define POINT_BLUE_LIMIT 255.0f

/* Colours the points of the aurora for one moment. Every point changes from one pseudo-random colour to the next,
 * gets darker towards the rim, and is lit near the centre with a flicker; the light has eight rays of three
 * strengths. */
void aurora_build_colors(Vec4 *vertex, VertexColour *out, float time)
{
    float light_cubed;
    Vec4 *centre = vertex;
    float flicker_green;
    Colour next;
    float phase, flicker, red, green, blue;
    float unused_v0, unused_v1, glow, unused_v3;
    float fraction, rest;
    float point_red, point_green, point_blue, light, away_x, away_y, away_z, distance;
    int seed, next_seed, i, j, value, unused_u;

    phase = time * PHASE_SCALE;
    phase -= math_floor(phase);
    flicker = math_sin_turns(phase) * FLICKER_SWAY + 1.0f;
    out->base.value = 0xFFC9E0F8;
    vertex++;
    seed = time;
    red = flicker * RED_SCALE;
    flicker_green = flicker * FLICKER_GREEN_SCALE;
    green = flicker_green;
    blue = flicker * BLUE_SCALE;
    out->offset.value = 0x43637F;
    out++;
    seed *= SEED_MULT;
    next_seed = seed + 43;
    fraction = time - math_floor(time);
    rest = 1.0f - fraction;
    for (i = 0; i < RINGS; i++) {
        for (j = 0; j < SPOKES; j++) {
            value = seed;
            out->base.value = value * 0x2C0B0;
            next.value = next_seed * 0x2C0B0;
            point_red = out->base.part.red * rest + next.part.red * fraction;
            point_green = out->base.part.green * rest + next.part.green * fraction;
            point_blue = out->base.part.blue * rest + next.part.blue * fraction;
            light = -(vertex->z * 0.00219298224f);
            if (light > 1.0f)
                light = 1.0f;
            else if (i == 10)
                light = 0.0f;
            else if (i == 9)
                light *= 0.5f;
            light = 1.0f - light;
            light = 1.0f - light * light * LIGHT_FALLOFF;
            if (light < 0.0f)
                light = 0.0f;
            light *= LIGHT_KEEP;
            point_red *= light;
            point_green *= light;
            point_blue *= light;
            away_x = fabs(vertex->x - centre->x);
            away_y = fabs(vertex->y - centre->y);
            away_z = vertex->z - centre->z;
            distance = sqrt(away_x * away_x * away_x + away_y * away_y * away_y + away_z * away_z);
            light = LIGHT_REACH / distance;
            if (light > LIGHT_MOST)
                light = LIGHT_MOST;
            light_cubed = light * light * light;
            glow = light_cubed;
            switch (j & 7) {
            case 1:
            case 5:
                glow *= 2.0f;
                break;
            case 0:
            case 3:
            case 7:
                glow *= GLOW_KEEP;
                break;
            case 2:
            case 4:
                break;
            }
            glow *= (255.0f - point_blue) * 0.001953125f + 0.8f;

            if (glow < GLOW_LIMIT)
                glow = 0.0f;
            point_red += red * glow;
            point_green += green * glow;
            point_blue += blue * glow;
            out->offset.value = 0;
            if (point_red > POINT_RED_LIMIT) {
                point_red = 255.0f;
                out->offset.part.red = 0;
            }
            if (point_green > POINT_GREEN_LIMIT) {
                point_green = 255.0f;
                out->offset.part.green = 0;
            }
            if (point_blue > POINT_BLUE_LIMIT) {
                point_blue = 255.0f;
                out->offset.part.blue = 0;
            }
            out->base.part.red = point_red;
            out->base.part.green = point_green;
            out->base.part.blue = point_blue;
            vertex++;
            seed++;
            out++;
            next_seed++;
            if (i < 0)
                j = SPOKES;
        }
    }
    while (0) {
        if (blue > 0.0f)
            break;
    } /* SHC regalloc barrier */
    out->base.value = 0;
    out->offset.value = 0;
}

#define RADIUS_SCALE (0.5f / 11.0f)
#define ANGLE_STEP 0.043478258f

void aurora_build_uv(TexCoord *out)
{
    float sine, cosine, radius, angle;
    int i, j;

    out->u = 0.5f;
    out->v = 0.5f;
    out++;
    for (i = 1; i <= AURORA_RINGS; i++) {
        radius = (float)i * (RADIUS_SCALE);
        angle = 0.0f - (float)i * (0.5f / 22.0f);
        for (j = 0; j < SPOKES; j++) {
            fsca((int)(angle * SC_ANGLE_UNITS_MAX), &sine, &cosine);
            out->u = radius * sine + 0.5f;
            out->v = radius * cosine + 0.5f;
            out++;
            angle += ANGLE_STEP;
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
typedef struct {
    char unk_00[8];
    int format;
    char unk_0C[0x1C - 0x0C];
    unsigned int address;
    char unk_20[0x30 - 0x20];
    int flags;
} Texture;
typedef struct {
    int unk_00[3];
    float size; /* 0x0C */
    float pitch, yaw, roll; /* 0x10 */
    void *packet; /* 0x1C */
    unsigned char unk_20, unk_21, unk_22, unk_23;
    Vec4 *vertices; /* 0x24 */
    VertexColour *colours;
    TexCoord *uv;
    unsigned char *strips; /* 0x30 */
    float unk_34, unk_38, unk_3C;
    float unk_40, unk_44, unk_48;
    int unk_4C;
    int parameter, isp, tsp, tcw; /* 0x50 */
    int unk_60[4];
    Texture *texture; /* 0x70 */
    int texture_word;
    float colour_time, twist_phase, depth_offset, bend_phase, x_phase, y_phase, z_phase;
} Tunnel;
typedef struct {
    char unk_00[104];
    float pitch;
    char unk_6C[124 - 108];
    float yaw;
} Clock;
typedef struct {
    char unk_00[84];
    Mtx view;
    Mtx last_view;
} Camera;

extern Clock g_camera_state;
extern Camera g_render_state;
extern char k_task_name_soul_aurora[];
typedef struct {
    char unk_00[0x17AFE0];
    char texture_buffer[32];
} Textures;
extern Textures *g_work_ram;
extern int g_palette_active[];
extern int g_palette_dirty_banks;
extern float rand_lcg_unit(void);
extern Task *task_create(int, int, void (*)(void), void *);
extern void texture_load_pal4(void *, int, int, void *, void *);
extern void palette_shift_from_color(int y, int height, float shade, int mode);

#define WORK(task) ((void *)((char *)(task) + 64))

#define WRAP(t)         \
    t -= math_floor(t); \
    if (t < 0.0f)       \
        t = 1.0f - t;
/* The shorter way round the circle from `from` to `to`. */
#define TURN(from, to, step, way, K) \
    d = to - from;                   \
    if (d > 0.0f) {                  \
        e = from - to + 1.0f;        \
        if (e > d) {                 \
            step = K * d;            \
            way = d;                 \
        } else {                     \
            step = -(K * e);         \
            way = -e;                \
        }                            \
    } else {                         \
        d = -d;                      \
        e = to - from + 1.0f;        \
        if (e > d) {                 \
            step = -(K * d);         \
            way = -d;                \
        } else {                     \
            step = K * e;            \
            way = e;                 \
        }                            \
    }

/* What both tasks share once yaw has been turned. */
#define TAIL(K)                                                                  \
    {                                                                            \
        float d, e;                                                              \
        t = g_camera_state.pitch * 0.3f;                                         \
        WRAP(t)                                                                  \
        d = t - work->pitch;                                                     \
        if (d > 0.0f) {                                                          \
            e = work->pitch - t + 1.0f;                                          \
            if (e > d)                                                           \
                work->pitch += K * d;                                            \
            else                                                                 \
                work->pitch -= K * e;                                            \
        } else {                                                                 \
            d = -d;                                                              \
            e = t - work->pitch + 1.0f;                                          \
            if (e > d)                                                           \
                work->pitch -= K * d;                                            \
            else                                                                 \
                work->pitch += K * e;                                            \
        }                                                                        \
    }                                                                            \
    work->pitch -= math_floor(work->pitch);                                      \
    work->yaw -= math_floor(work->yaw);                                          \
    work->roll -= math_floor(work->roll);                                        \
    if (work->pitch < 0.0f)                                                      \
        work->pitch += 1.0f;                                                     \
    if (0.0f > work->yaw)                                                        \
        work->yaw += 1.0f;                                                       \
    aurora_build_vertices(work->vertices, work->twist_phase, work->depth_offset, \
                          work->bend_phase);                                     \
    work->twist_phase += rand_lfsr_unit() * 0.00374165739f;                      \
    work->depth_offset -= rand_lcg_unit() * 0.00765f * 0.45f + 0.00765f * 0.4f;  \
    work->bend_phase += RANDOM(0.00124463835f) + 0.0011063453f;                  \
    work->bend_phase -= math_floor(work->bend_phase);                            \
    work->twist_phase -= math_floor(work->twist_phase);                          \
    if (work->depth_offset < -10.0f)                                             \
        work->depth_offset += 10.0f;                                             \
    work->colour_time += RANDOM(0.0173205081f);                                  \
    aurora_build_colors(work->vertices, work->colours, work->colour_time);       \
    work->x_phase -= rand_lfsr_unit() * 0.0031415918f;                           \
    work->y_phase += RANDOM(0.0027182820f);                                      \
    work->z_phase -= rand_lcg_unit() * 0.0033162279f;                            \
    work->x_phase -= math_floor(work->x_phase);                                  \
    work->y_phase -= math_floor(work->y_phase);                                  \
    work->z_phase -= math_floor(work->z_phase);                                  \
    task->pos.x = math_sin_turns(work->x_phase) * 12.3f;                         \
    task->pos.y = math_sin_turns(work->y_phase) * 12.3f;                         \
    task->pos.z = math_sin_turns(work->z_phase) * 31.41592f;

#define SOUL_AURORA_ROLL_STEP_RANGE 0.0000765f
#define SOUL_AURORA_ROLL_STEP_LEAST 0.0000765f
#define ROLL_STEP_SCALE 0.0173205081f

void stage_soul_aurora_update(void)
{
    Task *task = g_task_current;
    Tunnel *work = (Tunnel *)g_task_current_work;
    float t, u, step, way, step2, way2;

    work->roll -= rand_lcg_unit() * SOUL_AURORA_ROLL_STEP_RANGE + SOUL_AURORA_ROLL_STEP_LEAST;
    {
        float d, e;
        t = g_camera_state.yaw * VIEW_YAW_SHARE;
        if (0)
            t += t; /* SHC regalloc barrier */
        WRAP(t)
        TURN(work->yaw, t, step, way, AURORA_FOLLOW)
        u = g_camera_state.yaw;
        WRAP(u)
        TURN(work->yaw, u, step2, way2, AURORA_FOLLOW)
    }
    if (fabs(step) > fabs(step2)) {
        step = step2;
        way = way2;
    }
    work->yaw += step;
    work->roll += way * ROLL_STEP_SCALE;
    TAIL(AURORA_FOLLOW)
}

#define TITLE_AURORA_ROLL_STEP_RANGE 0.0007765f
#define TITLE_AURORA_ROLL_STEP_LEAST 0.0007765f

void title_aurora_update(void)
{
    Task *task = g_task_current;
    Tunnel *work = (Tunnel *)g_task_current_work;
    float t, u, step, way, step2, way2;
    g_render_state.last_view = g_render_state.view;
    work->roll += rand_lcg_unit() * TITLE_AURORA_ROLL_STEP_RANGE + TITLE_AURORA_ROLL_STEP_LEAST;
    {
        float d, e;
        t = g_camera_state.yaw;
        if (0)
            t += t; /* SHC regalloc barrier */
        WRAP(t)
        TURN(work->yaw, t, step, way, TITLE_AURORA_FOLLOW)
        u = g_camera_state.yaw;
        if (0)
            step += step; /* SHC regalloc barrier */
        WRAP(u)
        TURN(work->yaw, u, step2, way2, TITLE_AURORA_FOLLOW)
    }
    if (fabs(step) > fabs(step2)) {
        if (0)
            step2 += step2; /* SHC regalloc barrier */
        step = step2;
        way = way2;
    }
    work->yaw += step;
    work->roll += way * ROLL_STEP_SCALE;
    TAIL(TITLE_AURORA_FOLLOW)
}

#define ALIGN(p) (((p) + 31) & ~31)
#define SETUP                                      \
    work->size = -999.0f;                          \
    work->pitch = 0.0f;                            \
    work->yaw = 0.0f;                              \
    work->roll = 0.0f;                             \
    work->packet = &work->parameter;               \
    work->unk_20 = 254;                            \
    n = work->unk_20 + 4;                          \
    work->unk_21 = 0;                              \
    work->unk_22 = 129;                            \
    work->unk_23 = 1;                              \
    work->vertices = (Vec4 *)ALIGN(buffer);        \
    buffer += n * 16;                              \
    work->colours = (VertexColour *)ALIGN(buffer); \
    buffer += n * 8;                               \
    work->uv = (TexCoord *)ALIGN(buffer);          \
    buffer += n * 8;                               \
    work->strips = (unsigned char *)ALIGN(buffer); \
    buffer += 553;                                 \
    buffer = ALIGN(buffer);                        \
    work->unk_34 = 0.0f;                           \
    work->unk_38 = 0.0f;                           \
    work->unk_3C = 0.1f;                           \
    work->unk_40 = 1.0f;                           \
    work->unk_44 = 1.0f;                           \
    work->unk_48 = 1.0f;                           \
    work->colour_time = RANDOM(100.0f);            \
    work->twist_phase = rand_lfsr_unit();          \
    work->depth_offset = rand_lcg_unit();          \
    work->x_phase = rand_lfsr_unit();              \
    work->y_phase = RANDOM(1.0f);                  \
    work->z_phase = rand_lcg_unit();               \
    work->parameter = 0x8088000E;                  \
    work->isp = 0x93800000;                        \
    work->tsp = work->texture->flags | 0x2091A0C0;

#define TEXTURE_BANK 19
#define SOUL_AURORA_PALETTE_START 304
#define PALETTE_COLORS 16
#define SOUL_AURORA_PALETTE_SHIFT_COLOR 15

int stage_soul_aurora_create(void *owner, int unused, int buffer)
{
    Task *task;
    Tunnel *work;
    int n;

    task = task_create(SC_TASK_KIND_MESH, 1, stage_soul_aurora_update, k_task_name_soul_aurora);
    work = (Tunnel *)WORK(task);
    task->pos.x = 0.0f;
    task->pos.y = 0.0f;
    task->pos.z = 0.0f;
    task->pos_w = 1.0f;
    texture_load_pal4(owner, 1, TEXTURE_BANK, &work->texture, g_work_ram->texture_buffer);
    palette_shift_from_color(SOUL_AURORA_PALETTE_START, PALETTE_COLORS, 0.5f,
                             SOUL_AURORA_PALETTE_SHIFT_COLOR);
    SETUP
    work->tcw = work->texture_word;
    aurora_clear_colors((int *)work->colours);
    aurora_build_uv(work->uv);
    aurora_build_strips(work->strips);
    return buffer;
}

#define TITLE_AURORA_PALETTE_START 256
#define PALETTE_SHIFT_LEVEL 0.6f
#define TITLE_AURORA_PALETTE_SHIFT_COLOR 15
#define PVR_TEXTURE_WORD 0x2000000

int title_aurora_create(Texture *texture, int buffer, int id)
{
    Task *task;
    Tunnel *work;
    int n;

    task = task_create(SC_TASK_KIND_MESH, 1, title_aurora_update, k_task_name_soul_aurora);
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
        work->texture_word = (texture->address >> 3 & SC_PVR_TEXTURE_ADDRESS) | texture->format;
        from = g_palette_active;
        to2 = g_palette_active + 1280;
        to = g_palette_active + 256;
        for (end = g_palette_active + 272; to < end;) {
            *to = *to2 = *from++;
            to++;
            to2++;
            *to = *to2 = *from++;
            to++;
            to2++;
        }
        palette_shift_from_color(TITLE_AURORA_PALETTE_START, PALETTE_COLORS, PALETTE_SHIFT_LEVEL,
                                 TITLE_AURORA_PALETTE_SHIFT_COLOR);
        g_palette_dirty_banks |= 256;
        SETUP
        work->tcw = work->texture_word | PVR_TEXTURE_WORD;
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
    Vec4 ends[2]; /* 0x10 */
    Vec4 screen[2]; /* 0x30, transformed */
    int color; /* 0x50 */
} Streak;

/* Throws up a burst of souls. */
typedef struct {
    Texture *texture;
    int tcw;
} Skin;
typedef struct {
    int state;
    int count;
    int unk_08;
    Frame *frames;
    Skin skin; /* 0x10 */
} Burst;

extern Task *g_stage_soul_burst_task;
extern char k_task_name_soul_spark[], k_task_name_soul_pixel[], k_task_name_soul_pixel_end[],
    k_task_name_soul_burst[], k_task_name_soul_leaf[];
extern char g_stage_soul_vertex_colors[], g_stage_soul_points[], g_stage_soul_uvs[],
    g_stage_soul_strip_indices[];
extern char g_view_matrix[], g_vec4_origin[];
extern int g_match_rule;
typedef struct {
    char unk_00[23600];
    int character, unk_5C34, costume;
    char unk_5C3C[34524 - 23612];
} Side;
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
extern int texture_create_uv_grid(Frame **, int, int, int, int, int, int, int, int, int, int, int,
                                  int);

#define YAW_RANGE (0.01f / 32767.0f)
#define SOUL_BURST_SIZE 0.8f
#define PITCH_RANGE 0.01f
#define LEAF_PITCH_OFFSET 0.005f
#define YAW_OFFSET 0.005f
#define PHASE_LIMIT 16.0f
#define PHASE_WRAP 16.0f
#define LEAF_SPEED_X_SCALE 0.275f
#define LEAF_SPEED_Y_SCALE 0.275f
#define LEAF_SPEED_Z_SCALE 0.275f
#define SCALE_Y 4.0f
#define SCALE_X 4.0f
#define SCALE_Z 0.05f
#define STREAK_SPEED_X_SCALE 0.175f
#define STREAK_SPEED_Y_SCALE 0.175f
#define STREAK_SPEED_Z_SCALE 0.175f
#define COLOR 0xFFE8E8FF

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
            step = BURST_TURNS / n + 1.0f / n;
            phase = BURST_TURNS * rand_lfsr_unit();
            count = n;
            for (i = 0; i < burst->count; i++) {
                task = task_create(SC_TASK_KIND_MESH, 1, effect_soul_spark_update,
                                   k_task_name_soul_spark);
                if (task) {
                    leaf = (Leaf *)WORK(task);
                    task->pos.x = parent->pos.x;
                    if (0)
                        step = phase; /* SHC regalloc barrier */
                    task->pos.y = parent->pos.y;
                    task->pos.z = parent->pos.z;
                    task->pos_w = 1.0f;
                    leaf->size = SOUL_BURST_SIZE;
                    pitch = phase * LEAF_PITCH_STEP - SC_QUARTER_TURN;
                    leaf->pitch = pitch + rand_lfsr_unit() * PITCH_RANGE - LEAF_PITCH_OFFSET;
                    leaf->yaw = phase + (rand() & SC_RAND_MAX) * (YAW_RANGE)-YAW_OFFSET;
                    leaf->roll = rand_lfsr_unit();
                    phase = phase + step;
                    if (phase > PHASE_LIMIT) {
                        phase -= PHASE_WRAP;
                        phase += 1.0f / n;
                    }
                    math_mtx_rot_zxy_inverse(&turn, leaf->pitch, leaf->yaw, leaf->roll);
                    leaf->speed.x = turn.f[8] * LEAF_SPEED_X_SCALE;
                    leaf->speed.y = turn.f[9] * LEAF_SPEED_Y_SCALE;
                    leaf->speed.z = turn.f[10] * LEAF_SPEED_Z_SCALE;
                    while (0) {
                        leaf = leaf;
                    } /* compiled out: raises the register weight of leaf */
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
                    leaf->scale_y = SCALE_Y;
                    leaf->scale_x = SCALE_X;
                    leaf->scale_z = SCALE_Z;
                    leaf->unk_4C = 0;
                    leaf->frames = frames;
                    leaf->time = (rand() & SC_RAND_MAX) * (BURST_FRAMES / SC_RAND_MAX_F);
                    leaf->parameter = SC_PVR_TA_POLYGON_GOURAUD;
                    leaf->isp = SC_PVR_ISP_NEAREST;
                    leaf->tsp = burst->skin.texture->flags | SC_PVR_TSP_ADD_UNSMOOTHED;
                    leaf->tcw = burst->skin.tcw;
                }
            }
            if (0)
                task = task_create(SC_TASK_KIND_MESH, 1, 0, 0); /* SHC regalloc barrier */
            for (i = 2 * burst->count; 0 < i; i = i - 1) {
                task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, effect_soul_pixel_update,
                                   k_task_name_soul_pixel);
                if (task) {
                    streak = (Streak *)WORK(task);
                    task->pos.x = parent->pos.x;
                    task->pos.y = parent->pos.y;
                    task->pos.z = parent->pos.z;
                    task->pos_w = 1.0f;
                    math_mtx_rot_zxy_inverse(&turn, phase * LEAF_PITCH_STEP - 0.25f, phase, 0.0f);
                    phase += step;
                    if (phase > PHASE_LIMIT) {
                        phase -= PHASE_WRAP;
                        phase += 1.0f / n;
                    }
                    streak->speed.x = turn.f[8] * STREAK_SPEED_X_SCALE;
                    streak->speed.y = turn.f[9] * STREAK_SPEED_Y_SCALE;
                    streak->speed.z = turn.f[10] * STREAK_SPEED_Z_SCALE;
                    streak->color = COLOR;
                }
            }
            task_create(SC_TASK_KIND_SELF_DRAWN, 1, effect_soul_pixel_end_update,
                        k_task_name_soul_pixel_end);
        }
        state++;
        burst->state = state;
    }
}

typedef struct {
    int state;
    int frames;
    Task *owner;
} Flash;
typedef struct {
    Task task;
    int work[3];
} Full;
void stage_soul_burst_trigger(Task *task, int count)
{
    if (g_stage_soul_burst_task) {
        g_stage_soul_burst_task->pos.x = F32(task, 0x30);
        g_stage_soul_burst_task->pos.y = F32(task, 0x34);
        g_stage_soul_burst_task->pos.z = F32(task, 0x38);
        g_stage_soul_burst_task->pos_w = 1.0f;
        ((Full *)g_stage_soul_burst_task)->work[0] = 1;
        ((Full *)g_stage_soul_burst_task)->work[1] = count;
        ((Full *)g_stage_soul_burst_task)->work[2] = (int)task;
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

void stage_soul_draw(void)
{
    task_run_all();
}

#define TASK_POOL_SIZE 300
#define SOUL_SIZE 512
#define SCALE_STEP_SCALE 0.25f
#define SIZE_SCALE 256.0f
#define SKIN_BANK 18
#define FRAMES_COUNT 45
#define FRAMES_CELL_WIDTH 10
#define FRAMES_CELL_HEIGHT 34
#define FRAMES_RIGHT 14
#define FRAMES_DOWN 18
#define FRAMES_COLUMNS 9
#define FRAMES_SHEET_WIDTH 256
#define FRAMES_SHEET_HEIGHT 256
#define SOUL_PALETTE_START 288
#define SOUL_PALETTE_SHIFT_COLOR 4
#define POS_X_RANGE 35.0f
#define POS_X_OFFSET 17.5f
#define POS_Z_RANGE 35.0f
#define POS_Z_OFFSET 17.5f
#define POS_Y_RANGE 4.8f
#define POS_Y_LEAST 0.1f
#define LEAF_SIZE 0.8f
#define SOUL_TIME_RANGE 45.0f

/* Sets up the Chaos stage: the aurora, the layers of stars and the souls that drift through the air. When either fighter is
 * Inferno in costume 2 (or in character profiles), a fixed number of souls is used; otherwise the load of the fighters' effects
 * decides. Returns the memory that is still free. */
void *stage_soul_init(int buffer, void *owner)
{
    Task *task, *parent;
    Burst *burst;
    Leaf *leaf;
    Frame *frames;
    Skin skin;
    int count, size, i;
    void *result;
    float scale, load;

    texture_free_stage_pages();
    wind_init_directional();
    buffer = task_pool_init(buffer, TASK_POOL_SIZE);
    if ((g_fighters[0].character == SC_CHAR_INFERNO && g_fighters[0].costume == 2) ||
        (g_fighters[1].character == SC_CHAR_INFERNO && g_fighters[1].costume == 2) ||
        g_match_rule == SC_RULE_CHARACTER_PROFILES) {
        if (g_match_rule == SC_RULE_CHARACTER_PROFILES)
            count = ENBU_LEAVES;
        else
            count = STAGE_LEAVES;
        size = SOUL_SIZE;
    } else {
        load = stage_get_effect_load();
        if (0)
            load += load * load; /* SHC regalloc barrier */
        scale = 1.0f;
        scale -= load * SCALE_STEP_SCALE;

        count = scale * LEAVES_PER_SCALE;
        size = scale * SIZE_SCALE;
        if (count <= 0)
            count = 1;
        if (size <= 0)
            size = 1;
    }
    parent =
        task_create(SC_TASK_KIND_SELF_DRAWN, 1, stage_soul_burst_update, k_task_name_soul_burst);
    g_stage_soul_burst_task = g_task_current = parent;
    burst = (Burst *)WORK(parent);
    buffer = stage_soul_aurora_create(archive_get_entry(owner, 1), 19, buffer);
    texture_load_pal4(archive_get_entry(owner, 0), 1, SKIN_BANK, &skin, g_work_ram->texture_buffer);
    buffer = texture_create_uv_grid(&frames, buffer, FRAMES_COUNT, FRAMES_CELL_WIDTH,
                                    FRAMES_CELL_HEIGHT, FRAMES_RIGHT, FRAMES_DOWN, FRAMES_COLUMNS,
                                    FRAMES_SHEET_WIDTH, FRAMES_SHEET_HEIGHT, 8, 6, 0);
    burst->frames = frames;
    burst->skin = skin;
    palette_shift_from_color(SOUL_PALETTE_START, PALETTE_COLORS, 0.5f, SOUL_PALETTE_SHIFT_COLOR);
    result = stage_soul_create_star_layers((void *)buffer, size);
    i = 0;
    if (0)
        result = 0; /* SHC regalloc barrier */
    for (; i < count; i++) {
        task = task_create(SC_TASK_KIND_MESH, 1, stage_soul_leaf_update, k_task_name_soul_leaf);
        if (0) {
            leaf->pitch = 0.0f;
            leaf->yaw = 0.0f;
        } /* SHC regalloc barrier */
        leaf = (Leaf *)WORK(task);
        task->pos.x = RANDOM(POS_X_RANGE) - POS_X_OFFSET;
        task->pos.z = rand_lfsr_unit() * POS_Z_RANGE - POS_Z_OFFSET;
        task->pos.y = rand_lfsr_unit() * POS_Y_RANGE + POS_Y_LEAST;
        leaf->size = LEAF_SIZE;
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
        leaf->time = RANDOM(SOUL_TIME_RANGE);
        leaf->parameter = SC_PVR_TA_POLYGON_GOURAUD;
        leaf->isp = SC_PVR_ISP_NEAREST;
        leaf->tsp = skin.texture->flags | SC_PVR_TSP_ADD_UNSMOOTHED;
        leaf->tcw = skin.tcw;
    }
    return result;
}
