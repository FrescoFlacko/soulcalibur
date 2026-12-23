/* @unit 8c0de000-8c0de720 -round=zero -speed */
#include "game/opening_setup.h"

void opening_draw_edge_master_background_task(void)
{
    Task *t;
    SceneState *s;
    int i;
    int j;
    int k;
    int n;
    float f;

    if (0) /* SHC regalloc barrier */
        t->frames++;
    t = g_task_current;
    s = &g_opening_state;
    f = (unsigned int)g_task_current->frames * 6.0f;
    n = 1;
    for (i = 0; i < 15; i++) {
        Quad quad;
        Quad *q = &quad;
        float x;
        float a;
        q->x = i * 160.0f - f + 640.0f;
        q->y = 32.0f;
        q->z = 0.001f;
        q->w = 160.0f;
        q->h = 380.0f;
        q->u = 128;
        q->v = 256;
        q->tex = s->tex[i];
        q->palette = 16;
        x = q->x + 80.0f;
        if (x <= 320.0f)
            a = 1.0f - (320.0f - x) / 320.0f;
        else
            a = 1.0f - (x - 320.0f) / 320.0f;
        if (x < 81.0f || x > 561.0f)
            a = 0.0001f;
        q->brightness = a;
        q->alpha = -2;
        q->rotation = 0;
        render_draw_palette_sprite(q);
    }
    for (k = 0; k < 4; k++) {
        Sprite quad;
        Sprite *q = &quad;
        for (j = 0; j < 5; j++) {
            q->x = j * 128.0f;
            q->y = k * 128.0f;
            q->z = 0.001f;
            q->w = 128.0f;
            q->h = 128.0f;
            q->u = 128;
            q->v = 128;
            q->tex = s->tex[n + 15];
            q->brightness = 1.0f;
            q->alpha = -1;
            q->rotation = 0;
            render_draw_sprite(q);
            n = 1 - n;
        }
    }
    t->frames++;
}
