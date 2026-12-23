/* @unit 8c0dee60-8c0def60 -round=zero -speed */
#include "game/opening_scene.h"

void opening_draw_fight_attack_background_2p(void)
{
    Sprite spr;
    Sprite *q = &spr;
    SceneState *s = &g_opening_state;

    q->x = 0.0f;
    q->y = 0.0f;
    q->z = 0.001f;
    q->w = 640.0f;
    q->h = 480.0f;
    q->u = 256;
    q->v = 256;
    q->tex = s->tex[2];
    q->brightness = 0.7f;
    q->alpha = -1;
    q->rotation = 2;
    render_draw_sprite(q);
}

void opening_draw_lowered_background(void)
{
    Sprite spr;
    Sprite *q = &spr;
    SceneState *s = &g_opening_state;

    q->x = 0.0f;
    q->y = 32.0f;
    q->z = 0.001f;
    q->w = 640.0f;
    q->h = 480.0f;
    q->u = 256;
    q->v = 256;
    q->tex = s->tex[0];
    q->brightness = 1.0f;
    q->alpha = -1;
    q->rotation = 0;
    render_draw_sprite(q);
}
