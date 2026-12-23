/* @unit 8c040880-8c041740 @fill 00 -round=zero -speed */
#include "game/model_draw.h"

#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define fabsf(a) _builtin_fabsf(a)
#define fipr(a, b) _builtin_fipr(a, b)
#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at) & 0x3ffffff) | 0xe0000000))

typedef struct {
    int kind;
    float ax, ay, az;                   /* 0x04 */
    int unk_10;
    float tx, ty, tz;                   /* 0x14 */
    float speed;                        /* 0x20 */
    Matrix m;                           /* 0x24 */
} Spark;
typedef struct { float u, v; } Shift;
typedef struct { int unk_00[2]; int at; } Image;
typedef struct {
    int owner;
    Image *image;
    Shift shift[14];                    /* 0x08 */
    Spark spark[65];                    /* 0x78 */
} Burst;
typedef struct { short point, light; int uv; } Corner;

extern Burst *g_effect_burst;
extern char k_fmt_burst_work_size_log[];
extern int g_strip_list_tsp_bits[];
extern int rand(void);
extern char *model_unpack_shape(Image **image, char *at, int from, Texture *textures);
extern void debug_print_stub(char *fmt, ...);
extern int model_calc_shape_glow(Group *, Matrix *, float);
extern void math_load_scaled_mtx_product(Matrix *, Matrix *);
extern int render_project_points_test_view(int, Point *, int, float);
extern void math_load_rot_product(Matrix *, Matrix *);
extern void render_calc_light_levels(Light *, Point *, int);
extern void render_shade_lights(Light *, int, Matrix *);
extern int render_emit_strips(int *, Strip **, int *);

/* A random number between -size and size */
float effect_burst_random_signed(float size)
{
    float f = rand() / 16384.0f;
    goto done;
    done:

    f -= 1.0f;
    return size * f;
}

static float below(float size)
{
    float f = rand() / 32768.0f;

    return f * size;
}

/* Sets up a burst of sparks. */
char *effect_burst_init(int owner, Burst *burst, int from)
{
    Drawing *draw = &g_render_state;
    char *end;
    int i;
    Spark *spark;
    Image *image;

    (void)&end;
    g_effect_burst = burst;
    if (0) debug_print_stub(0); /* SHC regalloc barrier */
    end = (char *)g_effect_burst + sizeof(Burst);
    end = model_unpack_shape(&g_effect_burst->image, end, from, &((struct { char a[0x764]; Texture b[1]; } *)draw)->b[12]);
    debug_print_stub(k_fmt_burst_work_size_log, sizeof(Burst));
    image = g_effect_burst->image;
    g_effect_burst->owner = owner;
    if (image->at)
        image->at += (int)image;
    spark = g_effect_burst->spark;
    for (i = 0; i < 64; i++, spark++) {
        float s, c;

        fsca((int)below(65536.0f), &s, &c);
        spark->kind = (rand() >> 4) % 7;
        spark->m.y = effect_burst_random_signed(8.0f);
        spark->m.x = s * 24.0f;
        spark->m.z = c * 24.0f;
        if (0) { s = c; c = s; s = c; c = s; } /* SHC regalloc barrier */
        spark->tx = effect_burst_random_signed(0.03f);
        spark->ty = effect_burst_random_signed(0.03f);
        spark->tz = effect_burst_random_signed(0.03f);
        spark->speed = below(0.1f) + 0.1f;
    }
    return end;
}

/* Draws one group of a shape. */
int effect_burst_draw_spark(Shape *shape, int which, Matrix *m, Placed *placed)
{
    Drawing *draw = &g_render_state;
    Group *group = &shape->group[which + 8];
    Strip *strip;
    int *lists;

    if (!group->strips) return 0;
    math_load_scaled_mtx_product(&draw->view, m);
    if (!render_project_points_test_view(draw->scale, group->points, group->first, 1.0f)) return;
    math_load_rot_product(&placed->place, m);
    render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
    render_shade_lights(draw->lit + 1, group->count, &placed->turn);
    strip = group->strips;
    lists = draw->lists;
    while (strip->count) {
        int list = strip->flags & 64 ? 2 : 0;
        int *free = &lists[list], *word;
        int *to, end, hash;

        QACR0 = QACR1 = *free >> 24;
        to = (int *)(((*free & 0x3ffffff) + ((int)to = 0xe0000000, 0)) | (int)to);
        word = shape->textures[strip->flags & 15].word;
        to[0] = word[0] | 1;
        to[1] = word[1];
        to[2] = word[2] & 0x367ffff | g_strip_list_tsp_bits[strip->flags >> 6 & 3];
        to[3] = (strip->flags & 48) << 23 | word[3];
        prefetch(to);
        to += 8;
        end = render_emit_strips(to, &strip, &draw->scale);
        end &= 0x3ffffff; end += *free & 0xfc000000; *free = end;
    }
}

/* Draws one group of a shape with its picture moved. */
int effect_burst_draw_group(Shape *shape, int which, Matrix *m, Placed *placed, int close)
{
    Drawing *draw = &g_render_state;
    Group *group = &shape->group[which];
    Strip *strip;
    int *lists;
    union { int i; float f; } u; union { int i; float f; } v;

    if (!group->strips) return 0;
    math_load_scaled_mtx_product(&draw->view, m);
    if (!render_project_points_test_view(draw->scale, group->points, group->first, 1.0f)) return;
    math_load_rot_product(&placed->place, m);
    render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
    render_shade_lights(draw->lit + 1, group->count, &placed->turn);
    if (close) {
        Point *p = (Point *)draw->scale;
        Light *l;

        p[151] = p[160];
        l = draw->lit;
        l[152] = l[161];
    }
    strip = group->strips;
    lists = draw->lists;
    while (strip->count) {
        int list = strip->flags & 64 ? 2 : 0;
        int *free = &lists[list], *word;
        int *to, hash;

        QACR0 = QACR1 = *free >> 24;
        if (0) u.f = v.f;        to = (int *)(*free & 0x3ffffff | 0xe0000000); /* SHC regalloc barrier */
        if (0) *to = (int)g_effect_burst;        word = shape->textures[strip->flags & 15].word;
        to[0] = word[0] & ~5;
        to[1] = word[1];
        to[2] = word[2] & 0x367ffff | g_strip_list_tsp_bits[strip->flags >> 6 & 3];
        to[3] = (strip->flags & 48) << 23 | word[3];
        prefetch(to);
        to += 8;
        while (strip->count) {
            Corner *at = (Corner *)(strip + 1);
            int kind = strip->unk_01;
            if (0) *to = 0x3fff; /* SHC regalloc barrier */
            to[0] = to[8] = 0xe0000000;
            for (;;) {

                Point *p = (Point *)draw->scale + (at->point & 0x3fff);
                Light *l = draw->lit + (at->light & 0x3fff);

                to[1] = ((int *)p)[0];
                to[2] = ((int *)p)[1];
                to[3] = ((int *)p)[2];
                to[6] = ((int *)l)[0];
                u.i = at->uv;
                v.i = at->uv << 16;
                ((float *)to)[4] = u.f + g_effect_burst->shift[kind].u;
                ((float *)to)[5] = v.f + g_effect_burst->shift[kind].v;
                if ((at++)->light < 0)
                    break;
                prefetch(to);
                to += 8;
            }
            to[0] = 0xf0000000;
            prefetch(to);
            to += 8;
            strip = (Strip *)at;
        }
        strip++;
        if (0) *to = 0x3fff; /* SHC regalloc barrier */
        while (0) ;
        to = (int *)((int)to & 0x3ffffff);
        to = (int *)((int)to + (lists[list] & 0xfc000000));
        lists[list] = (int)to;
    }
}

/* Draws a group that the light shines on. */
int effect_burst_draw_group_glow(Shape *shape, int which, Matrix *joint, unsigned int color, float size, int close)
{
    Group *group;
    Drawing *draw = &g_render_state;
    Strip *strip;
    int *word;
    int *free;
    int list;
    int *to;

    group = &shape->group[which];
    if (!group->strips || !model_calc_shape_glow(group, joint, size))
        return 0;
    if (close) {
        Point *p = (Point *)draw->scale;
        Light *l;

        p[151] = p[160];
        l = draw->lit;
        l[152] = l[161];
    }
    list = 255 > (color >> 24) ? 2 : 0;
    free = &draw->lists[list];
    strip = group->strips;
    to = OPEN(*free);
    word = shape->textures[2].word;
    to[0] = word[0] & ~1;
    to[1] = word[1];
    to[2] = word[2] & 0x367ffff | (list ? 0x94100000 : 0x20080000);
    to[3] = word[3] | 0x18000000;
    prefetch(to);
    to += 8;
    to[6] = to[14] = color;
    to[7] = to[15] = 0;
    while (strip->count) {
        while (strip->count) {
            Corner *at = (Corner *)(strip + 1);

            to[0] = to[8] = 0xe0000000;
            for (;;) {
                float *p = (float *)((Point *)draw->scale + (at->point & 0x3fff));
                Light *l = draw->lit + (at->light & 0x3fff);

                to[1] = ((int *)p)[0];
                to[2] = ((int *)p)[1];
                to[3] = ((int *)p)[2];
                ((float *)to)[4] = p[0] * 0.0015625f - l->u;
                ((float *)to)[5] = p[1] * 0.0020833334f - l->v;
                if ((at++)->light < 0)
                    break;
                prefetch(to);
                to += 8;
            }
            to[0] = 0xf0000000;
            prefetch(to);
            to += 8;
            strip = (Strip *)at;
        }
        strip++;
        if (0) ((float *)to)[4] = 0.0020833334f; /* SHC regalloc barrier */
    }
    *free = ((int)to & 0x3ffffff) + (*free & 0xfc000000);
}

void effect_burst_morph_points(float *dst, float *a, float *b, int n, float t)
{
    float s;

    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    s = 1.0f - t;
    for (; n > 0; n--) {
        dst[0] = s * a[0] + b[0] * t;
        dst[1] = s * a[1] + b[1] * t;
        dst[2] = s * a[2] + b[2] * t;

        dst += 4;
        a += 4;
        b += 4;
    }
}

typedef struct { Placed *placed; char unk_04[0x45D8]; } Owner;
extern Owner g_fighter_model_light[];
extern void math_mtx_rot_zyx(Matrix *, float, float, float);

/* Draws the burst at a time: first the shape, then it changes into the next ones. */
int effect_burst_draw(float ax, float ay, float az, float x, float y, float z, float t)
{
    Placed *placed = g_fighter_model_light[g_effect_burst->owner].placed;
    Drawing *draw = &g_render_state;
    Shape *shape = (Shape *)g_effect_burst->image;
    Group *group = shape->group;
    Matrix *m = shape->joints;
    int n = group->first + group->count;
    Point v;
    float f, d;
    int a;

    math_mtx_rot_zyx(m, ax, ay, az);
    m->x = x;
    m->y = y;
    m->z = z;
    m->w0 = m->w1 = m->w2 = m->w = 1.0f;
    v.x = placed->place.xx;
    v.y = placed->place.yx;
    v.z = placed->place.zx;
    v.w = 0.0f;
    d = fipr((float *)&v, &m->yx);
    fsca((int)(d * 65536.0f), &f, &f);
    { int k = (int)((f / 2.0f + 0.5f) * 63.0f);
        g_effect_burst->shift[1] = ((struct { int n; Shift list[1]; } *)((Image *)shape)->at)->list[k];
    }
    g_effect_burst->shift[0].u = g_effect_burst->shift[0].v = 0.0f;
    if (0) { x = 0.0f; m->x = x; } /* SHC regalloc barrier */
    *(int *)draw->lit = 0xffffff;
    if (!(t > 0.0f)) {
        effect_burst_draw_group(shape, g_effect_burst->owner, m, placed, 0);
    } else {
        d = t;
        d += -1.0f;
        if (t < 1.0f) {
            t *= t;
            d *= 0.125f;
            effect_burst_morph_points((float *)group[g_effect_burst->owner].points, (float *)group[g_effect_burst->owner + 3].points, (float *)group[5].points, n, t);
            a = (int)(t * 255.0f);
            if (a < 255)
                effect_burst_draw_group(shape, g_effect_burst->owner, m, placed, 0);
            else
                a = 255;
            effect_burst_draw_group_glow(shape, g_effect_burst->owner, m, a << 24 | 0xf0f0ff, d, 0);
        } else if (t < 2.0f) {
            ax = d;
            t = d * 0.0625f;
            ax *= ax;
            effect_burst_morph_points((float *)group[2].points, (float *)group[5].points, (float *)group[6].points, n, ax);
            effect_burst_draw_group_glow(shape, 2, m, 0xfff0f0ff, t, 0);
        } else if (t < 3.0f) {
            d *= 0.0625f;
            t = t + -2.0f;
            t *= t;
            effect_burst_morph_points((float *)group[2].points, (float *)group[6].points, (float *)group[7].points, n, t);
            a = (int)(255.0f - t * 255.0f);
            if (a < 255)
                effect_burst_draw_group(shape, 2, m, placed, 0);
            else
                a = 255;
            effect_burst_draw_group_glow(shape, 2, m, a << 24 | 0xf0f0ff, d, 0);
        } else {
            effect_burst_draw_group(shape, 2, m, placed, 0);
            return 1;
        }
    }
    return 0;
}

extern int g_system_paused;
extern Placed g_model_lights;
extern char g_burst_flash_polygon_points[];
extern void render_fill_polygon(int, void *, int *, int, int);

/* Moves and draws the sparks, then turns the colours. */
void effect_burst_update_sparks(int n)
{
    Placed *placed = &g_model_lights;
    Shape *shape = (Shape *)g_effect_burst->image;
    Spark *spark = g_effect_burst->spark;
    unsigned int i;
    int uv[20];

    if (n <= 0)
        return;
    if (n > 64)
        n = 64;
    if (!g_system_paused) {
        for (i = 0; (int)i < n; i++, spark++) {
            if (fabsf(spark->m.y) > 15.0f) {
                float s, c;

                spark->kind = (rand() >> 4) % 7;
                spark->speed = below(0.2f) + 0.2f;
                fsca((int)below(65536.0f), &s, &c);
                spark->m.y = -6.0f;
                spark->m.x = s * 24.0f;
                spark->m.z = c * 24.0f;
            } else {
                spark->ax += spark->tx;
                spark->ay += spark->ty;
                spark->az += spark->tz;
                spark->m.y += spark->speed;
            }
            math_mtx_rot_zyx(&spark->m, spark->ax, spark->ay, spark->az);
            spark->m.w0 = spark->m.w1 = spark->m.w2 = spark->m.w = 1.0f;
        }
    }
    spark = g_effect_burst->spark;
    for (i = 0; (int)i < n; i++, spark++)
    {         effect_burst_draw_spark(shape, spark->kind, &spark->m, placed); }
    if (0) rand(); /* SHC regalloc barrier */
    for (i = 0; i < 13; i += 2) {
        float s, c, f;

        ((int *)&g_effect_burst->shift[4])[i] += rand() >> 3;
        fsca(((int *)&g_effect_burst->shift[4])[i], &s, &c);
        f = (i & 2 ? s : c) * 32.0f + 128.0f;
        { int q = (int)(f > 2147483648.0f ? f - 4294967296.0f : f);
            uv[i] = 32;
            uv[i + 1] = q << 16 | 48;
        }
    }
    render_fill_polygon(13, g_burst_flash_polygon_points, uv, 0, 0);
}
