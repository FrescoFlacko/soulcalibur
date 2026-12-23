/* @unit 8c0e5de0-8c0e5fa0 -round=zero -speed */
typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    unsigned int c[4];
} Colors;

extern Colors g_select_your_choice_bar_colors_left;
extern Colors g_select_your_choice_bar_colors_right;
extern char g_select_your_choice_text_style[];
extern char g_select_your_choice_text[];
extern unsigned int g_select_frame_count;
extern float math_sin_turns(float a);
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void menu_draw_slanted_bar(Box *p, float slant, unsigned int *color);

void select_draw_your_choice_label(float x, float y, float z)
{
    int n;
    Box b;
    Colors c1;
    Colors c2;
    float s;
    float w;
    float hw = 130.0f;

    c1 = g_select_your_choice_bar_colors_left;
    c2 = g_select_your_choice_bar_colors_right;
    s = math_sin_turns(g_select_frame_count % 500 / 500.0f);
    w = 130.0f + s * s * 80.0f;
    b.x = x - hw - 10.0f;
    b.w = w;
    b.y = y - 10.0f;
    b.h = 40.0f;
    b.z = z;
    menu_draw_slanted_bar(&b, 20.0f, c1.c);
    b.x += b.w;
    b.w = 260.0f - b.w;
    menu_draw_slanted_bar(&b, 20.0f, c2.c);
    text_set_proportional(1);
    n = 175 + (int)(math_sin_turns(g_select_frame_count % 70 / 70.0f) * 80.0f);
    text_printf(g_select_your_choice_text_style, n, 1, z + 10.0f, 1, 0.6f);
    text_printf_centered(x, y, g_select_your_choice_text);
}
