/* @unit 8c0de8c0-8c0de940 -round=zero -speed */
#include "game/opening_scene.h"

void opening_draw_fight_first_face_background(void)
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
    q->tex = s->tex[0];
    q->brightness = 1.0f;
    q->alpha = -1;
    q->rotation = 0;
    render_draw_sprite(q);
}
