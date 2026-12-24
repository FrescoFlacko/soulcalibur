/* @unit 8c0de000-8c0de720 -round=zero -speed */
/* Opening: draws the background of Edge Master's scene. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

/* Draws the background of Edge Master's scene: fifteen tall pictures that pass from right to left, brightest in
 * the middle of the screen, over a chequered floor of two textures. */
void opening_draw_edge_master_background_task(void)
{
    Task *task;
    SceneState *state;
    int i;
    int j;
    int k;
    int tile;
    float scroll;

    if (0) /* SHC regalloc barrier */
        task->frames++;
    task = g_task_current;
    state = &g_opening_state;
    scroll = (unsigned int)g_task_current->frames * 6.0f;
    tile = 1;
    for (i = 0; i < 15; i++) {
        Quad quad;
        Quad *picture = &quad;
        float center;
        float brightness;
        picture->x = i * 160.0f - scroll + SC_SCREEN_WIDTH_F;
        picture->y = 32.0f;
        picture->z = BACKDROP_DEPTH;
        picture->w = 160.0f;
        picture->h = 380.0f;
        picture->u = 128;
        picture->v = 256;
        picture->tex = state->tex[i];
        picture->palette = 16;
        center = picture->x + 80.0f;
        if (center <= 320.0f)
            brightness = 1.0f - (320.0f - center) / 320.0f;
        else
            brightness = 1.0f - (center - SC_SCREEN_CENTER_X) / 320.0f;
        if (center < 81.0f || center > 561.0f)
            brightness = 0.0001f;
        picture->brightness = brightness;
        picture->alpha = -2;
        picture->rotation = 0;
        render_draw_palette_sprite(picture);
    }
    /* The tiles behind them. */
    for (k = 0; k < 4; k++) {
        Sprite quad;
        Sprite *picture = &quad;
        for (j = 0; j < 5; j++) {
            picture->x = j * 128.0f;
            picture->y = k * 128.0f;
            picture->z = BACKDROP_DEPTH;
            picture->w = 128.0f;
            picture->h = 128.0f;
            picture->u = 128;
            picture->v = 128;
            picture->tex = state->tex[tile + 15];
            picture->brightness = 1.0f;
            picture->alpha = -1;
            picture->rotation = 0;
            render_draw_sprite(picture);
            tile = 1 - tile;
        }
    }
    task->frames++;
}
