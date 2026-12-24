/* @unit 8c0de8c0-8c0de940 -round=zero -speed */
/* Opening: the background behind the first face. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

void opening_draw_fight_first_face_background(void)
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
    picture->tex = scene->tex[0];
    picture->brightness = 1.0f;
    picture->alpha = -1;
    picture->rotation = 0;
    render_draw_sprite(picture);
}
