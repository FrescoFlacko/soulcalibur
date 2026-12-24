/* @unit 8c0de720-8c0de8c0 -round=zero -speed */
/* Opening: the backgrounds of the stances; the part of the picture changes with time. */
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
} Sprite;

typedef struct {
    char pad_000[0x3B0];
    int tex0;
} SceneTextures;

extern SceneTextures g_opening_state;
extern void render_draw_sprite_uv(Sprite *s);

void opening_draw_fight_stance_background(int time)
{
    Sprite sprite;
    SceneTextures *scene_textures = &g_opening_state;
    Sprite *picture = &sprite;

    if (time <= 169) {
        picture->x = 0.0f - time * 3.5f;
        picture->y = 0.0f;
        picture->z = BACKDROP_DEPTH;
        picture->w = 1280.0f;
        picture->h = 640.0f;
        picture->tex_w = 256;
        picture->tex_h = 256;
        picture->tex = scene_textures->tex0;
        picture->brightness = 1.0f;
        picture->alpha = -1;
        picture->u = 0.0f;
        picture->u_size = 1.0f;
        picture->v = 0.5f;
        picture->v_size = 1.0f;
        render_draw_sprite_uv(picture);
    }
    if (time > 169 && time <= 182) {
        picture->x = 0.0f;
        picture->y = 0.0f;
        picture->z = BACKDROP_DEPTH;
        picture->w = SC_SCREEN_WIDTH_F;
        picture->h = SC_SCREEN_HEIGHT_F;
        picture->tex_w = 256;
        picture->tex_h = 256;
        picture->tex = scene_textures->tex0;
        picture->brightness = 1.0f;
        picture->alpha = -1;
        picture->u = 0.0f;
        picture->u_size = 1.0f;
        picture->v = 0.2f;
        picture->v_size = 0.8f;
        render_draw_sprite_uv(picture);
    }
    if (time > 182) {
        picture->x = 0.0f;
        picture->y = 0.0f;
        picture->z = BACKDROP_DEPTH;
        picture->w = SC_SCREEN_WIDTH_F;
        picture->h = SC_SCREEN_HEIGHT_F;
        picture->tex_w = 256;
        picture->tex_h = 256;
        picture->tex = scene_textures->tex0;
        picture->brightness = 1.0f;
        picture->alpha = -1;
        picture->u = 0.3f;
        picture->u_size = 0.7f;
        picture->v = 0.3f;
        picture->v_size = 0.7f;
        render_draw_sprite_uv(picture);
    }
}
