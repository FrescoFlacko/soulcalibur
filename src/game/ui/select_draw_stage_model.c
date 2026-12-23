/* @unit 8c0e6e60-8c0e7940 -round=zero -speed */
#include <umachine.h>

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
extern void render_submit_color_strip(void *p, unsigned int *color, int n, int list, unsigned int a, unsigned int b, unsigned int c);
extern void menu_draw_triangle_marker(void *p, float size, unsigned int color, int tex);
extern void text_printf_centered(float x, float y, char *fmt, ...);

void select_draw_stage_model(StagePreview *s)
{
    float outer[40][3];
    float mid[40][3];
    float inner[40][3];
    float c_top[3];
    float c_bot[3];
    float p2[2][3];
    RingPoly *poly;
    int inf_bits;
    float *pinf;
    Vec2 *pt;

    poly = s->poly;
    pt = poly->pt;
    inf_bits = 0x7F800000;
    pinf = (float *)&inf_bits;

    {
        float in[4];
        float out[4];
        Matrix mat;
        int i;

        math_mtx_rot_zyx_inverse(&mat, s->rx, s->ry, s->rz);
        mat.m[3][0] = 0.0f;
        mat.m[3][1] = 0.0f;
        mat.m[3][2] = 0.0f;
        ld_ext(mat.m);

        in[3] = 0.0f;
        in[0] = s->ox * s->scale;
        in[1] = s->oy * s->scale;
        in[2] = 0.0f;
        ftrv(in, out);

        mat.m[3][0] = out[0];
        mat.m[3][1] = out[1];
        mat.m[3][2] = out[2] + s->z_off;
        ld_ext(mat.m);

        in[3] = 1.0f;
        in[0] = in[1] = in[2] = 0.0f;
        ftrv(in, out);
        if (out[2] > 0.0f) {
            float k;
            c_top[2] = 1.0f / out[2];
            k = c_top[2] * 756.0f;
            c_top[0] = s->cx + out[0] * k;
            c_top[1] = s->cy + out[1] * k;
        } else {
            c_top[0] = *pinf;
            c_top[1] = *pinf;
            c_top[2] = *pinf;
        }

        in[2] = s->height * s->scale;
        ftrv(in, out);
        if (out[2] > 0.0f) {
            float k;
            c_bot[2] = 1.0f / out[2];
            k = c_bot[2] * 756.0f;
            c_bot[0] = s->cx + out[0] * k;
            c_bot[1] = s->cy + out[1] * k;
        } else {
            c_bot[0] = *pinf;
            c_bot[1] = *pinf;
            c_bot[2] = *pinf;
        }

        if (0) /* SHC regalloc barrier */ { s->ox = c_bot[0]; s->ox = c_top[0]; s->ox = *pinf; }
        if (s->mode) {
            for (i = 0; i < 2; i++) {
                in[0] = s->pos[i].x * s->scale;
                in[1] = s->pos[i].z * s->scale;
                in[2] = s->height * s->scale;
                ftrv(in, out);
                if (out[2] > 0.0f) {
                    float k;
                    p2[i][2] = 1.0f / out[2];
                    k = p2[i][2] * 756.0f;
                    p2[i][0] = s->cx + out[0] * k;
                    p2[i][1] = s->cy + out[1] * k;
                } else {
                    p2[i][0] = *pinf;
                    p2[i][1] = *pinf;
                    p2[i][2] = *pinf;
                }
            }
        }

        for (i = 0; i < poly->count; i++, pt++) {
            in[0] = pt->x * s->scale;
            in[1] = pt->y * s->scale;
            in[2] = 0.0f;
            ftrv(in, out);
            if (out[2] > 0.0f) {
                float k;
                outer[i][2] = 1.0f / out[2];
                k = outer[i][2] * 756.0f;
                outer[i][0] = s->cx + out[0] * k;
                outer[i][1] = s->cy + out[1] * k;
            } else {
                outer[i][0] = *pinf;
                outer[i][1] = *pinf;
                outer[i][2] = *pinf;
            }

            in[2] = s->height * s->scale;
            ftrv(in, out);
            if (out[2] > 0.0f) {
                float k;
                mid[i][2] = 1.0f / out[2];
                k = mid[i][2] * 756.0f;
                mid[i][0] = s->cx + out[0] * k;
                mid[i][1] = s->cy + out[1] * k;
            } else {
                mid[i][0] = *pinf;
                mid[i][1] = *pinf;
                mid[i][2] = *pinf;
            }

            in[0] = pt->x * s->scale * 0.85f;
            in[1] = pt->y * s->scale * 0.85f;
            ftrv(in, out);
            if (out[2] > 0.0f) {
                float k;
                inner[i][2] = 1.0f / out[2];
                k = inner[i][2] * 756.0f;
                inner[i][0] = s->cx + out[0] * k;
                inner[i][1] = s->cy + out[1] * k;
            } else {
                inner[i][0] = *pinf;
                inner[i][1] = *pinf;
                inner[i][2] = *pinf;
            }
        }
    }

    {
        Vec4 v[8];
        Color colors[10];
        int i;

        colors[0].w = 0xFF000000;
        colors[1].w = colors[2].w = g_stage_model_colors[s->color_idx][0];
        colors[3].w = colors[4].w = g_stage_model_colors[s->color_idx][1];
        colors[5].w = colors[6].w = g_stage_model_colors[s->color_idx][2];
        colors[7].w = colors[8].w = g_stage_model_colors[s->color_idx][3];
        colors[9].w = g_stage_model_colors[s->color_idx][4];

        for (i = 0; i < 10; i++) {
            Color *q = &colors[i];
            q->c.r = (float)q->c.r * s->bright;
            q->c.g = (float)q->c.g * s->bright;
            q->c.b = (float)q->c.b * s->bright;
        }

        v[0].x = c_top[0];
        v[0].y = c_top[1];
        v[0].z = s->z_base + c_top[2] * s->z_scale;
        v[7].x = c_bot[0];
        v[7].y = c_bot[1];
        v[7].z = s->z_base + c_bot[2] * s->z_scale;

        for (i = 0; i < poly->count; i++) {
            int j = (i + 1) % poly->count;
            v[1].x = outer[i][0];
            v[1].y = outer[i][1];
            v[1].z = s->z_base + outer[i][2] * s->z_scale;
            v[2].x = outer[j][0];
            v[2].y = outer[j][1];
            v[2].z = s->z_base + outer[j][2] * s->z_scale;
            v[3].x = mid[i][0];
            v[3].y = mid[i][1];
            v[3].z = s->z_base + mid[i][2] * s->z_scale;
            v[4].x = mid[j][0];
            v[4].y = mid[j][1];
            v[4].z = s->z_base + mid[j][2] * s->z_scale;
            v[5].x = inner[i][0];
            v[5].y = inner[i][1];
            v[5].z = s->z_base + inner[i][2] * s->z_scale;
            v[6].x = inner[j][0];
            v[6].y = inner[j][1];
            v[6].z = s->z_base + inner[j][2] * s->z_scale;
            render_submit_color_strip(&v[1], &colors[1].w, 6, 0, 0x80880002, 0xC8000000, 0x20800000);
            render_submit_color_strip(&v[5], &colors[7].w, 3, 0, 0x80880002, 0xC8000000, 0x20800000);
        }

        if (s->mode) {
            float dy;
            if (s->mode == 2)
                dy = s->scale * 15.0f;
            else
                dy = -(s->scale * 15.0f);

            v[0].x = p2[0][0];
            v[0].y = p2[0][1];
            v[0].z = s->z_base + 100.0f;
            menu_draw_triangle_marker(&v[0], 12.0f, 0xFF000000, 0);
            v[0].z = s->z_base + 200.0f;
            menu_draw_triangle_marker(&v[0], 9.0f, 0xFFE0E000, 0);

            colors[0].w = colors[1].w = colors[2].w = 0xA0F0F000;
            v[1].x = s->cx + -40.0f;
            v[1].y = s->cy + dy;
            v[1].z = v[0].z;
            v[2].x = s->cx + -30.0f;
            v[2].y = s->cy + dy;
            v[2].z = v[0].z;
            render_submit_color_strip(v, (unsigned int *)colors, 3, 2, 0x80880002, 0xC8000000, 0x949000C0);
            text_printf_centered(s->cx + -35.0f, v[1].y + -15.0f, g_select_stage_marker_1p_fmt, 255, 6, v[0].z + 100.0f);

            v[0].x = p2[1][0];
            v[0].y = p2[1][1];
            v[0].z = s->z_base + 100.0f;
            menu_draw_triangle_marker(&v[0], 12.0f, 0xFF000000, 0);
            v[0].z = s->z_base + 200.0f;
            menu_draw_triangle_marker(&v[0], 9.0f, 0xFF00E000, 0);

            colors[0].w = colors[1].w = colors[2].w = 0xA000F000;
            v[1].x = s->cx + 40.0f;
            v[1].y = s->cy + dy + 10.0f;
            v[1].z = v[0].z;
            v[2].x = s->cx + 30.0f;
            v[2].y = s->cy + dy + 10.0f;
            v[2].z = v[0].z;
            render_submit_color_strip(v, (unsigned int *)colors, 3, 2, 0x80880002, 0xC8000000, 0x949000C0);
            text_printf_centered(s->cx + 35.0f, v[1].y + -5.0f, g_select_stage_marker_2p_fmt, 255, 4, v[0].z + 100.0f);
            if (0) /* SHC regalloc barrier */ { menu_draw_triangle_marker(colors, 9.0f, 0, 0); menu_draw_triangle_marker(0, 9.0f, 0, 0); menu_draw_triangle_marker(0, 12.0f, 0, 0); menu_draw_triangle_marker(0, 100.0f, 0, 0); }
        }
        if (0) /* SHC regalloc barrier */ { *(unsigned int *)0x1c000 = 0xC8000000; *(unsigned int *)0x1c004 = 0x80880002; *(int *)65561 = 131103; *(int *)65561 = 131103; *(int *)65561 = 131103; *(int *)65561 = 131103; *(int *)65561 = 131103; *(int *)65561 = 131103; *(int *)65561 = 135168; *(int *)65561 = 135168; }
    }
}
