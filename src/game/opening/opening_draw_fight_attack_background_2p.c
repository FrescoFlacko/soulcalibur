/* @unit 8c0dee60-8c0def60 -round=zero -speed */
/* Opening: the background behind the attack of player 2, and one drawn 32 lines lower. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

void opening_draw_fight_attack_background_2p(void)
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
    picture->brightness = 0.7f;
    picture->alpha = -1;
    picture->rotation = 2;
    render_draw_sprite(picture);
}

void opening_draw_lowered_background(void)
{
    Sprite sprite;
    Sprite *picture = &sprite;
    SceneState *scene = &g_opening_state;

    picture->x = 0.0f;
    picture->y = 32.0f;
    picture->z = BACKDROP_DEPTH;
    picture->w = SC_SCREEN_WIDTH_F;
    picture->h = SC_SCREEN_HEIGHT_F;
    picture->u = 256;
    picture->v = 256;
    picture->tex = scene->tex[0];
    picture->brightness = 1.0f;
    picture->alpha = -1;
    picture->rotation = 0;
    render_draw_sprite(picture);
}
