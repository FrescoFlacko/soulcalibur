/* @unit 8c0def60-8c0df0c0 -round=zero -speed */
#include "game/opening_setup.h"

extern float math_fraction(float x);

void opening_draw_kilik_background_task(void)
{
    Sprite spr;
    Sprite *q;
    SceneState *s;
    Task *t;
    float sn;
    float cs;
    float a;
    float b;
    float k;
    float al;
    float f; float g; int z;

    t = g_task_current;
    s = &g_opening_state;
    if (0.0f > (f = t->frames)) ;
    if (0.0f > f) f += 4294967296.0f; q = &spr;
    a = math_fraction(f * 6600.0f / 1000.0f);
    b = math_fraction((unsigned int)t->frames * 2000.0f / 1000.0f);
    fsca((int)(a * 65536.0f), &sn, &cs);
    k = (sn / 37.0f + 1.0f) * 665.0f;
    fsca((int)(b * 65536.0f), &sn, &cs);
    al = 1.0f - cs / 7.0f;
    q->x = (640.0f - k) / 2.0f;
    q->y = (480.0f - k) / 2.0f;
    q->z = 0.001f;
    q->w = k;
    q->h = k;
    q->u = 256;
    q->v = 256;
    q->tex = s->tex[0];
    q->brightness = al;
    q->alpha = -1;
    q->rotation = 0;
    render_draw_sprite(q);
    t->frames++;
}
