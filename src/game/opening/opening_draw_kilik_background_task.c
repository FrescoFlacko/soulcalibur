/* @unit 8c0def60-8c0df0c0 -round=zero -speed */
/* Opening: draws the background of Kilik's scene. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

extern float math_fraction(float x);

void opening_draw_kilik_background_task(void)
{
    Sprite sprite;
    Sprite *picture;
    SceneState *scene;
    Task *task;
    float sine;
    float cosine;
    float zoom_turn;
    float fade_turn;
    float size;
    float bright;
    float frames;
    float unused_frames;
    int z;

    task = g_task_current;
    scene = &g_opening_state;
    if (0.0f > (frames = task->frames))
        ;
    if (0.0f > frames)
        frames += 4294967296.0f;
    picture = &sprite;
    zoom_turn = math_fraction(frames * 6600.0f / 1000.0f);
    fade_turn = math_fraction((unsigned int)task->frames * 2000.0f / 1000.0f);
    fsca((int)(zoom_turn * SC_ANGLE_UNITS), &sine, &cosine);
    size = (sine / 37.0f + 1.0f) * 665.0f;
    fsca((int)(fade_turn * SC_ANGLE_UNITS), &sine, &cosine);
    bright = 1.0f - cosine / 7.0f;
    picture->x = (SC_SCREEN_WIDTH_F - size) / 2.0f;
    picture->y = (SC_SCREEN_HEIGHT_F - size) / 2.0f;
    picture->z = BACKDROP_DEPTH;
    picture->w = size;
    picture->h = size;
    picture->u = 256;
    picture->v = 256;
    picture->tex = scene->tex[0];
    picture->brightness = bright;
    picture->alpha = -1;
    picture->rotation = 0;
    render_draw_sprite(picture);
    task->frames++;
}
