/* @unit 8c06b100-8c06b1c0 -round=zero -speed */
/* Lets a water sprite pulse. */

typedef struct {
    char unk_00[12];
    float sx, sy;
} Sprite;
typedef struct {
    Sprite *sprite;
    float phase, w, h;
} Pulse;
extern Pulse *g_task_current_work;
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float);

/* Makes the sprite's size pulse. */
void water_scale_pulse(void)
{
    Pulse *p = g_task_current_work;
    float t, s;
    t = p->phase;
    t += rand_lfsr_unit() * 0.004f + 0.006f;
    t -= math_floor(t);
    p->phase = t;
    s = math_sin_turns(t) + 0.3f;
    if (s > 0.0f)
        s *= 2.5f;
    else
        s *= 1.9f;
    p->sprite->sx = p->w * s;
    p->sprite->sy = p->h * s;
}
