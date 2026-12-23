/* @unit 8c067a80-8c0681a0 -round=zero -speed */

/* The text printer's state. */
typedef struct {
    unsigned char font, space, mode, flags, proportional, alpha, last_mode, unk_07;
    union { unsigned int color; unsigned char shadow_alpha[4]; } u;
    float x, y, z;                      /* 0x0C */
    float width, height;                /* 0x18 */
    int unk_20[6];
    float scale_x, scale_y;             /* 0x38 */
} Print;
typedef struct { float width, height; } Size;
extern Print g_text_state;
extern Print g_text_default_state;             /* the settings a new page starts with */
extern Size g_font_cell_sizes[];
extern int text_vprint(const char *, char *), vsprintf(char *, const char *, char *);
extern void text_printf(const char *, ...);
extern float text_vmeasure(const char *, char *);

#define VA_START(ap, param) ((void)((ap)=(int)((char *)&(param)+sizeof(param))%4u?(char *)&(param)+sizeof(param)+(4u-(sizeof(param)%4u)):(char *)&(param)+sizeof(param)))

/* Copies 32 bytes with 64-bit moves; both addresses are multiples of 8. */
#pragma inline_asm(copy32)
static void copy32(const void *from, void *to)
{
    FSCHG
    FMOV.S  @R4+,FR0
    FMOV.S  @R4+,FR2
    FMOV.S  @R4+,FR4
    FMOV.S  @R4+,FR6
    ADD     #32,R5
    FMOV.S  FR6,@-R5
    FMOV.S  FR4,@-R5
    FMOV.S  FR2,@-R5
    FMOV.S  FR0,@-R5
    FSCHG
}

/* Puts the printer back to its first settings. */
void text_reset(void)
{
    Print *p = &g_text_state;
    copy32(&g_text_default_state, p);
    p->scale_x = p->scale_y = 1.0f;
}

/* Chooses a font and puts the scale back to 1. */
void text_set_font(int font)
{
    Print *p = &g_text_state;
    p->mode = p->last_mode = font == 5 ? 0 : 4;
    p->font = font;
    p->width = g_font_cell_sizes[font].width;
    p->height = g_font_cell_sizes[font].height;
    p->scale_x = p->scale_y = 1.0f;
}

/* Scales the font by the same amount both ways. */
void text_set_scale(float scale)
{
    Print *p = &g_text_state;
    int font = p->font;
    p->scale_x = p->scale_y = scale;
    p->font = font;
    if (scale == 1.0f) {
        p->width = g_font_cell_sizes[font].width;
        p->height = g_font_cell_sizes[font].height;
    } else {
        p->width = g_font_cell_sizes[font].width * scale;
        p->height = g_font_cell_sizes[font].height * scale;
    }
}

void text_set_scale_xy(float x, float y)
{
    Print *p = &g_text_state;
    register int font = p->font;
    float w, h;
    p->font = font;
    w = g_font_cell_sizes[font].width;
    if (x != 1.0f) w *= x;
    p->width = w;
    h = g_font_cell_sizes[font].height;
    if (y != 1.0f) h *= y;
    p->height = h;
    p->scale_x = x;
    p->scale_y = y;
}

void text_set_spacing(int space)
{
    Print *p = &g_text_state;
    if (space >= 0) p->space = space; else p->space = 7;
}

void text_set_color(int color)
{
    Print *p = &g_text_state;
    p->u.color = color;
}

void text_set_proportional(int a)
{
    Print *p = &g_text_state;
    p->proportional = a;
}

void text_set_position(float x, float y)
{
    Print *p = &g_text_state;
    p->x = x;
    p->y = y;
}

void text_set_depth(float z)
{
    Print *p = &g_text_state;
    if (z < 0.0f) p->z = 2000.0f;
    else p->z = z;
}

/* Prints the text over a black copy of itself: one drawn down and right as a shadow, or, with
   `outline`, three larger and smaller ones around it. */
void text_printf_shadow(int outline, const char *format, ...)
{
    Print *p;
    char *ap;
    float w, k, scale_x, scale_y, dx, dy, z;
    char space[63];
    char *saved = (char *)((int)&space[31] & ~31);
    copy32(&g_text_state, saved);
    p = &g_text_state;
    scale_x = p->scale_x;
    scale_y = p->scale_y;
    p->z *= 0.98f;
    p->u.color = 0xff000000;
    p->mode = 4;
    VA_START(ap, format);
    k = 0.085714286f;
    if (w = p->width, !outline) {
        if (0) w += w; /* SHC regalloc barrier */
        p->x += w * k;
        p->y += p->height * k;
    } else {
        dx = w * k;
        z = p->z;
        dy = p->height * k;
        p->x -= dx;
        p->y -= dy;
        p->width *= 1.1714285f;
        p->height *= 1.1714285f;
        p->flags |= 1;
        text_vprint(format, ap);
        copy32(saved, &g_text_state);
        p->z = z;
        p->u.color = 0xff000000;
        p->mode = 4;
        p->y += dy;
        p->width *= 0.8285714f;
        p->height *= 0.8285714f;
        if (0) p->x = 0.8285714f; /* SHC regalloc barrier */
        p->flags |= 1;
        text_vprint(format, ap);
        if (0) p->x = 0.8285714f; /* SHC regalloc barrier */
        copy32(saved, &g_text_state);
        p->z = z;
        p->u.color = 0xff000000;
        p->mode = 4;
        p->x += dx + dx;
        p->y += dy;
        p->width *= 0.8285714f;
        p->height *= 0.8285714f;
    }
    p->flags |= 1;
    text_vprint(format, ap);
    copy32(saved, &g_text_state);
    p->scale_x = scale_x;
    p->scale_y = scale_y;
    p->flags |= 1;
    text_vprint(format, ap);
}

void debug_text_print_stub(void)
{
}

void text_printf_alpha(unsigned color, unsigned shadow, const char *format, ...)
{
    char *ap;
    int mode = g_text_state.mode;
    if (mode != 2) g_text_state.last_mode = mode;
    g_text_state.mode = 2;
    color >>= 24;
    g_text_state.alpha = color;
    if (shadow > 255) shadow = 255;
    g_text_state.u.shadow_alpha[3] = shadow;
    VA_START(ap, format);
    text_vprint(format, ap);
    g_text_state.mode = mode;
}

/* Sets the alpha the text and its shadow are drawn with; 0 goes back to the mode before. */
void text_set_alpha(unsigned color, unsigned shadow)
{
    Print *p = &g_text_state;
    if (!color) {
        p->mode = p->last_mode;
    } else {
        int mode = p->mode;
        if (mode != 2) p->last_mode = mode;
        p->mode = 2;
        color >>= 24;
        p->alpha = color;
        if (shadow > 255) shadow = 255;
        p->u.shadow_alpha[3] = shadow;
    }
}

/* Prints at a character cell (x in the high half of `cell`, y in the low), then puts the printer back. */
void text_printf_cell(int cell, const char *format, ...)
{
    int space[16];
    char text[2048];
    int odd;
    int *saved;
    char *ap;
    float x = (cell >> 16) * 12.0f;
    float y = (cell << 16 >> 16) * 12.0f;
    Print *p;
    odd = ((int)space & 7) != 0;
    if (0) saved = &odd; /* SHC regalloc barrier */
    copy32(&g_text_state, saved = space + odd);
    VA_START(ap, format);
    vsprintf(text, format, ap);
    p = &g_text_state;
    p->x = x;
    p->y = y;
    p->font = 0;
    p->width = g_font_cell_sizes[0].width * 0.857142857f;
    p->height = g_font_cell_sizes[0].height * 0.75f;
    p->mode = 2;
    p->scale_x = 0.857142857f;
    p->scale_y = 0.75f;
    g_text_state.flags |= 1;
    text_printf(text);
    copy32(saved, &g_text_state);
}

/* Where text ending at x has to start. */
float text_get_centered_x(float x, const char *format, ...)
{
    char *ap;
    float width;
    VA_START(ap, format);
    width = text_vmeasure(format, ap);
    width *= 0.5f;
    return x - width;
}

/* How wide text is. */
float text_measure(const char *format, ...)
{
    char *ap;
    VA_START(ap, format);
    return text_vmeasure(format, ap);
}
