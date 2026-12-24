/* @unit 8c0debc0-8c0dee60 -round=zero -speed */
/* Opening: the backgrounds behind the charge and the attack of player 1. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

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

/* Draws the background while both fighters charge at each other; t is the frame. First a corner of the texture for
 * each fighter, stretched over the screen, and from frame 60 a wide strip that rushes past, to the right for
 * player 1 and to the left for player 2. */
void opening_draw_fight_charge_background(int time)
{
    Wipe sprite;
    Wipe *strip = &sprite;
    SceneState *state = &g_opening_state;

    if (time <= 29) {
        strip->x = 0.0f;
        strip->y = 0.0f;
        strip->z = BACKDROP_DEPTH;
        strip->w = SC_SCREEN_WIDTH_F;
        strip->h = SC_SCREEN_HEIGHT_F;
        strip->tex_w = 256;
        strip->tex_h = 256;
        strip->tex = state->tex[0];
        strip->brightness = 1.0f;
        strip->alpha = -1;
        strip->u = 0.0f;
        strip->u_size = 0.2f;
        strip->v = 0.8f;
        strip->v_size = 1.0f;
        render_draw_sprite_uv(strip);
    }
    if (time >= 30 && time <= 59) {
        strip->x = 0.0f;
        strip->y = 0.0f;
        strip->z = BACKDROP_DEPTH;
        strip->w = SC_SCREEN_WIDTH_F;
        strip->h = SC_SCREEN_HEIGHT_F;
        strip->tex_w = 256;
        strip->tex_h = 256;
        strip->tex = state->tex[0];
        strip->brightness = 1.0f;
        strip->alpha = -1;
        strip->u = 0.8f;
        strip->u_size = 1.0f;
        strip->v = 0.8f;
        strip->v_size = 1.0f;
        render_draw_sprite_uv(strip);
    }
    if (time >= 60 && time <= 99) {
        strip->x = (time - 60) * 64.0f + -2560.0f;
        strip->y = 0.0f;
        strip->z = BACKDROP_DEPTH;
        strip->w = 3200.0f;
        strip->h = SC_SCREEN_HEIGHT_F;
        strip->tex_w = 256;
        strip->tex_h = 256;
        strip->tex = state->tex[0];
        strip->brightness = 1.0f;
        strip->alpha = -1;
        strip->u = 0.0f;
        strip->u_size = 1.0f;
        strip->v = 0.7f;
        strip->v_size = 1.0f;
        render_draw_sprite_uv(strip);
    }
    if (time >= 100 && time <= 139) {
        strip->x = 0.0f - (time - 100) * 64.0f;
        strip->y = 0.0f;
        strip->z = BACKDROP_DEPTH;
        strip->w = 3200.0f;
        strip->h = SC_SCREEN_HEIGHT_F;
        strip->tex_w = 256;
        strip->tex_h = 256;
        strip->tex = state->tex[0];
        strip->brightness = 1.0f;
        strip->alpha = -1;
        strip->u = 0.0f;
        strip->u_size = 1.0f;
        strip->v = 0.7f;
        strip->v_size = 1.0f;
        render_draw_sprite_uv(strip);
    }
}

void opening_draw_fight_attack_background_1p(void)
{
    Sprite sprite;
    Sprite *picture = &sprite;
    SceneState *scene = &g_opening_state;

    picture->x = 0.0f;
    picture->y = 0.0f;
    picture->z = BACKDROP_DEPTH;
    picture->w = SC_SCREEN_WIDTH_F;
    picture->h = SC_SCREEN_HEIGHT_F;
    picture->u = 256;
    picture->v = 256;
    picture->tex = scene->tex[2];
    picture->brightness = 1.0f;
    picture->alpha = -1;
    picture->rotation = 0;
    render_draw_sprite(picture);
}
