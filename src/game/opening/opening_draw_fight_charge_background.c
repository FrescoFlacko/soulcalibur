/* @unit 8c0debc0-8c0dee60 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    float x, y, z;
    float w, h;
    float tex;
    int tex_w;
    int tex_h;
    float brightness;
    float u;
    float v;
    float u_size;
    float v_size;
    char alpha;
} Wipe;

extern void render_draw_sprite_uv(Wipe *s);

void opening_draw_fight_charge_background(int t)
{
    Wipe s;
    Wipe *p = &s;
    SceneState *g = &g_opening_state;

    if (t <= 29) {
        p->x = 0.0f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 640.0f;
        p->h = 480.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex[0];
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.0f;
        p->u_size = 0.2f;
        p->v = 0.8f;
        p->v_size = 1.0f;
        render_draw_sprite_uv(p);
    }
    if (t >= 30 && t <= 59) {
        p->x = 0.0f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 640.0f;
        p->h = 480.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex[0];
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.8f;
        p->u_size = 1.0f;
        p->v = 0.8f;
        p->v_size = 1.0f;
        render_draw_sprite_uv(p);
    }
    if (t >= 60 && t <= 99) {
        p->x = (t - 60) * 64.0f + -2560.0f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 3200.0f;
        p->h = 480.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex[0];
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.0f;
        p->u_size = 1.0f;
        p->v = 0.7f;
        p->v_size = 1.0f;
        render_draw_sprite_uv(p);
    }
    if (t >= 100 && t <= 139) {
        p->x = 0.0f - (t - 100) * 64.0f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 3200.0f;
        p->h = 480.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex[0];
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.0f;
        p->u_size = 1.0f;
        p->v = 0.7f;
        p->v_size = 1.0f;
        render_draw_sprite_uv(p);
    }
}

void opening_draw_fight_attack_background_1p(void)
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
    q->brightness = 1.0f;
    q->alpha = -1;
    q->rotation = 0;
    render_draw_sprite(q);
}
