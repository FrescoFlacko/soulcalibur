/* @unit 8c0d9560-8c0d9700 -round=zero -speed */
typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    unsigned int c[4];
} Colors;

extern Colors g_opening_gradient_colors;
extern Box g_opening_gradient_box;
extern void render_gradient_box(Box *box, Colors *colors, int mode, int flags);

extern void debug_print_stub(char *fmt, ...);
/* float to unsigned int, as the library conversion does it */
#define U(x) (unsigned int)(int)((x) > 2147483648.0f ? (x) + -4294967296.0f : (x))
void opening_draw_evil_background(int t)
{
    Box *b = &g_opening_gradient_box;
    Colors *c;
    unsigned int color = 0xFF263042;

    if (t > 240) {
        float f;
        unsigned int r, g, bl;

        f = 1.0f - (t - 240) * 0.008f;
        if (f < 0.15f)
            f = 0.15f;
        r = U(f * 38.0f);
        g = U(f * 48.0f);
        bl = U(f * 66.0f);
        color = (r << 16) + (g << 8) + bl;
    }
    c = &g_opening_gradient_colors;
    c->c[0] = color | 0xFF000000;
    c->c[1] = color | 0xFF000000;
    c->c[2] = color | 0xFF000000;
    c->c[3] = color | 0xFF000000;
    /* debug print, compiled out */
    if (0) debug_print_stub(0);
    b->x = 0.0f;
    b->y = 0.0f;
    b->z = 0.0001f;
    b->w = 640.0f;
    b->h = 480.0f;
    render_gradient_box(b, c, 0, 0);
}

void opening_draw_hwang_background(void)
{
    unsigned int color;
    Box *b;
    Colors *c = &g_opening_gradient_colors;

    /* debug print, compiled out */
    if (0) debug_print_stub(0);
    b = &g_opening_gradient_box;
    color = 0xFF0A0E1B;
    b->x = 0.0f;
    b->y = 0.0f;
    b->z = 0.0001f;
    b->w = 640.0f;
    b->h = 480.0f;
    c->c[0] = color;
    c->c[1] = color;
    color = 0xFF294024;
    c->c[2] = color;
    c->c[3] = color;
    render_gradient_box(b, c, 0, 0);
}
