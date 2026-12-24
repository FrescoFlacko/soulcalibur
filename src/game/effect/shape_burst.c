/* @unit 8c040880-8c041740 @fill 00 -round=zero -speed */
/* A shape that changes into others while it throws sparks. */
#include "game/model_draw.h"
#include "game/sc_ui_defs.h"

#define SPARK_COUNT 64
#define SPARK_KINDS 7
#define SPARK_RADIUS 24.0f
#define SPARK_HEIGHT 8.0f
#define SPARK_TOP 15.0f /* a spark that rises past this starts again */
#define SPARK_BOTTOM -6.0f
#define SPARK_TURN 0.03f
#define ANGLE_RANGE 65536.0f
#define STRIP_TRANSLUCENT 64 /* strip flags */
#define STRIP_TEXTURE 15
#define STRIP_FLIP 48
#define TSP_KEEP 0x367ffff /* texture bits a strip keeps */
#define INDEX_MASK 0x3fff
#define GLOW_ALPHA_TSP 0x94100000
#define GLOW_OPAQUE_TSP 0x20080000
#define GLOW_COLOR 0xf0f0ff
#define PACKET_WORDS 8
#define FLASH_CORNERS 13

#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define fabsf(a) _builtin_fabsf(a)
#define fipr(a, b) _builtin_fipr(a, b)
#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at)&0x3ffffff) | 0xe0000000))

typedef struct {
    int kind;
    float ax, ay, az; /* 0x04 */
    int unk_10;
    float tx, ty, tz; /* 0x14 */
    float speed; /* 0x20 */
    Matrix m; /* 0x24 */
} Spark;
typedef struct {
    float u, v;
} Shift;
typedef struct {
    int unk_00[2];
    int at;
} Image;
typedef struct {
    int owner;
    Image *image;
    Shift shift[14]; /* 0x08 */
    Spark spark[65]; /* 0x78 */
} Burst;
typedef struct {
    short point, light;
    int uv;
} Corner;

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
    float unit = rand() / 16384.0f;
    goto done;
done:

    unit -= 1.0f;
    return size * unit;
}

static float below(float size)
{
    float unit = rand() / 32768.0f;

    return unit * size;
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
    if (0)
        debug_print_stub(0); /* SHC regalloc barrier */
    end = (char *)g_effect_burst + sizeof(Burst);
    end = model_unpack_shape(&g_effect_burst->image, end, from,
                             &((struct {
                                  char a[0x764];
                                  Texture b[1];
                              } *)draw)
                                  ->b[12]);
    debug_print_stub(k_fmt_burst_work_size_log, sizeof(Burst));
    image = g_effect_burst->image;
    g_effect_burst->owner = owner;
    if (image->at)
        image->at += (int)image;
    spark = g_effect_burst->spark;
    for (i = 0; i < SPARK_COUNT; i++, spark++) {
        float sine, cosine;

        fsca((int)below(ANGLE_RANGE), &sine, &cosine);
        spark->kind = (rand() >> 4) % SPARK_KINDS;
        spark->m.y = effect_burst_random_signed(SPARK_HEIGHT);
        spark->m.x = sine * SPARK_RADIUS;
        spark->m.z = cosine * SPARK_RADIUS;
        if (0) {
            sine = cosine;
            cosine = sine;
            sine = cosine;
            cosine = sine;
        } /* SHC regalloc barrier */
        spark->tx = effect_burst_random_signed(SPARK_TURN);
        spark->ty = effect_burst_random_signed(SPARK_TURN);
        spark->tz = effect_burst_random_signed(SPARK_TURN);
        spark->speed = below(0.1f) + 0.1f;
    }
    return end;
}

/* Draws one group of a shape. */
int effect_burst_draw_spark(Shape *shape, int which, Matrix *matrix, Placed *placed)
{
    Drawing *draw = &g_render_state;
    Group *group = &shape->group[which + 8];
    Strip *strip;
    int *lists;

    if (!group->strips)
        return 0;
    math_load_scaled_mtx_product(&draw->view, matrix);
    if (!render_project_points_test_view(draw->scale, group->points, group->first, 1.0f))
        return;
    math_load_rot_product(&placed->place, matrix);
    render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
    render_shade_lights(draw->lit + 1, group->count, &placed->turn);
    strip = group->strips;
    lists = draw->lists;
    while (strip->count) {
        int list = strip->flags & STRIP_TRANSLUCENT ? 2 : 0;
        int *free = &lists[list], *word;
        int *to, end, hash;

        QACR0 = QACR1 = *free >> 24;
        to = (int *)(((*free & QUEUE_OFFSET) + ((int)to = 0xe0000000, 0)) | (int)to);
        word = shape->textures[strip->flags & STRIP_TEXTURE].word;
        to[0] = word[0] | 1;
        to[1] = word[1];
        to[2] = word[2] & TSP_KEEP | g_strip_list_tsp_bits[strip->flags >> 6 & 3];
        to[3] = (strip->flags & STRIP_FLIP) << 23 | word[3];
        prefetch(to);
        to += PACKET_WORDS;
        end = render_emit_strips(to, &strip, &draw->scale);
        end &= 0x3ffffff;
        end += *free & QUEUE_AREA;
        *free = end;
    }
}

/* Draws one group of a shape with its picture moved. */
int effect_burst_draw_group(Shape *shape, int which, Matrix *world, Placed *placed, int close)
{
    Drawing *draw = &g_render_state;
    Group *group = &shape->group[which];
    Strip *strip;
    int *lists;
    union {
        int i;
        float f;
    } u;
    union {
        int i;
        float f;
    } v;

    if (!group->strips)
        return 0;
    math_load_scaled_mtx_product(&draw->view, world);
    if (!render_project_points_test_view(draw->scale, group->points, group->first, 1.0f))
        return;
    math_load_rot_product(&placed->place, world);
    render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
    render_shade_lights(draw->lit + 1, group->count, &placed->turn);
    if (close) {
        Point *point = (Point *)draw->scale;
        Light *light;

        point[151] = point[160];
        light = draw->lit;
        light[152] = light[161];
    }
    strip = group->strips;
    lists = draw->lists;
    while (strip->count) {
        int list = strip->flags & STRIP_TRANSLUCENT ? 2 : 0;
        int *free = &lists[list], *word;
        int *packet, hash;

        QACR0 = QACR1 = *free >> 24;
        if (0)
            u.f = v.f;
        packet = (int *)(*free & 0x3ffffff | 0xe0000000); /* SHC regalloc barrier */
        if (0)
            *packet = (int)g_effect_burst;
        word = shape->textures[strip->flags & 15].word; /* SHC regalloc barrier */
        packet[0] = word[0] & ~5;
        packet[1] = word[1];
        packet[2] = word[2] & TSP_KEEP | g_strip_list_tsp_bits[strip->flags >> 6 & 3];
        packet[3] = (strip->flags & STRIP_FLIP) << 23 | word[3];
        prefetch(packet);
        packet += PACKET_WORDS;
        while (strip->count) {
            Corner *at = (Corner *)(strip + 1);
            int kind = strip->unk_01;
            if (0)
                *packet = 0x3fff; /* SHC regalloc barrier */
            packet[0] = packet[8] = SC_TA_VERTEX;
            for (;;) {

                Point *point = (Point *)draw->scale + (at->point & INDEX_MASK);
                Light *light = draw->lit + (at->light & INDEX_MASK);

                packet[1] = ((int *)point)[0];
                packet[2] = ((int *)point)[1];
                packet[3] = ((int *)point)[2];
                packet[6] = ((int *)light)[0];
                u.i = at->uv;
                v.i = at->uv << 16;
                ((float *)packet)[4] = u.f + g_effect_burst->shift[kind].u;
                ((float *)packet)[5] = v.f + g_effect_burst->shift[kind].v;
                if ((at++)->light < 0)
                    break;
                prefetch(packet);
                packet += PACKET_WORDS;
            }
            packet[0] = SC_TA_VERTEX_END;
            prefetch(packet);
            packet += PACKET_WORDS;
            strip = (Strip *)at;
        }
        strip++;
        if (0)
            *packet = 0x3fff; /* SHC regalloc barrier */
        while (0)
            ; /* SHC regalloc barrier */
        packet = (int *)((int)packet & QUEUE_OFFSET);
        packet = (int *)((int)packet + (lists[list] & QUEUE_AREA));
        lists[list] = (int)packet;
    }
}

/* Draws a group that the light shines on. */
int effect_burst_draw_group_glow(Shape *shape, int which, Matrix *joint, unsigned int color,
                                 float size, int close)
{
    Group *group;
    Drawing *draw = &g_render_state;
    Strip *strip;
    int *word;
    int *free;
    int list;
    int *packet;

    group = &shape->group[which];
    if (!group->strips || !model_calc_shape_glow(group, joint, size))
        return 0;
    if (close) {
        Point *point = (Point *)draw->scale;
        Light *light;

        point[151] = point[160];
        light = draw->lit;
        light[152] = light[161];
    }
    list = 255 > (color >> 24) ? 2 : 0;
    free = &draw->lists[list];
    strip = group->strips;
    packet = OPEN(*free);
    word = shape->textures[2].word;
    packet[0] = word[0] & ~1;
    packet[1] = word[1];
    packet[2] = word[2] & TSP_KEEP | (list ? GLOW_ALPHA_TSP : GLOW_OPAQUE_TSP);
    packet[3] = word[3] | 0x18000000;
    prefetch(packet);
    packet += PACKET_WORDS;
    packet[6] = packet[14] = color;
    packet[7] = packet[15] = 0;
    while (strip->count) {
        while (strip->count) {
            Corner *at = (Corner *)(strip + 1);

            packet[0] = packet[8] = SC_TA_VERTEX;
            for (;;) {
                float *point = (float *)((Point *)draw->scale + (at->point & INDEX_MASK));
                Light *light = draw->lit + (at->light & INDEX_MASK);

                packet[1] = ((int *)point)[0];
                packet[2] = ((int *)point)[1];
                packet[3] = ((int *)point)[2];
                ((float *)packet)[4] = point[0] * 0.0015625f - light->u;
                ((float *)packet)[5] = point[1] * 0.0020833334f - light->v;
                if ((at++)->light < 0)
                    break;
                prefetch(packet);
                packet += PACKET_WORDS;
            }
            packet[0] = SC_TA_VERTEX_END;
            prefetch(packet);
            packet += PACKET_WORDS;
            strip = (Strip *)at;
        }
        strip++;
        if (0)
            ((float *)packet)[4] = 0.0020833334f; /* SHC regalloc barrier */
    }
    *free = ((int)packet & QUEUE_OFFSET) + (*free & QUEUE_AREA);
}

void effect_burst_morph_points(float *dest, float *from, float *to, int count, float amount)
{
    float rest;

    if (amount < 0.0f)
        amount = 0.0f;
    else if (amount > 1.0f)
        amount = 1.0f;
    rest = 1.0f - amount;
    for (; count > 0; count--) {
        dest[0] = rest * from[0] + to[0] * amount;
        dest[1] = rest * from[1] + to[1] * amount;
        dest[2] = rest * from[2] + to[2] * amount;

        dest += 4;
        from += 4;
        to += 4;
    }
}

typedef struct {
    Placed *placed;
    char unk_04[0x45D8];
} Owner;
extern Owner g_fighter_model_light[];
extern void math_mtx_rot_zyx(Matrix *, float, float, float);

/* Draws the burst at a time: first the shape, then it changes into the next ones. */
int effect_burst_draw(float pitch, float yaw, float roll, float x, float y, float z, float stage)
{
    Placed *placed = g_fighter_model_light[g_effect_burst->owner].placed;
    Drawing *draw = &g_render_state;
    Shape *shape = (Shape *)g_effect_burst->image;
    Group *group = shape->group;
    Matrix *world = shape->joints;
    int end_point = group->first + group->count;
    Point v;
    float sine, dot;
    int alpha;

    math_mtx_rot_zyx(world, pitch, yaw, roll);
    world->x = x;
    world->y = y;
    world->z = z;
    world->w0 = world->w1 = world->w2 = world->w = 1.0f;
    v.x = placed->place.xx;
    v.y = placed->place.yx;
    v.z = placed->place.zx;
    v.w = 0.0f;
    dot = fipr((float *)&v, &world->yx);
    fsca((int)(dot * SC_ANGLE_UNITS), &sine, &sine);
    {
        int k = (int)((sine / 2.0f + 0.5f) * 63.0f);
        g_effect_burst->shift[1] = ((struct {
                                        int end_point;
                                        Shift list[1];
                                    } *)((Image *)shape)
                                        ->at)
                                       ->list[k];
    }
    g_effect_burst->shift[0].u = g_effect_burst->shift[0].v = 0.0f;
    if (0) {
        x = 0.0f;
        world->x = x;
    } /* SHC regalloc barrier */
    *(int *)draw->lit = 0xffffff;
    if (!(stage > 0.0f)) {
        effect_burst_draw_group(shape, g_effect_burst->owner, world, placed, 0);
    } else {
        dot = stage;
        dot += -1.0f;
        if (stage < 1.0f) {
            stage *= stage;
            dot *= 0.125f;
            effect_burst_morph_points((float *)group[g_effect_burst->owner].points,
                                      (float *)group[g_effect_burst->owner + 3].points,
                                      (float *)group[5].points, end_point, stage);
            alpha = (int)(stage * SC_COLOR_MAX_F);
            if (alpha < SC_COLOR_MAX)
                effect_burst_draw_group(shape, g_effect_burst->owner, world, placed, 0);
            else
                alpha = SC_COLOR_MAX;
            effect_burst_draw_group_glow(shape, g_effect_burst->owner, world,
                                         alpha << 24 | GLOW_COLOR, dot, 0);
        } else if (stage < 2.0f) {
            pitch = dot;
            stage = dot * 0.0625f;
            pitch *= pitch;
            effect_burst_morph_points((float *)group[2].points, (float *)group[5].points,
                                      (float *)group[6].points, end_point, pitch);
            effect_burst_draw_group_glow(shape, 2, world, 0xfff0f0ff, stage, 0);
        } else if (stage < 3.0f) {
            dot *= 0.0625f;
            stage = stage + -2.0f;
            stage *= stage;
            effect_burst_morph_points((float *)group[2].points, (float *)group[6].points,
                                      (float *)group[7].points, end_point, stage);
            alpha = (int)(SC_COLOR_MAX_F - stage * SC_COLOR_MAX_F);
            if (alpha < SC_COLOR_MAX)
                effect_burst_draw_group(shape, 2, world, placed, 0);
            else
                alpha = SC_COLOR_MAX;
            effect_burst_draw_group_glow(shape, 2, world, alpha << 24 | GLOW_COLOR, dot, 0);
        } else {
            effect_burst_draw_group(shape, 2, world, placed, 0);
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
void effect_burst_update_sparks(int count)
{
    Placed *placed = &g_model_lights;
    Shape *shape = (Shape *)g_effect_burst->image;
    Spark *spark = g_effect_burst->spark;
    unsigned int i;
    int uv[20];

    if (count <= 0)
        return;
    if (count > SPARK_COUNT)
        count = SPARK_COUNT;
    if (!g_system_paused) {
        for (i = 0; (int)i < count; i++, spark++) {
            if (fabsf(spark->m.y) > SPARK_TOP) {
                float sine, cosine;

                spark->kind = (rand() >> 4) % SPARK_KINDS;
                spark->speed = below(0.2f) + 0.2f;
                fsca((int)below(ANGLE_RANGE), &sine, &cosine);
                spark->m.y = SPARK_BOTTOM;
                spark->m.x = sine * SPARK_RADIUS;
                spark->m.z = cosine * SPARK_RADIUS;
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
    for (i = 0; (int)i < count; i++, spark++) {
        effect_burst_draw_spark(shape, spark->kind, &spark->m, placed);
    }
    if (0)
        rand(); /* SHC regalloc barrier */
    for (i = 0; i < FLASH_CORNERS; i += 2) {
        float sine, cosine, bright;

        ((int *)&g_effect_burst->shift[4])[i] += rand() >> 3;
        fsca(((int *)&g_effect_burst->shift[4])[i], &sine, &cosine);
        bright = (i & 2 ? sine : cosine) * 32.0f + 128.0f;
        {
            int shade = (int)(bright > 2147483648.0f ? bright - 4294967296.0f : bright);
            uv[i] = 32;
            uv[i + 1] = shade << 16 | 48;
        }
    }
    render_fill_polygon(FLASH_CORNERS, g_burst_flash_polygon_points, uv, SC_LIST_OPAQUE, 0);
}
