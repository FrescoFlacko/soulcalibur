/* @unit 8c06f320-8c06f460 -round=zero -speed */
/* Scales the brightness of a packed colour. */

typedef union {
    unsigned c;
    struct {
        unsigned char b, g, r, a;
    } p;
} Color;

#define CLAMP(v)           \
    if (0.0f > (v))        \
        (v) = 0.0f;        \
    else if ((v) > 255.0f) \
    (v) = 255.0f

/* Scales the color by s and keeps each part in range. */
unsigned color_scale_clamped(unsigned packed, float scale)
{
    Color u;
    Color *parts = &u;
    float v;
    parts->c = packed;
    v = (float)parts->p.r * scale;
    CLAMP(v);
    parts->p.r = (int)v;
    v = (float)parts->p.g * scale;
    CLAMP(v);
    parts->p.g = (int)v;
    v = (float)parts->p.b * scale;
    CLAMP(v);
    parts->p.b = (int)v;
    return parts->c;
}

/* Scales the color by s. */
unsigned color_scale(unsigned packed, float scale)
{
    Color u;
    Color *parts = &u;
    parts->c = packed;
    parts->p.r = (int)((float)parts->p.r * scale);
    parts->p.g = (int)((float)parts->p.g * scale);
    parts->p.b = (int)((float)parts->p.b * scale);
    return parts->c;
}

/* The same, easing out. */
unsigned color_scale_ease_out(unsigned packed, float scale)
{
    Color u;
    Color *parts;
    scale = 1.0f - scale;
    scale = 1.0f - scale * scale;
    parts = &u;
    parts->c = packed;
    parts->p.r = (int)((float)parts->p.r * scale);
    parts->p.g = (int)((float)parts->p.g * scale);
    parts->p.b = (int)((float)parts->p.b * scale);
    return parts->c;
}
