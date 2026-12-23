/* @unit 8c0f1ca0-8c0f1fa0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

extern float math_sin_turns(float a);
extern float math_cos_turns(float a);
extern float math_floor(float x);
extern void render_fill_box(Box *b, unsigned int color, int mode);
extern void render_submit_color_strip(Vec4 *v, unsigned int *color, int n, int list, unsigned int a, unsigned int b, unsigned int c);

void menu_draw_bottom_rounded_box(Box *b, float r, unsigned int color)
{
    float x = math_floor(b->x);
    float y = math_floor(b->y);
    float w = math_floor(b->w);
    float h = math_floor(b->h);
    float x1 = r + x;
    float x2 = x - r + w;
    float y1 = r + y;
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
    int i, j;

    e.x = x1;
    e.y = y1;
    e.z = b->z;
    e.w = x2 - x1;
    e.h = y3 - y1 + 1.0f;
    render_fill_box(&e, color, 2);
    e.x = x;
    e.y = y1;
    e.w = x1 - x;
    e.h = y2 - y1;
    render_fill_box(&e, color, 2);
    e.x = x2;
    e.w += 1.0f;
    render_fill_box(&e, color, 2);
    a = 0.0f;
    n = 6;
    step = 0.25f / n;
    c[0] = c[1] = c[2] = c[3] = color;
    cx[0] = cx[3] = x2;
    cx[1] = cx[2] = x1;
    cy[0] = cy[1] = y2;
    cy[2] = cy[3] = y1;
    v[0].z = v[1].z = v[2].z = v[3].z = b->z;
    for (i = 0; i < 2; i++) {
        v[1].x = cx[i];
        v[1].y = cy[i];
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
            render_submit_color_strip(v, c, 4, 2, 0x80880002, 0xC8000000, 0x949000C0);
        }
    }
}
