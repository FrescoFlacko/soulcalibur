/* @unit 8c0f09c0-8c0f1ca0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    float x, y;
} Vec2;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef void (*DrawFunc)(Vec4 *v, unsigned int *color, int n);

extern float math_sin_turns(float a);
extern float math_cos_turns(float a);
extern float math_floor(float x);
extern void render_fill_box(Box *b, unsigned int color, int mode);
extern void render_submit_color_strip(Vec4 *v, unsigned int *color, int n, int list, unsigned int a, unsigned int b, unsigned int c);
extern void render_strip_opaque(Vec4 *v, unsigned int *color, int n);
extern void render_strip_opaque_clipped(Vec4 *v, unsigned int *color, int n);
extern void render_strip_translucent(Vec4 *v, unsigned int *color, int n);
extern void render_strip_translucent_clipped(Vec4 *v, unsigned int *color, int n);
extern void render_line_wide(Vec4 *a, Vec4 *b, unsigned int color, int mode, int n);

void menu_draw_rounded_outline(Box *b, float r, unsigned int color) {
    float x = math_floor(b->x);
    float y = math_floor(b->y);
    float w = math_floor(b->w);
    float h = math_floor(b->h);
    float x1 = r + x;
    float x2 = x + w - r;
    float x3 = w + x;
    float y1 = r + y;
    float y2 = y + h - r;
    float y3 = h + y;
    Box e;
    Vec4 q, p;
    int j;
    float a;
    float step;
    int i;
    float s;
    int n;
    float cx[4];
    float cy[4];

    e.x = x1;
    s = y;
    e.y = s - 0.5f;
    e.z = b->z;
    e.w = x2 - x1;
    e.h = 2.0f;
    render_fill_box(&e, color, 0);
    e.y = y3;
    render_fill_box(&e, color, 0);
    s = x;
    e.x = s - 0.5f;
    e.y = y1;
    e.w = 2.0f;
    e.h = y2 - y1;
    render_fill_box(&e, color, 0);
    e.x = x3;
    render_fill_box(&e, color, 0);
    n = 6;
    step = 0.25f / n;
    a = 0.0f;

    cx[0] = cx[3] = x2;
    cx[1] = cx[2] = x1;
    cy[0] = cy[1] = y2;
    cy[2] = cy[3] = y1;
    q.z = p.z = b->z;
    for (i = 0; i < 4; i++) {
        p.x = cx[i] + r * math_cos_turns(a);
        p.y = cy[i] + r * math_sin_turns(a);
        for (j = 0; j < n; j++) {
            q.x = p.x;
            a += step;
            q.y = p.y;
            p.x = cx[i] + r * math_cos_turns(a);
            p.y = cy[i] + r * math_sin_turns(a);
            render_line_wide(&q, &p, color, 0, 1);
        }
    }
}

void menu_draw_rounded_box(Box *b, float r, unsigned int color) {
    float s;
    float t;
    float x = math_floor(b->x);
    float y = math_floor(b->y);
    float w = math_floor(b->w);
    float h = math_floor(b->h);
    float x1 = x + r;
    float x2 = x - r + w;
    float y1 = y + r;
    float y2 = y - r + h;
    float y3 = y + h;
    Box e;
    float cx[4];
    float cy[4];
    Vec4 v[4];
    unsigned int c[4];
    int n;
    float step;
    float a;
    int i;
    int j;
    int m;

    e.x = x1;
    e.y = y;
    e.z = b->z;
    e.w = x2 - x1;
    e.h = y3 - y + 1.0f;
    render_fill_box(&e, color, 2);
    t = x;
    e.x = t;
    e.y = y1;
    e.w = x1 - x;
    e.h = y2 - y1;
    render_fill_box(&e, color, 2);
    e.x = x2;
    e.w = e.w + 1.0f;
    render_fill_box(&e, color, 2);
    n = 6;
    s = 0.25f / n;
    step = s;
    a = 0.0f;
    c[0] = c[1] = c[2] = c[3] = color;

    cx[0] = cx[3] = x2;
    cx[1] = cx[2] = x1;
    cy[0] = cy[1] = y2;
    cy[2] = cy[3] = y1;
    v[0].z = v[1].z = v[2].z = v[3].z = b->z;
    for (i = 0; i < 4; i++) {
        v[1].x = cx[i];
        v[1].y = cy[i];
        v[3].x = cx[i] + r * math_cos_turns(a);
        v[3].y = cy[i] + math_sin_turns(a) * r;
        for (j = 0; j < n; j += 2) {
            v[0].x = v[3].x;
            v[0].y = v[3].y;
            a += step;
            v[2].x = cx[i] + r * math_cos_turns(a);
            v[2].y = cy[i] + r * math_sin_turns(a);
            a += step;
            v[3].x = cx[i] + r * math_cos_turns(a);
            m = 3;
            v[m].y = cy[i] + math_sin_turns(a) * r;
            render_submit_color_strip(v, c, 4, 2, 0x80880002, 0xC8000000, 0x949000C0);
        }
    }
}

void menu_draw_rounded_box_opaque(Box *b, float r, unsigned int color) {
    float t;
    float x = math_floor(b->x);
    float y = math_floor(b->y);
    float w = math_floor(b->w);
    float h = math_floor(b->h);
    float x1 = x + r;
    float x2 = x + w - r;
    float y1 = y + r;
    float y2 = y + h - r;
    float y3 = y + h;
    Box e;
    float cx[4];
    float cy[4];
    Vec4 v[4];
    unsigned int c[4];
    int n;
    float step;
    float a;
    int i;
    int j;
    int k;

    e.x = x1;
    e.y = y;
    e.z = b->z;
    e.w = x2 - x1;
    e.h = y3 - y + 1.0f;
    render_fill_box(&e, color, 0);
    t = x;
    e.x = t;
    e.y = y1;
    e.w = x1 - x;
    e.h = y2 - y1;
    render_fill_box(&e, color, 0);
    e.x = x2;
    e.w = e.w + 1.0f;
    render_fill_box(&e, color, 0);
    a = 0.0f;
    n = 6;
    step = 0.25f / n;
    c[0] = c[1] = c[2] = c[3] = color;

    cx[0] = cx[3] = x2;
    cx[1] = cx[2] = x1;
    cy[0] = cy[1] = y2;
    cy[2] = cy[3] = y1;
    v[0].z = v[1].z = v[2].z = v[3].z = b->z;
    for (i = 0; i < 4; i++) {
        v[1].x = cx[i];
        v[1].y = cy[i];
        v[3].x = cx[i] + r * math_cos_turns(a);
        v[3].y = cy[i] + math_sin_turns(a) * r;
        for (j = 0; j < n; j += 2) {
            v[0].x = v[3].x;
            v[0].y = v[3].y;
            a += step;
            v[2].x = cx[i] + math_cos_turns(a) * r;
            v[2].y = cy[i] + r * math_sin_turns(a);
            a += step;
            k = 3;
            v[k].x = cx[i] + r * math_cos_turns(a);
            v[k].y = cy[i] + math_sin_turns(a) * r;
            render_submit_color_strip(v, c, 4, 0, 0x80880002, 0xC8000000, 0x20800000);
        }
    }
}

void menu_draw_gradient_box(Box *b, float r, unsigned int *col, int *round) {
    float t;
    DrawFunc draw;
    float x = math_floor(b->x);
    float y = math_floor(b->y);
    float w = math_floor(b->w);
    float h = math_floor(b->h);
    float x1, x2, x3, xm;
    float y1, y2, y3, ym;
    Vec4 v[9];
    unsigned int c[9];
    float cx[4];
    float cy[4];
    int n;
    float step;
    float a;
    int i;
    int j;

    if (r < 0.0f) {
        r *= -1.0f;
        draw = render_strip_translucent_clipped;
    } else {
        draw = render_strip_translucent;
    }
    x1 = r + x;
    x2 = x - r + w;
    x3 = x + w;
    xm = x + w / 2.0f;
    y1 = r + y;
    y2 = y - r + h;
    y3 = y + h;
    ym = y + h / 2.0f;
    v[0].z = v[1].z = v[2].z = v[3].z = v[4].z = v[5].z = v[6].z = v[7].z = v[8].z = b->z;
    v[0].x = x2;
    t = y;
    v[0].y = t;
    c[0] = col[1];
    v[1].x = x1;
    v[1].y = y;
    c[1] = col[0];
    v[2].x = x2;
    v[2].y = y1;
    c[2] = col[5];
    v[3].x = x1;
    v[3].y = y1;
    c[3] = col[4];
    v[4].x = xm;
    v[4].y = ym;
    c[4] = col[8];
    v[5].x = x1;
    v[5].y = y2;
    c[5] = col[7];
    v[6].x = x2;
    v[6].y = y2;
    c[6] = col[6];
    v[7].x = x1;
    v[7].y = y3;
    c[7] = col[3];
    v[8].x = x2;
    v[8].y = y3;
    c[8] = col[2];
    draw(v, c, 9);
    v[0].x = x;
    v[0].y = y1;
    c[0] = col[0];
    v[1].x = x;
    v[1].y = y2;
    c[1] = col[3];
    v[2].x = x1;
    v[2].y = y1;
    c[2] = col[4];
    v[3].x = x1;
    v[3].y = y2;
    c[3] = col[7];
    draw(v, c, 4);
    v[0].x = x3;
    v[0].y = y1;
    c[0] = col[1];
    v[1].x = x3;
    v[1].y = y2;
    c[1] = col[2];
    v[2].x = x2;
    v[2].y = y1;
    c[2] = col[5];
    v[3].x = x2;
    v[3].y = y2;
    c[3] = col[6];
    v[4].x = xm;
    v[4].y = ym;
    c[4] = col[8];
    draw(v, c, 5);
    n = 6;
    step = 0.25f / n;
    a = 0.5f;

    cx[0] = cx[3] = x1;
    cx[1] = cx[2] = x2;
    cy[0] = cy[1] = y1;
    cy[2] = cy[3] = y2;
    for (i = 0; i < 4; i++) {
        v[0].x = cx[i];
        v[0].y = cy[i];
        if (round[i]) {
            v[1].x = cx[i];
            v[1].y = cy[i];
            c[1] = col[i + 4];
            c[0] = c[2] = c[3] = col[i];
            v[3].x = cx[i] + r * math_cos_turns(a);
            v[3].y = cy[i] + r * math_sin_turns(a);
            for (j = 0; j < n; j += 2) {
                v[0].x = v[3].x;
                v[0].y = v[3].y;
                a += step;
                v[2].x = cx[i] + r * math_cos_turns(a);
                v[2].y = cy[i] + r * math_sin_turns(a);
                a += step;
                v[3].x = cx[i] + r * math_cos_turns(a);
                v[3].y = cy[i] + r * math_sin_turns(a);
                draw(v, c, 4);
            }
        } else {
            v[1].x = v[0].x + math_cos_turns(a) * r;
            v[1].y = v[0].y + math_sin_turns(a) * r;
            a += step * n;
            v[2].x = v[0].x + math_cos_turns(a) * r;
            v[2].y = v[0].y + math_sin_turns(a) * r;
            if (i % 2) {
                v[3].x = v[2].x;
                v[3].y = v[1].y;
            } else {
                v[3].x = v[1].x;
                v[3].y = v[2].y;
            }
            c[0] = col[i + 4];
            c[1] = c[2] = c[3] = col[i];
            draw(v, c, 4);
        }
    }
}

void menu_draw_gradient_box_opaque(Box *b, float r, unsigned int *col, int *round) {
    float t;
    DrawFunc draw;
    float x = math_floor(b->x);
    float y = math_floor(b->y);
    float w = math_floor(b->w);
    float h = math_floor(b->h);
    float x1, x2, x3, xm;
    float y1, y2, y3, ym;
    Box e;
    Vec4 v[9];
    unsigned int c[9];
    float cx[4];
    float cy[4];
    int n;
    float step;
    float a;
    int i;
    int j;

    if (r < 0.0f) {
        r *= -1.0f;
        draw = render_strip_opaque_clipped;
    } else {
        draw = render_strip_opaque;
    }
    x1 = r + x;
    x2 = x - r + w;
    x3 = x + w;
    xm = x + w / 2.0f;
    y1 = r + y;
    y2 = y - r + h;
    y3 = y + h;
    ym = y + h / 2.0f;
    v[0].z = v[1].z = v[2].z = v[3].z = v[4].z = v[5].z = v[6].z = v[7].z = v[8].z = b->z;
    v[0].x = x2;
    t = y;
    v[0].y = t;
    c[0] = col[1];
    v[1].x = x1;
    v[1].y = y;
    c[1] = col[0];
    v[2].x = x2;
    v[2].y = y1;
    c[2] = col[5];
    v[3].x = x1;
    v[3].y = y1;
    c[3] = col[4];
    v[4].x = xm;
    v[4].y = ym;
    c[4] = col[8];
    v[5].x = x1;
    v[5].y = y2;
    c[5] = col[7];
    v[6].x = x2;
    v[6].y = y2;
    c[6] = col[6];
    v[7].x = x1;
    v[7].y = y3;
    c[7] = col[3];
    v[8].x = x2;
    v[8].y = y3;
    c[8] = col[2];
    draw(v, c, 9);
    v[0].x = x;
    v[0].y = y1;
    c[0] = col[0];
    v[1].x = x;
    v[1].y = y2;
    c[1] = col[3];
    v[2].x = x1;
    v[2].y = y1;
    c[2] = col[4];
    v[3].x = x1;
    v[3].y = y2;
    c[3] = col[7];
    draw(v, c, 4);
    v[0].x = x3;
    v[0].y = y1;
    c[0] = col[1];
    v[1].x = x3;
    v[1].y = y2;
    c[1] = col[2];
    v[2].x = x2;
    v[2].y = y1;
    c[2] = col[5];
    v[3].x = x2;
    v[3].y = y2;
    c[3] = col[6];
    v[4].x = xm;
    v[4].y = ym;
    c[4] = col[8];
    draw(v, c, 5);
    n = 6;
    step = 0.25f / n;
    a = 0.5f;

    cx[0] = cx[3] = x1;
    cx[1] = cx[2] = x2;
    cy[0] = cy[1] = y1;
    cy[2] = cy[3] = y2;
    for (i = 0; i < 4; i++) {
        v[0].x = cx[i];
        v[0].y = cy[i];
        if (round[i]) {
            v[1].x = cx[i];
            v[1].y = cy[i];
            c[1] = col[i + 4];
            c[0] = c[2] = c[3] = col[i];
            v[3].x = cx[i] + r * math_cos_turns(a);
            v[3].y = cy[i] + r * math_sin_turns(a);
            for (j = 0; j < n; j += 2) {
                v[0].x = v[3].x;
                v[0].y = v[3].y;
                a += step;
                v[2].x = cx[i] + r * math_cos_turns(a);
                v[2].y = cy[i] + r * math_sin_turns(a);
                a += step;
                v[3].x = cx[i] + r * math_cos_turns(a);
                v[3].y = cy[i] + r * math_sin_turns(a);
                draw(v, c, 4);
            }
        } else {
            v[1].x = v[0].x + math_cos_turns(a) * r;
            v[1].y = v[0].y + math_sin_turns(a) * r;
            a += step * n;
            v[2].x = v[0].x + math_cos_turns(a) * r;
            v[2].y = v[0].y + math_sin_turns(a) * r;
            if (i % 2) {
                v[3].x = v[2].x;
                v[3].y = v[1].y;
            } else {
                v[3].x = v[1].x;
                v[3].y = v[2].y;
            }
            c[0] = col[i + 4];
            c[1] = c[2] = c[3] = col[i];
            draw(v, c, 4);
        }
    }
}
