/* @unit 8c06f320-8c06f460 -round=zero -speed */

typedef union { unsigned c; struct { unsigned char b, g, r, a; } p; } Color;

#define CLAMP(v) if (0.0f > (v)) (v) = 0.0f; else if ((v) > 255.0f) (v) = 255.0f

/* Scales the color by s and keeps each part in range. */
unsigned color_scale_clamped(unsigned c, float s)
{
    Color u;
    Color *p = &u;
    float v;
    p->c = c;
    v = (float)p->p.r * s; CLAMP(v); p->p.r = (int)v;
    v = (float)p->p.g * s; CLAMP(v); p->p.g = (int)v;
    v = (float)p->p.b * s; CLAMP(v); p->p.b = (int)v;
    return p->c;
}

/* Scales the color by s. */
unsigned color_scale(unsigned c, float s)
{
    Color u;
    Color *p = &u;
    p->c = c;
    p->p.r = (int)((float)p->p.r * s);
    p->p.g = (int)((float)p->p.g * s);
    p->p.b = (int)((float)p->p.b * s);
    return p->c;
}

/* The same, easing out. */
unsigned color_scale_ease_out(unsigned c, float s)
{
    Color u;
    Color *p;
    s = 1.0f - s;
    s = 1.0f - s * s;
    p = &u;
    p->c = c;
    p->p.r = (int)((float)p->p.r * s);
    p->p.g = (int)((float)p->p.g * s);
    p->p.b = (int)((float)p->p.b * s);
    return p->c;
}
