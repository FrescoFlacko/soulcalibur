/* @unit 8c0e5de0-8c0e5fa0 -round=zero -speed */
/* Character select: the "your choice" label with its moving bar. */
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
    int alpha;
    Box box;
    Colors left_colors;
    Colors right_colors;
    float wave;
    float w;
    float half_width = 130.0f;

    left_colors = g_select_your_choice_bar_colors_left;
    right_colors = g_select_your_choice_bar_colors_right;
    wave = math_sin_turns(g_select_frame_count % 500 / 500.0f);
    w = 130.0f + wave * wave * 80.0f;
    box.x = x - half_width - 10.0f;
    box.w = w;
    box.y = y - 10.0f;
    box.h = 40.0f;
    box.z = z;
    menu_draw_slanted_bar(&box, 20.0f, left_colors.c);
    box.x += box.w;
    box.w = 260.0f - box.w;
    menu_draw_slanted_bar(&box, 20.0f, right_colors.c);
    text_set_proportional(1);
    alpha = 175 + (int)(math_sin_turns(g_select_frame_count % 70 / 70.0f) * 80.0f);
    text_printf(g_select_your_choice_text_style, alpha, 1, z + 10.0f, 1, 0.6f);
    text_printf_centered(x, y, g_select_your_choice_text);
}
