/* @unit 8c092500-8c093ba0 -round=zero -speed */
#include "game/opening_scene.h"

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

typedef struct { float left, top, right, bottom, z; } Box;

extern unsigned int g_demo_gradient_colors[4];
extern Box g_demo_gradient_box;
extern float pow(float base, float exponent);
extern int color_scale_clamped(int color, float level);
extern void render_gradient_box(Box *box, unsigned int *colors, int, int);

typedef struct {
    Vec4 center[5];
    float phase[5];                 /* 0x50 */
    float turn[5];                  /* 0x64 */
    float level;                    /* 0x78 */
    float rise, hold, fall;         /* 0x7C */
} Glow;
typedef struct { unsigned char b, g, r, a; } Color;

extern Vec4 *g_render_scratch;
extern int g_view_matrix[];
extern Box k_title_logo_letterbox_top, k_title_logo_letterbox_bottom;
extern int rand(void);
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
extern float math_sin_turns(float x), math_floor(float x);
extern void math_load_matrix_and_translate(void *work, void *data);
extern void render_project_points(Vec4 *out, Vec4 *in, int count, float w);
extern void render_fill_polygon(int count, Vec4 *points, unsigned int *colors, int, int);
extern void render_fill_box(Box *box, unsigned int color, int mode);

#define SHADE(c,l) ((alpha << 24) | color_scale_clamped(c,l))
void demo_gradient_bands_vertical(void)
{
    Task *task = g_task_current;
    Box *band = &g_demo_gradient_box;
    int alpha;
    float p1, p2, p3, p4, slide, y1, y2;

    p1 = pow(1.0055f, (unsigned int)task->param);
    p2 = pow(0.9935f, (unsigned int)task->param);
    p3 = pow(1.0213f, (unsigned int)task->param);
    p4 = pow(1.0083f, (unsigned int)task->param);
    task->param++;
    slide = (unsigned int)task->param * 0.5f;

    band->left = 0.0f;
    band->top = 0.0f;
    band->z = 0.01f;
    band->right = y1 = 150.0f - slide;
    band->bottom = 480.0f;
    g_demo_gradient_colors[0] = SHADE(0x102C80, p3);
    g_demo_gradient_colors[1] = SHADE(0x308580, p2);
    g_demo_gradient_colors[2] = SHADE(0x102C80, p3);
    g_demo_gradient_colors[3] = SHADE(0x308580, p2);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = y1;
    band->top = 0.0f;
    band->z = 0.01f;
    band->right = y2 = slide + 120.0f;
    band->bottom = 480.0f;
    g_demo_gradient_colors[0] = SHADE(0x308580, p2);
    g_demo_gradient_colors[1] = SHADE(0x50D0E0, p1);
    g_demo_gradient_colors[2] = SHADE(0x308580, p2);
    g_demo_gradient_colors[3] = SHADE(0x50D0E0, p1);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = 270.0f;
    band->top = 0.0f;
    band->z = 0.01f;
    band->right = 50.0f;
    band->bottom = 480.0f;
    g_demo_gradient_colors[0] = SHADE(0x50D0E0, p1);
    g_demo_gradient_colors[1] = SHADE(0x60E0F0, p4);
    g_demo_gradient_colors[2] = SHADE(0x50D0E0, p1);
    g_demo_gradient_colors[3] = SHADE(0x60E0F0, p4);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = 320.0f;
    band->top = 0.0f;
    band->z = 0.01f;
    band->right = 50.0f;
    band->bottom = 480.0f;
    g_demo_gradient_colors[0] = SHADE(0x60E0F0, p4);
    g_demo_gradient_colors[1] = SHADE(0x50D0E0, p1);
    g_demo_gradient_colors[2] = SHADE(0x60E0F0, p4);
    g_demo_gradient_colors[3] = SHADE(0x50D0E0, p1);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = 370.0f;
    band->top = 0.0f;
    band->z = 0.01f;
    band->right = y2;
    band->bottom = 480.0f;
    g_demo_gradient_colors[0] = SHADE(0x50D0E0, p1);
    g_demo_gradient_colors[1] = SHADE(0x308580, p2);
    g_demo_gradient_colors[2] = SHADE(0x50D0E0, p1);
    g_demo_gradient_colors[3] = SHADE(0x308580, p2);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = slide + 490.0f;
    band->top = 0.0f;
    band->z = 0.01f;
    band->right = y1;
    band->bottom = 480.0f;
    g_demo_gradient_colors[0] = SHADE(0x308580, p2);
    g_demo_gradient_colors[1] = SHADE(0x102C80, p3);
    g_demo_gradient_colors[2] = SHADE(0x308580, p2);
    g_demo_gradient_colors[3] = SHADE(0x102C80, p3);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);
}

void title_logo_glow_update(void)
{
    Task *task = g_task_current;
    Glow *work = (Glow *)g_task_current_work;
    Vec4 *vertex = g_render_scratch;
    Vec4 *points = vertex;
    Vec4 *v;
    unsigned int *c;
    Color *shade = (Color *)(vertex + 58 * 58);
    unsigned int *colors = (unsigned int *)shade;
    float radius[5];
    Vec4 center[5];
    float level, bright, x, y, width, height;
    int i, j, count;
    Vec4 *first, *end;
    float *weight;

    level = work->level;
    if (level < 0.24f) {
        level += 0.24f / work->rise;
    } else if (level < 0.26f) {
        level += 0.02f / work->hold;
    } else {
        level += 0.24f / work->fall;
        if (level > 0.5f) level = 0.5f;
    }
    work->level = level;
    bright = math_sin_turns(level);
    y = 2.4f; width = 6.8f / 58.0f; height = 4.8f / 58.0f;
    for (i = 0; i < 5; i++) {
        float turn, s, swing;

        turn = work->phase[i] + rand_lfsr_unit() * 0.05f;
        work->phase[i] = turn;
        if (i < 2) swing = 0.4f;
        else swing = 0.22360679f;
        radius[i] = 1.0f + math_sin_turns(turn) * swing;
        if (i & 1) turn = work->turn[i] + RANDOM(0.0765f);
        else turn = work->turn[i] - RANDOM(0.0765f);
        work->turn[i] = turn;
        fsca((int)((turn - math_floor(turn)) * 65535.0f), &s, &turn);
        if (i < 2) {
            s *= 0.15f;
            turn *= 0.15f;
        } else {
            s *= 0.314f;
            turn *= 0.25f;
        }
        center[i].x = work->center[i].x + s;
        center[i].y = work->center[i].y + turn;
        center[i].z = work->center[i].z;
        center[i].w = 1.0f;
    }
    if (0) { if (i < 5) j = 0; } else count = 0; /* SHC regalloc barrier */
    end = center + 5;
    weight = radius;
    first = center;
    for (i = 58; i > 0; i--) {
        x = -3.4f;
        for (j = 58; j > 0; j--) {
            Vec4 *p;
            float *q, sum, r, g;

            sum = 0;
            for (q = weight, p = first; p < end; p++, q++) {
                float dx = (p->x - x) * 0.8f;
                float dy = p->y - y;
                float d = fsrra(dx * dx + dy * dy);
                if (d > 1000.0f) d = 1000.0f;
                sum += *q * d;
            }
            sum *= (5.0f / 18.0f);
            sum *= sum;
            sum *= bright;
            g = (r = sum) * 0.79f; r *= 0.47f;
            if (sum > 1.0f) sum = 1.0f; if (g > 1.0f) g = 1.0f; if (r > 1.0f) r = 1.0f;
            shade->a = 255;
            shade->r = r * 255.0f;
            shade->g = g * 255.0f;
            shade->b = sum * 255.0f;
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
    math_load_matrix_and_translate(g_view_matrix, &task->x);
    render_project_points(points, points, count, 0.1f);
    c = colors;
    v = points;
    for (i = 0; i < 57; i++) {
        int odd = i & 1;

        for (j = 0; j < 57; j++) {
            unsigned int color[4];
            Vec4 quad[4];

            if ((j & 1) == odd) {
                color[0] = c[j];
                color[1] = c[j + 1];
                color[2] = c[j + 58];
                color[3] = c[j + 58 + 1];
                quad[0] = v[j];
                quad[1] = v[j + 1];
                quad[2] = v[j + 58];
                quad[3] = v[j + 58 + 1];
            } else {
                color[1] = c[j];
                color[0] = c[j + 1];
                color[3] = c[j + 58];
                color[2] = c[j + 58 + 1];
                quad[1] = v[j];
                quad[0] = v[j + 1];
                quad[3] = v[j + 58];
                quad[2] = v[j + 58 + 1];
            }
            render_fill_polygon(4, quad, color, 0, 0);
        }
        c += 58;
        v += 58;
    }
    {
        Box top, bottom;
        top = k_title_logo_letterbox_top;
        bottom = k_title_logo_letterbox_bottom;

        render_fill_box(&top, 0xFF000000, 0);
        render_fill_box(&bottom, 0xFF000000, 0);
    }
}
