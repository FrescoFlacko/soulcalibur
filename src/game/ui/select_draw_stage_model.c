/* @unit 8c0e6e60-8c0e7940 -round=zero -speed */
/* Character select: the turning model of a stage, with a marker for each player. */
#include <umachine.h>
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y;
} Vec2;

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct {
    float m[4][4];
} Matrix;

typedef struct {
    int count;
    Vec2 pt[1];
} RingPoly;

typedef struct {
    RingPoly *poly;
    float scale;
    float ox;
    float oy;
    float z_off;
    float rx;
    float ry;
    float rz;
    float cx;
    float cy;
    float z_base;
    float z_scale;
    float height;
    float bright;
    int color_idx;
    int mode;
    Vec4 pos[2];
} StagePreview;

typedef union {
    unsigned int w;
    struct {
        unsigned char b, g, r, a;
    } c;
} Color;

typedef struct {
    Vec4 p[8];
} VertBuf;

extern unsigned int g_stage_model_colors[][5];
extern char g_select_stage_marker_1p_fmt[];
extern char g_select_stage_marker_2p_fmt[];

extern void math_mtx_rot_zyx_inverse(void *m, float rx, float ry, float rz);
extern void render_submit_color_strip(void *p, unsigned int *color, int n, int list, unsigned int a,
                                      unsigned int b, unsigned int c);
extern void menu_draw_triangle_marker(void *p, float size, unsigned int color, int tex);
extern void text_printf_centered(float x, float y, char *fmt, ...);

/* Draws the small turning model of a stage: a ring with a rim, seen from above, in the colours of the stage.
 * s->mode 1 or 2 adds the starting places of both players, joined by a line to 1P and 2P.
 *
 * Each corner of the outline is projected three times: at the upper edge (outer), at the lower edge (mid), and 15
 * percent further in (inner). A point behind the camera goes to infinity. */
void select_draw_stage_model(StagePreview *preview)
{
    float outer[40][3];
    float mid[40][3];
    float inner[40][3];
    float top_center[3];
    float bottom_center[3];
    float players[2][3];
    RingPoly *poly;
    int infinity_bits;
    float *infinity;
    Vec2 *corner;

    poly = preview->poly;
    corner = poly->pt;
    infinity_bits = 0x7F800000;
    infinity = (float *)&infinity_bits;

    {
        float model_pos[4];
        float out[4];
        Matrix matrix;
        int i;

        /* Turn about the middle of the stage. */
        math_mtx_rot_zyx_inverse(&matrix, preview->rx, preview->ry, preview->rz);
        matrix.m[3][0] = 0.0f;
        matrix.m[3][1] = 0.0f;
        matrix.m[3][2] = 0.0f;
        ld_ext(matrix.m);

        model_pos[3] = 0.0f;
        model_pos[0] = preview->ox * preview->scale;
        model_pos[1] = preview->oy * preview->scale;
        model_pos[2] = 0.0f;
        ftrv(model_pos, out);

        matrix.m[3][0] = out[0];
        matrix.m[3][1] = out[1];
        matrix.m[3][2] = out[2] + preview->z_off;
        ld_ext(matrix.m);

        /* The centre at both heights, then the players. */
        model_pos[3] = 1.0f;
        model_pos[0] = model_pos[1] = model_pos[2] = 0.0f;
        ftrv(model_pos, out);
        if (out[2] > 0.0f) {
            float k;
            top_center[2] = 1.0f / out[2];
            k = top_center[2] * 756.0f;
            top_center[0] = preview->cx + out[0] * k;
            top_center[1] = preview->cy + out[1] * k;
        } else {
            top_center[0] = *infinity;
            top_center[1] = *infinity;
            top_center[2] = *infinity;
        }

        model_pos[2] = preview->height * preview->scale;
        ftrv(model_pos, out);
        if (out[2] > 0.0f) {
            float k;
            bottom_center[2] = 1.0f / out[2];
            k = bottom_center[2] * 756.0f;
            bottom_center[0] = preview->cx + out[0] * k;
            bottom_center[1] = preview->cy + out[1] * k;
        } else {
            bottom_center[0] = *infinity;
            bottom_center[1] = *infinity;
            bottom_center[2] = *infinity;
        }

        if (0) /* SHC regalloc barrier */ {
            preview->ox = bottom_center[0];
            preview->ox = top_center[0];
            preview->ox = *infinity;
        }
        if (preview->mode) {
            for (i = 0; i < 2; i++) {
                model_pos[0] = preview->pos[i].x * preview->scale;
                model_pos[1] = preview->pos[i].z * preview->scale;
                model_pos[2] = preview->height * preview->scale;
                ftrv(model_pos, out);
                if (out[2] > 0.0f) {
                    float k;
                    players[i][2] = 1.0f / out[2];
                    k = players[i][2] * 756.0f;
                    players[i][0] = preview->cx + out[0] * k;
                    players[i][1] = preview->cy + out[1] * k;
                } else {
                    players[i][0] = *infinity;
                    players[i][1] = *infinity;
                    players[i][2] = *infinity;
                }
            }
        }

        for (i = 0; i < poly->count; i++, corner++) {
            /* The corners of the ring. */
            model_pos[0] = corner->x * preview->scale;
            model_pos[1] = corner->y * preview->scale;
            model_pos[2] = 0.0f;
            ftrv(model_pos, out);
            if (out[2] > 0.0f) {
                float k;
                outer[i][2] = 1.0f / out[2];
                k = outer[i][2] * 756.0f;
                outer[i][0] = preview->cx + out[0] * k;
                outer[i][1] = preview->cy + out[1] * k;
            } else {
                outer[i][0] = *infinity;
                outer[i][1] = *infinity;
                outer[i][2] = *infinity;
            }

            model_pos[2] = preview->height * preview->scale;
            ftrv(model_pos, out);
            if (out[2] > 0.0f) {
                float k;
                mid[i][2] = 1.0f / out[2];
                k = mid[i][2] * 756.0f;
                mid[i][0] = preview->cx + out[0] * k;
                mid[i][1] = preview->cy + out[1] * k;
            } else {
                mid[i][0] = *infinity;
                mid[i][1] = *infinity;
                mid[i][2] = *infinity;
            }

            model_pos[0] = corner->x * preview->scale * 0.85f;
            model_pos[1] = corner->y * preview->scale * 0.85f;
            ftrv(model_pos, out);
            if (out[2] > 0.0f) {
                float k;
                inner[i][2] = 1.0f / out[2];
                k = inner[i][2] * 756.0f;
                inner[i][0] = preview->cx + out[0] * k;
                inner[i][1] = preview->cy + out[1] * k;
            } else {
                inner[i][0] = *infinity;
                inner[i][1] = *infinity;
                inner[i][2] = *infinity;
            }
        }
    }

    {
        Vec4 v[8];
        Color colors[10];
        int i;

        /* The colours, made darker or brighter as a whole. */
        colors[0].w = SC_COLOR_BLACK;
        colors[1].w = colors[2].w = g_stage_model_colors[preview->color_idx][0];
        colors[3].w = colors[4].w = g_stage_model_colors[preview->color_idx][1];
        colors[5].w = colors[6].w = g_stage_model_colors[preview->color_idx][2];
        colors[7].w = colors[8].w = g_stage_model_colors[preview->color_idx][3];
        colors[9].w = g_stage_model_colors[preview->color_idx][4];

        for (i = 0; i < 10; i++) {
            Color *color = &colors[i];
            color->c.r = (float)color->c.r * preview->bright;
            color->c.g = (float)color->c.g * preview->bright;
            color->c.b = (float)color->c.b * preview->bright;
        }

        v[0].x = top_center[0];
        v[0].y = top_center[1];
        v[0].z = preview->z_base + top_center[2] * preview->z_scale;
        v[7].x = bottom_center[0];
        v[7].y = bottom_center[1];
        v[7].z = preview->z_base + bottom_center[2] * preview->z_scale;

        for (i = 0; i < poly->count; i++) {
            /* One side of the ring after the other: rim, floor and a wedge to the centre. */
            int j = (i + 1) % poly->count;
            v[1].x = outer[i][0];
            v[1].y = outer[i][1];
            v[1].z = preview->z_base + outer[i][2] * preview->z_scale;
            v[2].x = outer[j][0];
            v[2].y = outer[j][1];
            v[2].z = preview->z_base + outer[j][2] * preview->z_scale;
            v[3].x = mid[i][0];
            v[3].y = mid[i][1];
            v[3].z = preview->z_base + mid[i][2] * preview->z_scale;
            v[4].x = mid[j][0];
            v[4].y = mid[j][1];
            v[4].z = preview->z_base + mid[j][2] * preview->z_scale;
            v[5].x = inner[i][0];
            v[5].y = inner[i][1];
            v[5].z = preview->z_base + inner[i][2] * preview->z_scale;
            v[6].x = inner[j][0];
            v[6].y = inner[j][1];
            v[6].z = preview->z_base + inner[j][2] * preview->z_scale;
            render_submit_color_strip(&v[1], &colors[1].w, 6, 0, SC_PCW_COLOR_STRIP,
                                      SC_ISP_DEPTH_GEQUAL, SC_TSP_OPAQUE_COLOR);
            render_submit_color_strip(&v[5], &colors[7].w, 3, 0, SC_PCW_COLOR_STRIP,
                                      SC_ISP_DEPTH_GEQUAL, SC_TSP_OPAQUE_COLOR);
        }

        if (preview->mode) {
            float dy;
            if (preview->mode == 2)
                dy = preview->scale * 15.0f;
            else
                dy = -(preview->scale * 15.0f);

            /* 1P: a triangle at the place and a line to the label. */
            v[0].x = players[0][0];
            v[0].y = players[0][1];
            v[0].z = preview->z_base + 100.0f;
            menu_draw_triangle_marker(&v[0], 12.0f, SC_COLOR_BLACK, 0);
            v[0].z = preview->z_base + 200.0f;
            menu_draw_triangle_marker(&v[0], 9.0f, 0xFFE0E000, 0);

            colors[0].w = colors[1].w = colors[2].w = 0xA0F0F000;
            v[1].x = preview->cx + -40.0f;
            v[1].y = preview->cy + dy;
            v[1].z = v[0].z;
            v[2].x = preview->cx + -30.0f;
            v[2].y = preview->cy + dy;
            v[2].z = v[0].z;
            render_submit_color_strip(v, (unsigned int *)colors, 3, 2, SC_PCW_COLOR_STRIP,
                                      SC_ISP_DEPTH_GEQUAL, SC_TSP_ALPHA_COLOR);
            text_printf_centered(preview->cx + -35.0f, v[1].y + -15.0f,
                                 g_select_stage_marker_1p_fmt, 255, 6, v[0].z + 100.0f);

            /* 2P. */
            v[0].x = players[1][0];
            v[0].y = players[1][1];
            v[0].z = preview->z_base + 100.0f;
            menu_draw_triangle_marker(&v[0], 12.0f, SC_COLOR_BLACK, 0);
            v[0].z = preview->z_base + 200.0f;
            menu_draw_triangle_marker(&v[0], 9.0f, 0xFF00E000, 0);

            colors[0].w = colors[1].w = colors[2].w = 0xA000F000;
            v[1].x = preview->cx + 40.0f;
            v[1].y = preview->cy + dy + 10.0f;
            v[1].z = v[0].z;
            v[2].x = preview->cx + 30.0f;
            v[2].y = preview->cy + dy + 10.0f;
            v[2].z = v[0].z;
            render_submit_color_strip(v, (unsigned int *)colors, 3, 2, SC_PCW_COLOR_STRIP,
                                      SC_ISP_DEPTH_GEQUAL, SC_TSP_ALPHA_COLOR);
            text_printf_centered(preview->cx + 35.0f, v[1].y + -5.0f, g_select_stage_marker_2p_fmt,
                                 255, 4, v[0].z + 100.0f);
            if (0) /* SHC regalloc barrier */ {
                menu_draw_triangle_marker(colors, 9.0f, 0, 0);
                menu_draw_triangle_marker(0, 9.0f, 0, 0);
                menu_draw_triangle_marker(0, 12.0f, 0, 0);
                menu_draw_triangle_marker(0, 100.0f, 0, 0);
            }
        }
        if (0) /* SHC regalloc barrier */ {
            *(unsigned int *)0x1c000 = 0xC8000000;
            *(unsigned int *)0x1c004 = 0x80880002;
            *(int *)65561 = 131103;
            *(int *)65561 = 131103;
            *(int *)65561 = 131103;
            *(int *)65561 = 131103;
            *(int *)65561 = 131103;
            *(int *)65561 = 131103;
            *(int *)65561 = 135168;
            *(int *)65561 = 135168;
        }
    }
}
