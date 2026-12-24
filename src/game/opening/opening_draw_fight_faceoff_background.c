/* @unit 8c0de940-8c0debc0 -round=zero -speed */
/* Opening: the background of the face-off, with black bars above and below. */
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
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    char pad_000[0x3B0];
    int tex0;
    int tex1;
    int tex2;
    int tex3;
} SceneTextures;

extern SceneTextures g_opening_state;
extern Box g_opening_gradient_box;
extern unsigned int g_opening_gradient_colors[4];
extern void render_draw_sprite_uv(Sprite *s);
extern void render_gradient_box(Box *box, unsigned int *color, int a, int b);

/* Draws the backgrounds of the face-off; t is the frame. Three close-ups with a part of a texture each, then the
 * wide view with black bars above and below. */
void opening_draw_fight_faceoff_background(int time)
{
    Sprite sprite;
    SceneTextures *state = &g_opening_state;
    Sprite *picture = &sprite;

    if (time <= 17) {
        picture->x = 0.0f;
        picture->y = 0.0f;
        picture->z = BACKDROP_DEPTH;
        picture->w = SC_SCREEN_WIDTH_F;
        picture->h = SC_SCREEN_HEIGHT_F;
        picture->tex_w = 256;
        picture->tex_h = 256;
        picture->tex = state->tex2;
        picture->brightness = 1.0f;
        picture->alpha = -1;
        picture->u = 0.0f;
        picture->u_size = 0.5f;
        picture->v = 0.5f;
        picture->v_size = 1.0f;
        render_draw_sprite_uv(picture);
    }
    if (time > 17 && time <= 33) {
        picture->x = 0.0f;
        picture->y = 0.0f;
        picture->z = BACKDROP_DEPTH;
        picture->w = SC_SCREEN_WIDTH_F;
        picture->h = SC_SCREEN_HEIGHT_F;
        picture->tex_w = 256;
        picture->tex_h = 256;
        picture->tex = state->tex0;
        picture->brightness = 1.0f;
        picture->alpha = -1;
        picture->u = 0.0f;
        picture->u_size = 1.0f;
        picture->v = 0.6f;
        picture->v_size = 0.8f;
        render_draw_sprite_uv(picture);
    }
    if (time > 33 && time <= 114) {
        picture->x = 0.0f;
        picture->y = 0.0f;
        picture->z = BACKDROP_DEPTH;
        picture->w = SC_SCREEN_WIDTH_F;
        picture->h = SC_SCREEN_HEIGHT_F;
        picture->tex_w = 256;
        picture->tex_h = 256;
        picture->tex = state->tex0;
        picture->brightness = 1.0f;
        picture->alpha = -1;
        picture->u = 0.0f;
        picture->u_size = 1.0f;
        picture->v = 0.0f;
        picture->v_size = 0.5f;
        render_draw_sprite_uv(picture);
    }
    if (time > 114) {
        picture->x = 0.0f;
        picture->y = 0.0f;
        picture->z = BACKDROP_DEPTH;
        picture->w = SC_SCREEN_WIDTH_F;
        picture->h = 326.0f;
        picture->tex_w = 256;
        picture->tex_h = 256;
        picture->tex = state->tex3;
        picture->brightness = 1.0f;
        picture->alpha = -1;
        picture->u = 0.0f;
        picture->u_size = 1.0f;
        picture->v = 0.0f;
        picture->v_size = 1.0f;
        render_draw_sprite_uv(picture);
        {
            Box *bar = &g_opening_gradient_box;
            bar->x = 0.0f;
            bar->y = 0.0f;
            bar->z = 0.002f;
            bar->w = SC_SCREEN_WIDTH_F;
            bar->h = 150.0f;
            g_opening_gradient_colors[0] = SC_COLOR_BLACK;
            g_opening_gradient_colors[1] = SC_COLOR_BLACK;
            g_opening_gradient_colors[2] = SC_COLOR_BLACK;
            g_opening_gradient_colors[3] = SC_COLOR_BLACK;
            render_gradient_box(bar, g_opening_gradient_colors, SC_LIST_OPAQUE, 1);
        }
        {
            Box *bar = &g_opening_gradient_box;
            bar->x = 0.0f;
            bar->y = 326.0f;
            bar->z = 100.001f;
            bar->w = SC_SCREEN_WIDTH_F;
            bar->h = 200.0f;
            g_opening_gradient_colors[0] = SC_COLOR_BLACK;
            g_opening_gradient_colors[1] = SC_COLOR_BLACK;
            g_opening_gradient_colors[2] = SC_COLOR_BLACK;
            g_opening_gradient_colors[3] = SC_COLOR_BLACK;
            render_gradient_box(bar, g_opening_gradient_colors, SC_LIST_OPAQUE, 1);
        }
    }
}
