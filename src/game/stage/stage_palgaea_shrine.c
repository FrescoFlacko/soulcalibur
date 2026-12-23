/* @unit 8c075b40-8c077120 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, sway_angle_a, sway_angle_b;
} Task;
typedef struct { int unk_00[12]; int format; } FormatTexture;
typedef struct { char unk_00[0x17afe0]; char table[4]; } Game;
extern Game *g_work_ram;
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern int archive_get_entry(int file, int index);

extern int texture_create_uv_grid(void *points, int base, int count, int a, int b, int c, int d, int e, int w, int h,
                        int x, int y, int both);
extern float rand_lfsr_unit(void);
extern int rand(void);
typedef struct {
    int unk_00[3];
    float height;                       /* 0x0C */
    int unk_10[3];
    int *draw;                          /* 0x1C */
    char count, ta_list, color_mode, strip_flags; /* 0x20 */
    Vec4 *points;                       /* 0x24 */
    void *order, *shades, *coords;      /* 0x28 */
    int unk_34[2];
    float depth_scale;
    Vec3 scale;                         /* 0x40 */
    int unk_4C;
    int ta0, ta1, ta2, ta3;             /* 0x50 */
    int unk_60[4];
    void *frames;                       /* 0x70 */
    float phase, rate, a, b;
    int flicker;                        /* 0x84 */
    float time;
} Glow;
typedef struct { short v[44]; } PaletteHalf;
typedef struct { short head[11]; PaletteHalf half[2]; } Pose;
typedef struct { char unk_000[0x1ac]; int stage, unk_1B0, variant, unk_1B8[2]; Pose *pose; PaletteHalf half[2]; } Match;
extern Match g_match;
extern void *g_task_current_work;
typedef struct { float high, low; } Dim;
typedef struct { FormatTexture *image; int second; } Skin;
extern void texture_load_pal4(int file, int first, int kind, Skin *image, char *table);
extern Vec4 *g_stage_position_list;
extern float g_stage_effect_depth;
extern int g_palette_dirty_banks;
extern char k_task_name_lava_fall[], g_lava_fall_vertex_colors[], g_lava_fall_strip_rear[], g_lava_fall_uvs_rear[], g_lava_fall_strip_front[], g_lava_fall_uvs_front[];
extern void lava_fall_update(void);
extern float math_sin_turns(float), math_floor(float);
extern void palette_shift_from_color(int y, int height, float shade, int mode);

/* Sets up the two sheets of light; returns the end of the memory used. */
int lava_fall_create(int base, int file)
{
    Skin image;
    void *frames;
    int i, j, end;
    int first;
    Skin *images;

    images = &image;
    first = g_match.variant + (g_match.unk_1B0 > 10);

    texture_load_pal4(archive_get_entry(file, 3), first, 18, images, g_work_ram->table);
    end = texture_create_uv_grid(&frames, base, 16, 32, 64, 0, 0, 4, 128, 256, 0, 0, 0);
    for (i = 0; i < 2; i++) {
        Task *t = task_create(5, 1, lava_fall_update, k_task_name_lava_fall);
        Glow *g = (Glow *)(t + 1);
        Vec4 *p, *points;
        g->height = 0.6f;
        p = g_stage_position_list + i * 14;
        points = p;
        t->x = (points[0].x + points[1].x) * 0.5f;
        t->y = (points[0].y + points[1].y) * 0.5f;
        t->z = (points[0].z + points[1].z) * 0.5f;
        t->w = 1.0f;
        for (j = 14; j > 0; j--) {
            p->x -= t->x;
            p->y -= t->y;
            p->z -= t->z;
            p->w = 1.0f;
            p++;
        }
        g->draw = &g->ta0;
        g->ta0 = 0x8088000e;
        g->ta1 = 0xcb800000;
        g->ta2 = images->image->format | 0x8451a0c0;
        g->ta3 = images->second;
        g->count = 14;
        g->ta_list = 2;
        g->color_mode = 1;
        g->strip_flags = 2;
        g->points = points;
        g->order = g_lava_fall_vertex_colors;
        g->frames = frames;
        if (!first) {
            g->shades = g_lava_fall_uvs_rear;
            g->coords = g_lava_fall_strip_rear;
            g->scale.y = 0.75f;
            g->rate = 0.5f;
        } else {
            g->shades = g_lava_fall_uvs_front;
            g->coords = g_lava_fall_strip_front;
            g->scale.y = 1.0f;
            g->rate = 0.433f;
            g->flicker = 1;
            g->time = (rand() & 0x7fff) * 0.00003051851f;
        }
        g->depth_scale = g_stage_effect_depth;
        g->scale.z = 1.0f;
        g->scale.x = 1.0f;
        g->scale.y = !first ? 0.75f : 1.0f;
        g->phase = (rand() & 0x7fff) * 0.0004882962f;
        g->a = rand_lfsr_unit();
        g->b = (rand() & 0x7fff) * 0.00003051851f;
    }
    return end;
}

/* Darkens the strip at the bottom in two slow waves. */
void gas_palette_blink(void)
{
    Dim *dim = g_task_current_work;
    float a, shade;
    int height, cut;
    a = dim->high;
    a += (rand() & 0x7fff) * 7.0192562e-7f + 0.0f;
    a -= math_floor(a);
    dim->high = a;
    shade = math_sin_turns(a) + 1.0f;
    shade *= -0.15f;
    shade += 0.13f;
    a = dim->low;
    a -= rand_lfsr_unit() * 0.01f;
    a -= math_floor(a);
    dim->low = a;
    cut = (math_sin_turns(a) + 1.0f) * 1.05f;
    height = 6;
    height -= cut;
    palette_shift_from_color(384, height, shade, 8);
    g_palette_dirty_banks |= 0x1000;
}

typedef struct { int ta0, ta1, ta2, ta3, color, unk_14; } Packet;
typedef struct {
    int unk_00[2];
    float life;                         /* 0x08 */
    int unk_0C[5];
    float width, height, sx, sy, sz;    /* 0x20 */
    unsigned char mode, reload_view, on_ground, turn;   /* 0x34 */
    short wide_uvs, frame;
    Packet *draw;                       /* 0x3C */
    int points;
    int ta0, ta1, ta2, ta3;             /* 0x44 */
    unsigned char blue, green, red, alpha;
    int offset_color, unk_5C, unk_60;
    Vec4 at;                            /* 0x64 */
    Vec4 from;                          /* 0x74 */
    int flags;                          /* 0x84 */
    float time, rate, a, b, c;          /* 0x88 */
} Flame;
extern Task *g_task_current;
extern char k_task_name_gas_flame;
extern int archive_get_entry(int file, int index), rand_lfsr(void), rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float), math_get_last_cos(void);

/* A flame that flickers and sways. */
void gas_flame_update(void)
{
    Task *t = g_task_current;
    float z;
    float time;
    float high;
    float shade;
    Flame *f = (Flame *)g_task_current_work;
    unsigned n;
    int blink;
    if (f->life < 0.0f) if (rand() < 1023) f->turn = rand_lfsr() & 1;
    f->turn = 0;
    z = f->a;
    z += (rand() & 0x7fff) * 0.0000021362953f;
    z -= math_floor(z);
    f->a = z;
    high = 0.1f * math_sin_turns(z) + 0.9f;
    time = f->time;
    time += f->rate * high + rand_lfsr_unit() * 0.04f;
    z = time;
    n = (unsigned)time;
    if (n >= 32) {
        time -= 32.0f;
        n = 0;
        f->turn ^= 1;
    }
    f->frame = n;
    f->time = time;
    shade = 255.0f;
    z *= 100.0f;
    z -= math_floor(z);
    shade *= 0.1f * math_sin_turns(z) + 0.9f;
    shade *= high;
    f->alpha = (int)shade;
    f->sx = high;
    high = 1.0f - high;
    f->sy = 1.0f - high * high;
    z = f->c;
    z -= (rand() & 0x7fff) * 0.0000021362953f;
    z -= math_floor(z);
    f->c = z;
    shade = (math_sin_turns(z) + 1.0f) * 0.444f;
    z = shade * 100.0f;
    z -= math_floor(z);
    blink = z < 0.5f;
    z = f->b;
    z += rand_lfsr_unit() * 0.03f;
    z -= math_floor(z);
    f->b = z;
    high = math_sin_turns(z);
    z = math_get_last_cos();
    high *= shade;
    z *= shade;
    t->x = f->at.x + high;
    t->z = f->at.z + z;
    high += z;
    t->y = f->at.y + 0.5f * high;
    f->ta2 = (!blink ? 0 : 0x2000) | f->flags;
}

/* Lights `count` flames from the place `first` on, and three between them. */
int gas_flames_create(int file, int base, int first, int count)
{
    Skin image;
    int points;
    Vec4 middle;
    Vec4 *place = g_stage_position_list + first, *pair;
    texture_load_pal4(archive_get_entry(file, 4), 1, 19, &image, g_work_ram->table);
    base = texture_create_uv_grid(&points, base, 32, 64, 32, 0, 0, 4, 256, 256, 0, 0, 0);
    pair = place;
    first += rand();
    while (count-- > -4) {
        Task *t = task_create(2, 1, gas_flame_update, &k_task_name_gas_flame);
        Flame *f = (Flame *)(t + 1);
        if (count >= 0) {
            f->from = *place;
            f->at = *place;
        } else {
            middle.x = (pair[0].x + pair[1].x) * 0.5f;
            middle.y = (pair[0].y + pair[1].y) * 0.5f;
            middle.z = (pair[0].z + pair[1].z) * 0.5f;
            middle.w = 1.0f;
            f->from = middle;
            f->at = middle;
            pair++;
            if (count == -2) pair++;
        }
        t->x = place->x;
        t->y = place->y;
        t->z = place->z;
        place = place + 1;
        t->w = 1.0f;
        f->width = 7592.1744f;
        f->height = 4099.5894f;
        f->sx = 1.0f;
        f->sy = 1.0f;
        f->sz = g_stage_effect_depth * 1.13f;
        f->mode = 2;
        f->reload_view = 0;
        f->turn = (char)first & 1;
        first--;
        f->draw = (Packet *)&f->ta0;
        f->points = points;
        f->ta0 = 0xa080000d;
        f->ta1 = 0xcb400000;
        f->ta2 = f->flags = image.image->format | 0x849180c0;
        f->ta3 = image.second;
        *(unsigned *)&f->blue = 0xff556d87;
        f->offset_color = 0;
        f->time = (rand() & 0x7fff) * 0.0009765924f;
        f->rate = 0.55f + rand_lfsr_unit() * 0.2f;
        f->a = (rand() & 0x7fff) * 0.00003051851f;
        f->b = rand_lfsr_unit();
        f->c = (rand() & 0x7fff) * 0.00003051851f;
    }
    return base;
}

typedef struct { short v00, unk_02[22], v2E; } Shade;
typedef struct {
    int step, count;
    float phase, sway;
    char unk_10[16];
    float slow;
    Shade *from0, *to0, *from1, *to1;
} Light;
extern int rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float), math_cos_turns(float);

/* Sways the light and the shade of a stage out of step with one another. */
void gas_light_blur_update(void)
{
    Light *p = g_task_current_work;
    float a = p->phase, b = p->sway, c, near, far;
    Shade *from, *to;
    int n;
    a += rand_lfsr_unit() * 0.018798829f + 0.018798829f;
    b += rand_lfsr_unit() * 0.026123047f + 0.004150391f;
    a -= math_floor(a);
    b -= math_floor(b);
    p->phase = a;
    p->sway = b;
    c = p->slow;
    c -= (float)(rand() & 0x7fff) * 7.0192563e-07f;
    c -= math_floor(c);
    p->slow = c;
    far = math_cos_turns(c) * 0.19f + 0.9f;
    near = math_cos_turns(c) * 0.61f + 0.8f;
    from = p->from1;
    to = p->to1;
    n = (int)(math_sin_turns(a) * 89.0f);
    to->v2E = (short)((float)from->v2E * near);
    to->v00 = from->v00 + n;
    from = p->from0;
    to = p->to0;
    n = (int)(math_sin_turns(b) * 19.0f);
    to->v2E = (short)((float)from->v2E * far);
    to->v00 = from->v00 + n;
}

typedef struct { int step, count; char unk_08[28]; PaletteHalf *from0, *to0, *from1, *to1; } BlurLight;
extern char k_task_name_gas_light_blur[];
extern void gas_light_blur_update(void), task_run_all(void);
extern int syTmrGenGetCount(void), rand_lfsr(void), rand(void);

/* Starts the task that follows both fighters. */
int gas_light_blur_create(int arg)
{
    Task *t = task_create(0, 1, gas_light_blur_update, k_task_name_gas_light_blur);
    BlurLight *p = (BlurLight *)(t + 1);
    Pose *pose = g_match.pose;
    p->step = 0;
    p->count = 1;
    p->from0 = &pose->half[1];
    p->to0 = &g_match.half[1];
    p->from1 = &pose->half[0];
    p->to1 = &g_match.half[0];
    return arg;
}

/* Runs both random sources on by a number of steps nobody can foresee. */
void stage_palgaea_shrine_update(void)
{
    int n;
    task_run_all();
    for (n = syTmrGenGetCount() & 63; n > 0; n--) {
        rand_lfsr();
        rand();
    }
}

void stage_object_noop_update(void)
{
}

typedef struct {
    char unk_00[8];
    struct { Vec4 x, y, z, t; } m;
    char unk_48[12];
    Vec3 turn;
    char unk_60[20];
    float phase;
} Swing;
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float);
extern void math_mtx_rot_zyx(void *, float, float, float);

/* Turns a model and lets its second axis breathe. */
void stage_object_scale_y_pulse(void)
{
    Swing *s = g_task_current_work;
    float a = s->phase;
    a += rand_lfsr_unit() * 0.035f + 0.00765f;
    a -= math_floor(a);
    s->phase = a;
    a = math_sin_turns(a) * 0.025f + 1.0f;
    math_mtx_rot_zyx(&s->m, s->turn.x, s->turn.y, s->turn.z);
    s->m.y.x *= a;
    s->m.y.y *= a;
    s->m.y.z *= a;
}

extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern float rand_lfsr_unit(void);
extern int rand(void);

typedef struct { int word[8]; } Block;
typedef struct { Vec4 x, y, z, at; } Place;
typedef struct { char unk_00[40]; float ground[2]; } Table;
typedef struct {
    int unk_00[3];
    int image;                          /* 0x0C */
    Block look;                         /* 0x10 */
    Place place;                        /* 0x30 */
    Table *table;                          /* 0x70 */
    int angle;                          /* 0x74 */
    int unk_78;
    int most;                           /* 0x7C */
} Shower;
typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    Block *draw;                        /* 0x3C */
    int image;
    Block look;                         /* 0x44 */
    float *ground, time, rate, sway;    /* 0x64 */
} Drop;
extern Task *g_task_current;
extern int g_task_paused, g_stage_id;
extern float g_stage_effect_depth, g_camera_sway_pitch;
extern char k_task_name_gas_puff[], g_ground_view_matrix[], g_vec4_origin[];
extern void gas_puff_update(void);
extern int rand_lfsr(void);
extern float math_sin_angle16(int);
extern void math_mtx_rot_zyx(void *, float, float, float), render_set_ground_matrix(void *);
extern int math_load_matrix_and_translate(char *, char *);

extern int gas_flames_create(int, int, int, int);
extern void gas_palette_blink(void);
extern unsigned gas_puff_spawner_create();     /* called without a prototype */
extern void texture_free_stage_pages(void), wind_init_random_gusts(void), task_destroy(Task *, int);
extern int task_pool_init(int, int), stage_objects_create(int, char *), lava_light_blur_create(int), lava_burst_spawner_create(int, int, int, char *);
extern int lava_bubble_spawner_create(int, int, int, char **);
extern int water_create(int, int, int, float, float, float, float, float, float, int, int);
extern char g_stage_palgaea_shrine_objects[], k_task_name_gas_palette_blink[];
extern float math_get_last_cos(void), math_hypot_2d(float, float);
#define RANDOM() ((rand() & 0x7fff) * 0.00003051851f)

/* Sets the stage up; returns the end of the memory used. */
int stage_palgaea_shrine_setup(int base, register int file)
{
    register int end;
    int model;
    float zero, s, c;
    Task *t;
    float *w;
    char *out, *place;

    texture_free_stage_pages();
    wind_init_random_gusts();
    end = stage_objects_create(task_pool_init(base, 170), g_stage_palgaea_shrine_objects);
    zero = 0.0f;
    if (g_match.variant != 0 || g_match.stage == 18 || g_match.stage == 23) {
        s = -0.00017320508f;
        c = -0.00014142136f;
        model = water_create(archive_get_entry(file, 0), 70, 16, s, c, 0.45f, 0.15f, 0.004f, zero, 0x20000000, 0);
        base = gas_flames_create(file, end, 29, 6);
        base = lava_fall_create(base, file);
        base = gas_puff_spawner_create(base, file, model, &out);
        base = gas_light_blur_create(base);
        t = task_create(0, 1, gas_palette_blink, k_task_name_gas_palette_blink);
        w = (float *)(t + 1);
        w[0] = RANDOM();
        w[1] = RANDOM();
        return base;
    }
    base = lava_light_blur_create(end);
    s = 0.0009f;
    model = water_create(archive_get_entry(file, 0), 70, 16, s, zero, 0.4f, 0.2f, 0.002f, 1.0f, 0x20008000, 0);
    base = lava_bubble_spawner_create(base, file, model, &place);
    base = lava_burst_spawner_create(base, file, model, place);
    return lava_fall_create(base, file);
}

/* The height a drop starts from: the ground less the hills. */
float gas_puff_get_ground_y(Task *t, Drop *d)
{
    return *d->ground - math_hypot_2d(t->x, t->z) * 0.01f + -3.0f;
}

typedef struct { char unk_00[252]; volatile int way; } DropTask;

/* One drop: it falls, splashes and fades. */
void gas_puff_update(void)
{
    Task *t = g_task_current;
    Drop *d = g_task_current_work;
    float time = d->time;
    float turn, shade, s, c;
    int frame, odd;
    if (time >= 32.0f) {
    gone:                               /* makes SHC pick its registers again for the call */
        task_destroy(t, 0);
        return;
    }
    if (time < 1.0f) {
        time += (d->rate + rand_lfsr_unit() * 0.05f) * 0.2f;
        d->stretch_y = time;
        d->stretch_x = time;
        t->y = gas_puff_get_ground_y(t, d);
    } else {
        time += d->rate + rand_lfsr_unit() * 0.05f;
        if (time < 4.9499995f) {
            d->rate *= 1.1f;
            t->y = gas_puff_get_ground_y(t, d);
        } else if (time > 16.5f) {
            d->rate *= (rand() & 0x7fff) * 6.1037014e-07f + 0.93f;
            d->sx += 4.9199996f;
            d->sy += 0.008f;
            t->y += 0.0012999999f;
        } else {
            t->y = gas_puff_get_ground_y(t, d);
        }
    }
    frame = time;
    d->frame = frame;
    d->time = time;
    turn = *(float *)&d->unk_00[2];
    if (turn > 0.0f) {
        if (time > 1.0f) {
            d->stretch_x = (rand() & 0x7fff) * 1.2207403e-06f + 0.98f;
            d->stretch_y = (rand() & 0x7fff) * 1.2207403e-06f + 0.98f;
        }
    } else {
        turn = -turn;
    }
    if (turn < 0.0117647052f) {
        shade = turn * 17000.0f;
        if (shade < 12.0f) shade = 12.0f;
    } else {
        shade = 200.0f;
    }
    if (time > 23.1f) shade *= (32.0f - time) * 0.104166672f;
    ((char *)d)[0x57] = (int)(shade + 1.0f);
    turn = d->sway;
    odd = ((DropTask *)t)->way & 1;
    if (odd) turn += 0.005f;
    else turn -= 0.005f;
    d->sway = turn;
    s = math_sin_turns(turn);
    c = math_get_last_cos();
    turn = 0.004f;
    t->x += turn * s;
    t->z += turn * c;
}
/* Drops falling around the middle of the stage; the whole of it sways. */
void gas_puff_spawner_update(void)
{
    Task *t = g_task_current;
    Shower *w = g_task_current_work;
    if (!g_task_paused && t->children < w->most) {
        Task *n = task_create(2, 1, gas_puff_update, k_task_name_gas_puff);
        if (n) {
            Drop *d = (Drop *)(n + 1);
            float x, z, size;
            for (;;) {
                x = -150.0f + rand_lfsr_unit() * 300.0f;
                z = -150.0f + (rand() & 0x7fff) * 0.009155553f;
                if (!(x * x + z * z < 225.0f)) break;
            }
            n->x = x;
            n->z = z;
            n->w = 1.0f;
            d->ground = w->table->ground;
            d->time = 0.0f;
            d->rate = rand_lfsr_unit() * 0.15f + 0.2f;
            size = (rand() & 0x7fff) * 0.009155553f + 1300.0f;
            d->sx = size * 0.615f;
            d->sy = size * (rand_lfsr_unit() * 0.1f + 1.0f) * 0.615f;
            d->stretch_y = 1.0f;
            d->stretch_x = 1.0f;
            d->depth_scale = g_stage_effect_depth;
            d->kind = 2;
            d->reload_view = 0;
            d->on_ground = 1;
            d->turn = rand() & 1;
            d->wide_uvs = 0;
            d->frame = 0;
            d->draw = &d->look;
            d->image = w->image;
            d->sway = (rand() & 0x7fff) * 0.00003051851f;
            d->look = w->look;
        }
    }
    if (g_stage_id != 23) {
        Place *place = &w->place;
        float a, b, c;
        if (!g_task_paused) {
            t->sway_angle_a += rand_lfsr() & 7;
            t->sway_angle_b += rand_lfsr() & 127;
            w->angle += (rand() & 7) + 50;
        }
        place->at.x = 0.0f;
        place->at.z = 0.0f;
        place->at.y = -0.5f;
        a = math_sin_angle16(t->sway_angle_b) * 0.0021f;
        b = math_sin_angle16(t->sway_angle_a) * 0.00045f;
        { int k = t->sway_angle_b; k -= t->sway_angle_a; c = math_sin_angle16(k) * 0.0023f; }
        math_mtx_rot_zyx(place, a, c, b);
        render_set_ground_matrix(place);
        g_camera_sway_pitch = -(a * 0.68f);
    }
    math_load_matrix_and_translate(g_ground_view_matrix, g_vec4_origin);
}

typedef struct { char unk_00[48]; unsigned address; } Texture;
typedef struct { Texture *texture; unsigned mode; } MistSkin;
typedef struct { unsigned parameter, isp, tsp, texture; } MistPacket;
extern Game *g_work_ram;
extern int archive_get_entry(int, int);
typedef struct {
    int kind; MistSkin skin; unsigned table; MistPacket head; unsigned color;
    char unk_24[12]; char out[64]; int model; char unk_74[8]; int fade;
} Mist;
extern char k_task_name_gas_puff_spawner[];
extern void gas_puff_spawner_update(void), palette_shift_from_color(int y, int height, float shade, int mode);
extern float stage_get_effect_load(void);

/* Starts the mist over the ground; returns the end of the space it takes at `base`. */
unsigned gas_puff_spawner_create(unsigned base, int file, int model, char **out)
{
    Task *t = task_create(7, 1, gas_puff_spawner_update, k_task_name_gas_puff_spawner);
    unsigned end;
    MistSkin *skin;
    Mist *m = (Mist *)(t + 1);
    m->kind = 2;
    m->model = model;
    m->fade = (int)((1.0f - 0.15f * stage_get_effect_load()) * 100.0f);
    *out = m->out;
    skin = &m->skin;
    texture_load_pal4(archive_get_entry(file, 1), 1, 16, (Skin *)skin, g_work_ram->table);
    palette_shift_from_color(256, 16, 0.11f, 1);
    m->head.parameter = 0xa080000d;
    m->head.isp = 0xcb400000;
    m->head.tsp = 0x8491a0c0 | skin->texture->address;
    m->head.texture = skin->mode;
    m->color = 0xcce8ffcf;
    end = texture_create_uv_grid(&m->table, base, 32, 64, 64, 0, 0, 4, 256, 512, 0, 0, 0);
    return end;
}
