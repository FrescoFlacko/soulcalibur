/* @unit 8c067a80-8c0681a0 -round=zero -speed */

/* The text printer's state. */
#include "game/sc_ui_defs.h"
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
    Print *text = &g_text_state;
    copy32(&g_text_default_state, text);
    text->scale_x = text->scale_y = 1.0f;
}

/* Chooses a font and puts the scale back to 1. */
void text_set_font(int font)
{
    Print *text = &g_text_state;
    text->mode = text->last_mode = font == 5 ? 0 : 4;
    text->font = font;
    text->width = g_font_cell_sizes[font].width;
    text->height = g_font_cell_sizes[font].height;
    text->scale_x = text->scale_y = 1.0f;
}

/* Scales the font by the same amount both ways. */
void text_set_scale(float scale)
{
    Print *text = &g_text_state;
    int font = text->font;
    text->scale_x = text->scale_y = scale;
    text->font = font;
    if (scale == 1.0f) {
        text->width = g_font_cell_sizes[font].width;
        text->height = g_font_cell_sizes[font].height;
    } else {
        text->width = g_font_cell_sizes[font].width * scale;
        text->height = g_font_cell_sizes[font].height * scale;
    }
}

void text_set_scale_xy(float x, float y)
{
    Print *text = &g_text_state;
    register int font = text->font;
    float w, height;
    text->font = font;
    w = g_font_cell_sizes[font].width;
    if (x != 1.0f) w *= x;
    text->width = w;
    height = g_font_cell_sizes[font].height;
    if (y != 1.0f) height *= y;
    text->height = height;
    text->scale_x = x;
    text->scale_y = y;
}

void text_set_spacing(int space)
{
    Print *text = &g_text_state;
    if (space >= 0) text->space = space;
    else text->space = 7;
}

void text_set_color(int color)
{
    Print *text = &g_text_state;
    text->u.color = color;
}

void text_set_proportional(int enabled)
{
    Print *text = &g_text_state;
    text->proportional = enabled;
}

void text_set_position(float x, float y)
{
    Print *text = &g_text_state;
    text->x = x;
    text->y = y;
}

void text_set_depth(float z)
{
    Print *text = &g_text_state;
    if (z < 0.0f) text->z = 2000.0f;
    else text->z = z;
}

/* Prints the text over a black copy of itself: one drawn down and right as a shadow, or, with
   `outline`, three larger and smaller ones around it. */
void text_printf_shadow(int outline, const char *format, ...)
{
    Print *text;
    char *args;
    float w, k, scale_x, scale_y, dx, dy, z;
    char space[63];
    char *saved = (char *)((int)&space[31] & ~31);
    copy32(&g_text_state, saved);
    text = &g_text_state;
    scale_x = text->scale_x;
    scale_y = text->scale_y;
    text->z *= 0.98f;
    text->u.color = SC_COLOR_BLACK;
    text->mode = 4;
    VA_START(args, format);
    k = 0.085714286f;
    if (w = text->width, !outline) {
        if (0) w += w; /* SHC regalloc barrier */
        text->x += w * k;
        text->y += text->height * k;
    } else {
        dx = w * k;
        z = text->z;
        dy = text->height * k;
        text->x -= dx;
        text->y -= dy;
        text->width *= 1.1714285f;
        text->height *= 1.1714285f;
        text->flags |= 1;
        text_vprint(format, args);
        copy32(saved, &g_text_state);
        text->z = z;
        text->u.color = SC_COLOR_BLACK;
        text->mode = 4;
        text->y += dy;
        text->width *= 0.8285714f;
        text->height *= 0.8285714f;
        if (0) text->x = 0.8285714f; /* SHC regalloc barrier */
        text->flags |= 1;
        text_vprint(format, args);
        if (0) text->x = 0.8285714f; /* SHC regalloc barrier */
        copy32(saved, &g_text_state);
        text->z = z;
        text->u.color = SC_COLOR_BLACK;
        text->mode = 4;
        text->x += dx + dx;
        text->y += dy;
        text->width *= 0.8285714f;
        text->height *= 0.8285714f;
    }
    text->flags |= 1;
    text_vprint(format, args);
    copy32(saved, &g_text_state);
    text->scale_x = scale_x;
    text->scale_y = scale_y;
    text->flags |= 1;
    text_vprint(format, args);
}

void debug_text_print_stub(void)
{
}

void text_printf_alpha(unsigned color, unsigned shadow, const char *format, ...)
{
    char *args;
    int mode = g_text_state.mode;
    if (mode != 2) g_text_state.last_mode = mode;
    g_text_state.mode = 2;
    color >>= 24;
    g_text_state.alpha = color;
    if (shadow > SC_COLOR_MAX) shadow = SC_COLOR_MAX;
    g_text_state.u.shadow_alpha[3] = shadow;
    VA_START(args, format);
    text_vprint(format, args);
    g_text_state.mode = mode;
}

/* Sets the alpha the text and its shadow are drawn with; 0 goes back to the mode before. */
void text_set_alpha(unsigned color, unsigned shadow)
{
    Print *text = &g_text_state;
    if (!color) {
        text->mode = text->last_mode;
    } else {
        int mode = text->mode;
        if (mode != 2) text->last_mode = mode;
        text->mode = 2;
        color >>= 24;
        text->alpha = color;
        if (shadow > SC_COLOR_MAX) shadow = SC_COLOR_MAX;
        text->u.shadow_alpha[3] = shadow;
    }
}

/* Prints at a character cell (x in the high half of `cell`, y in the low), then puts the printer back. */
void text_printf_cell(int cell, const char *format, ...)
{
    int space[16];
    char text[2048];
    int odd;
    int *saved;
    char *args;
    float x = (cell >> 16) * 12.0f;
    float y = (cell << 16 >> 16) * 12.0f;
    Print *state;
    odd = ((int)space & 7) != 0;
    if (0) saved = &odd; /* SHC regalloc barrier */
    copy32(&g_text_state, saved = space + odd);
    VA_START(args, format);
    vsprintf(text, format, args);
    state = &g_text_state;
    state->x = x;
    state->y = y;
    state->font = 0;
    state->width = g_font_cell_sizes[0].width * 0.857142857f;
    state->height = g_font_cell_sizes[0].height * 0.75f;
    state->mode = 2;
    state->scale_x = 0.857142857f;
    state->scale_y = 0.75f;
    g_text_state.flags |= 1;
    text_printf(text);
    copy32(saved, &g_text_state);
}

/* Where text ending at x has to start. */
float text_get_centered_x(float x, const char *format, ...)
{
    char *args;
    float width;
    VA_START(args, format);
    width = text_vmeasure(format, args);
    width *= 0.5f;
    return x - width;
}

/* How wide text is. */
float text_measure(const char *format, ...)
{
    char *args;
    VA_START(args, format);
    return text_vmeasure(format, args);
}
