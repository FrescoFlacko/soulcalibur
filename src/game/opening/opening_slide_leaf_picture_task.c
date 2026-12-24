/* @unit 8c0df540-8c0df620 -round=zero -speed */
/* Opening: a large picture of leaves that crosses the screen in 40 frames. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

void opening_leaf_noop_stub(void)
{
}

void opening_slide_leaf_picture_task(void)
{
    SceneState *scene;
    Task *task;
    Quad quad;
    Quad *picture;
    int frames;

    /* debug print, compiled out */
    if (0)
        debug_print_stub(0, quad); /* SHC regalloc barrier */
    task = g_task_current;
    scene = &g_opening_state;
    picture = &quad;
    frames = task->frames;
    picture->x = -(frames * 46.0f) + SC_SCREEN_WIDTH_F;
    picture->y = frames * 42.0f + -1200.0f;
    picture->z = 10.001f;
    picture->w = 1200.0f;
    picture->h = 1200.0f;
    picture->u = 256;
    picture->v = 256;
    picture->tex = (float)scene->tex[1];
    picture->brightness = 1.0f;
    picture->palette = 16;
    picture->alpha = -2;
    picture->rotation = 0;
    render_draw_palette_sprite(picture);
    if (TASK_FRAMES(task) > 40)
        task_destroy(task, SC_TASK_END);
    task->frames++;
}
