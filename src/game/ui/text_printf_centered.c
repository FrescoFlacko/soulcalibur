/* @unit 8c0681a0-8c068240 -round=zero -speed */
/* Centered text. */

typedef struct {
    unsigned char unk_00, unk_01, mode, flags, unk_04, alpha, last_mode, unk_07, unk_08[3],
        shadow_alpha;
    float x, y;
} Print;
extern Print g_text_state;
extern int text_vprint(const char *, char *);

#define VA_START(ap, param)                                                             \
    ((void)((ap) = (int)((char *)&(param) + sizeof(param)) % 4u                         \
                       ? (char *)&(param) + sizeof(param) + (4u - (sizeof(param) % 4u)) \
                       : (char *)&(param) + sizeof(param)))

extern float text_vmeasure(const char *, char *), math_floor(float);

/* Prints centered on x. */
void text_printf_centered(float x, float y, const char *format, ...)
{
    char *args;
    register Print *text;
    float w;
    VA_START(args, format);
    w = text_vmeasure(format, args);
    text = &g_text_state;
    w *= 0.5f;
    text->x = math_floor(x - w);
    text->y = math_floor(y);
    text_vprint(format, args);
}

void text_mark_state_changed(void)
{
    Print *text = &g_text_state;
    text->flags |= 1;
}
