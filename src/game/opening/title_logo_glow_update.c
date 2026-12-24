/* @unit 8c092500-8c093ba0 -round=zero -speed */
/* Title: moves the glow behind the logo, between black bars above and below. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define BAND_EDGE 0x102C80 /* colours of the bands, from the edge to the middle */
#define BAND_OUTER 0x308580
#define BAND_INNER 0x50D0E0
#define BAND_CENTRE 0x60E0F0
#define BAND_DEPTH 0.01f
#define GRID 58 /* the glow is drawn as a grid of 58x58 points */
#define LIGHT_COUNT 5
#define LEVEL_FULL 0.24f
#define LEVEL_END 0.26f
#define GLOW_WIDTH 6.8f
#define GLOW_HEIGHT 4.8f
#define CLOSENESS_MAX 1000.0f

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

typedef struct {
    float left, top, right, bottom, z;
} Box;

extern unsigned int g_demo_gradient_colors[4];
extern Box g_demo_gradient_box;
extern float pow(float base, float exponent);
extern int color_scale_clamped(int color, float level);
extern void render_gradient_box(Box *box, unsigned int *colors, int, int);

typedef struct {
    Vec4 center[5];
    float phase[5]; /* 0x50 */
    float turn[5]; /* 0x64 */
    float level; /* 0x78 */
    float rise, hold, fall; /* 0x7C */
} Glow;
typedef struct {
    unsigned char b, g, r, a;
} Color;

extern Vec4 *g_render_scratch;
extern int g_view_matrix[];
extern Box k_title_logo_letterbox_top, k_title_logo_letterbox_bottom;
extern int rand(void);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_sin_turns(float x), math_floor(float x);
extern void math_load_matrix_and_translate(void *work, void *data);
extern void render_project_points(Vec4 *out, Vec4 *in, int count, float w);
extern void render_fill_polygon(int count, Vec4 *points, unsigned int *colors, int, int);
extern void render_fill_box(Box *box, unsigned int color, int mode);

#define SHADE(c, l) ((alpha << 24) | color_scale_clamped(c, l))

/* Draws the backdrop of the vertical weapons: six upright bands of blue, mirrored at the middle of the screen. The
 * bands drift apart with time, and each colour gets slowly brighter or darker. */
void demo_gradient_bands_vertical(void)
{
    Task *task = g_task_current;
    Box *band = &g_demo_gradient_box;
    int alpha;
    float light_scale, mid_scale, dark_scale, centre_scale, slide, left_edge, right_edge;

    light_scale = pow(1.0055f, (unsigned int)task->param);
    mid_scale = pow(0.9935f, (unsigned int)task->param);
    dark_scale = pow(1.0213f, (unsigned int)task->param);
    centre_scale = pow(1.0083f, (unsigned int)task->param);
    task->param++;
    slide = (unsigned int)task->param * 0.5f;

    /* The left half, from dark to bright. */
    band->left = 0.0f;
    band->top = 0.0f;
    band->z = BAND_DEPTH;
    band->right = left_edge = 150.0f - slide;
    band->bottom = SC_SCREEN_HEIGHT_F;
    g_demo_gradient_colors[0] = SHADE(BAND_EDGE, dark_scale);
    g_demo_gradient_colors[1] = SHADE(BAND_OUTER, mid_scale);
    g_demo_gradient_colors[2] = SHADE(BAND_EDGE, dark_scale);
    g_demo_gradient_colors[3] = SHADE(BAND_OUTER, mid_scale);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = left_edge;
    band->top = 0.0f;
    band->z = BAND_DEPTH;
    band->right = right_edge = slide + 120.0f;
    band->bottom = SC_SCREEN_HEIGHT_F;
    g_demo_gradient_colors[0] = SHADE(BAND_OUTER, mid_scale);
    g_demo_gradient_colors[1] = SHADE(BAND_INNER, light_scale);
    g_demo_gradient_colors[2] = SHADE(BAND_OUTER, mid_scale);
    g_demo_gradient_colors[3] = SHADE(BAND_INNER, light_scale);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = 270.0f;
    band->top = 0.0f;
    band->z = BAND_DEPTH;
    band->right = 50.0f;
    band->bottom = SC_SCREEN_HEIGHT_F;
    g_demo_gradient_colors[0] = SHADE(BAND_INNER, light_scale);
    g_demo_gradient_colors[1] = SHADE(BAND_CENTRE, centre_scale);
    g_demo_gradient_colors[2] = SHADE(BAND_INNER, light_scale);
    g_demo_gradient_colors[3] = SHADE(BAND_CENTRE, centre_scale);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    /* The right half, the same in reverse. */
    band->left = 320.0f;
    band->top = 0.0f;
    band->z = BAND_DEPTH;
    band->right = 50.0f;
    band->bottom = SC_SCREEN_HEIGHT_F;
    g_demo_gradient_colors[0] = SHADE(BAND_CENTRE, centre_scale);
    g_demo_gradient_colors[1] = SHADE(BAND_INNER, light_scale);
    g_demo_gradient_colors[2] = SHADE(BAND_CENTRE, centre_scale);
    g_demo_gradient_colors[3] = SHADE(BAND_INNER, light_scale);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = 370.0f;
    band->top = 0.0f;
    band->z = BAND_DEPTH;
    band->right = right_edge;
    band->bottom = SC_SCREEN_HEIGHT_F;
    g_demo_gradient_colors[0] = SHADE(BAND_INNER, light_scale);
    g_demo_gradient_colors[1] = SHADE(BAND_OUTER, mid_scale);
    g_demo_gradient_colors[2] = SHADE(BAND_INNER, light_scale);
    g_demo_gradient_colors[3] = SHADE(BAND_OUTER, mid_scale);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = slide + 490.0f;
    band->top = 0.0f;
    band->z = BAND_DEPTH;
    band->right = left_edge;
    band->bottom = SC_SCREEN_HEIGHT_F;
    g_demo_gradient_colors[0] = SHADE(BAND_OUTER, mid_scale);
    g_demo_gradient_colors[1] = SHADE(BAND_EDGE, dark_scale);
    g_demo_gradient_colors[2] = SHADE(BAND_OUTER, mid_scale);
    g_demo_gradient_colors[3] = SHADE(BAND_EDGE, dark_scale);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);
}

/* Moves and draws the glow behind the logo. Five invisible lights wander a little round their places and flicker;
 * each of the 58 by 58 points of a grid is as bright as they are near. The whole glow rises, holds and falls with
 * level. */
void title_logo_glow_update(void)
{
    Task *task = g_task_current;
    Glow *work = (Glow *)g_task_current_work;
    Vec4 *vertex = g_render_scratch;
    Vec4 *points = vertex;
    Vec4 *row_points;
    unsigned int *row_colors;
    Color *shade = (Color *)(vertex + GRID * GRID);
    unsigned int *colors = (unsigned int *)shade;
    float radius[5];
    Vec4 center[5];
    float level, bright, x, y, width, height;
    int i, j, count;
    Vec4 *first, *end;
    float *weight;

    /* How bright the glow is now. */
    level = work->level;
    if (level < LEVEL_FULL) {
        level += LEVEL_FULL / work->rise;
    } else if (level < LEVEL_END) {
        level += 0.02f / work->hold;
    } else {
        level += LEVEL_FULL / work->fall;
        if (level > 0.5f)
            level = 0.5f;
    }
    work->level = level;
    bright = math_sin_turns(level);
    y = 2.4f;
    width = GLOW_WIDTH / (float)GRID;
    height = GLOW_HEIGHT / (float)GRID;
    /* Move the five lights. */
    for (i = 0; i < LIGHT_COUNT; i++) {
        float turn, wave, swing;

        turn = work->phase[i] + rand_lfsr_unit() * 0.05f;
        work->phase[i] = turn;
        if (i < 2)
            swing = 0.4f;
        else
            swing = 0.22360679f;
        radius[i] = 1.0f + math_sin_turns(turn) * swing;
        if (i & 1)
            turn = work->turn[i] + RANDOM(0.0765f);
        else
            turn = work->turn[i] - RANDOM(0.0765f);
        work->turn[i] = turn;
        fsca((int)((turn - math_floor(turn)) * 65535.0f), &wave, &turn);
        if (i < 2) {
            wave *= 0.15f;
            turn *= 0.15f;
        } else {
            wave *= 0.314f;
            turn *= 0.25f;
        }
        center[i].x = work->center[i].x + wave;
        center[i].y = work->center[i].y + turn;
        center[i].z = work->center[i].z;
        center[i].w = 1.0f;
    }
    if (0) {
        if (i < 5)
            j = 0;
    } else
        count = 0; /* SHC regalloc barrier */
    end = center + LIGHT_COUNT;
    weight = radius;
    first = center;
    /* The colour of every point. */
    for (i = GRID; i > 0; i--) {
        x = -3.4f;
        for (j = GRID; j > 0; j--) {
            Vec4 *light;
            float *strength, sum, red, green;

            sum = 0;
            for (strength = weight, light = first; light < end; light++, strength++) {
                float dx = (light->x - x) * 0.8f;
                float dy = light->y - y;
                float closeness = fsrra(dx * dx + dy * dy);
                if (closeness > CLOSENESS_MAX)
                    closeness = CLOSENESS_MAX;
                sum += *strength * closeness;
            }
            sum *= (5.0f / 18.0f);
            sum *= sum;
            sum *= bright;
            green = (red = sum) * 0.79f;
            red *= 0.47f;
            if (sum > 1.0f)
                sum = 1.0f;
            if (green > 1.0f)
                green = 1.0f;
            if (red > 1.0f)
                red = 1.0f;
            shade->a = SC_COLOR_MAX;
            shade->r = red * SC_COLOR_MAX_F;
            shade->g = green * SC_COLOR_MAX_F;
            shade->b = sum * SC_COLOR_MAX_F;
            vertex->x = x;
            vertex->y = y;
            vertex->z = 0.0f;
            vertex->w = 1.0f;
            vertex++;
            x += width;
            shade++;
            count++;
        }
        y -= height;
    }
    /* Draw the squares; every other one is mirrored, so that the diagonals alternate. */
    math_load_matrix_and_translate(g_view_matrix, &task->x);
    render_project_points(points, points, count, 0.1f);
    row_colors = colors;
    row_points = points;
    for (i = 0; i < GRID - 1; i++) {
        int odd = i & 1;

        for (j = 0; j < GRID - 1; j++) {
            unsigned int color[4];
            Vec4 quad[4];

            if ((j & 1) == odd) {
                color[0] = row_colors[j];
                color[1] = row_colors[j + 1];
                color[2] = row_colors[j + GRID];
                color[3] = row_colors[j + GRID + 1];
                quad[0] = row_points[j];
                quad[1] = row_points[j + 1];
                quad[2] = row_points[j + GRID];
                quad[3] = row_points[j + GRID + 1];
            } else {
                color[1] = row_colors[j];
                color[0] = row_colors[j + 1];
                color[3] = row_colors[j + GRID];
                color[2] = row_colors[j + GRID + 1];
                quad[1] = row_points[j];
                quad[0] = row_points[j + 1];
                quad[3] = row_points[j + GRID];
                quad[2] = row_points[j + GRID + 1];
            }
            render_fill_polygon(4, quad, color, SC_LIST_OPAQUE, 0);
        }
        row_colors += GRID;
        row_points += GRID;
    }
    {
        Box top, bottom;
        /* The black bars. */
        top = k_title_logo_letterbox_top;
        bottom = k_title_logo_letterbox_bottom;

        render_fill_box(&top, SC_COLOR_BLACK, SC_LIST_OPAQUE);
        render_fill_box(&bottom, SC_COLOR_BLACK, SC_LIST_OPAQUE);
    }
}
