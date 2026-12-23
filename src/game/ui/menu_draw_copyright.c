/* @unit 8c0f41e0-8c0f42a0 @fill NOP:00 -round=zero -speed */
/* Draw the title and the footer of a select page. */
extern int g_system_mode;
extern char g_copyright_trademark_fmt[];
extern char g_copyright_text[];

extern void text_set_proportional(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void title_draw_logo_sprite(float x, float y, float w, float h, int color, int a);
extern void scroll_draw(void);

void menu_draw_copyright(int n)
{
    scroll_draw();
    text_printf_centered(580.0f, 190.0f, g_copyright_trademark_fmt, 2000.00013f, 7, 0xFFE8E8E8);
    if (g_system_mode != 11) {
        if (n) {
            float h = -1.0f;

            title_draw_logo_sprite(320.0f, 390.0f, 0.5f, h, 0xFFE8E8E8, 0);
        }
        text_set_proportional(1);
        text_printf_centered(320.0f, 415.0f, g_copyright_text);
        text_set_proportional(0);
    }
}

void menu_copyright_noop_stub(void)
{
}
