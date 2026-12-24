/* @unit 8c0da9c0-8c0db380 -round=zero -speed */
/* Opening: the scene with rows of moving letters in front of Sophitia; also Mitsurugi's
   background. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

extern char g_opening_sophitia_frame_task_name[];
void opening_draw_sophitia_frame_task(void);

typedef struct {
    char ch[64];
    char color[64];
} TextRow;

typedef struct {
    char pad_000[0x3B0];
    int width[256];
} Glyphs;

void opening_init_sophitia_frame_scene(void)
{
    SceneState *scene = &g_opening_state;
    SceneCam *cam = &scene->cam[0];
    char *image = cam->image_data;
    Task *task;

    palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_sophitia_frame_task,
                       g_opening_sophitia_frame_task_name);
}

void opening_draw_sophitia_frame_task(void)
{
    SceneState *scene = &g_opening_state;
    Quad quad;
    Sprite sprite;
    Sprite *tile;
    int j;
    int sel = 0;
    Quad *frame = &quad;
    int i;

    frame->x = 0.0f;
    frame->y = 0.0f;
    frame->z = 3.0f;
    frame->w = SC_SCREEN_WIDTH_F;
    frame->h = SC_SCREEN_HEIGHT_F;
    frame->u = 256;
    frame->v = 256;
    frame->tex = (float)scene->tex[0];
    frame->palette = 16;
    frame->brightness = 1.0f;
    frame->alpha = -48;
    frame->rotation = 0;
    render_draw_palette_sprite(frame);
    for (i = 0; i < 8; i++) {
        sel = sel == 1 ? 0 : 1;
        for (j = 0; j < 10; j++) {
            sel = sel == 1 ? 0 : 1;
            tile = &sprite;
            tile->x = j * 64.0f;
            tile->y = i * 64.0f;
            tile->z = BACKDROP_DEPTH;
            tile->w = 64.0f;
            tile->h = 64.0f;
            tile->tex = (float)scene->tex[sel + 1];
            tile->rotation = 0;
            tile->alpha = -1;
            tile->u = 64;
            tile->v = 64;
            tile->brightness = 1.0f;
            render_draw_sprite(tile);
        }
    }
}

/* Draws the background of Mitsurugi's scene: five rows of letters that run to the right. Every letter is drawn
 * twice, solid behind the fighter and half transparent before him. */
void opening_draw_mitsurugi_background_task(void)
{
    Task *task;
    TextRow *text;
    SceneState *state;
    Sprite sprite;
    Sprite *letter;
    float y, left, scroll;
    int row, column, i, index, glyph;

    task = g_task_current;
    text = (TextRow *)g_task_current_work;
    state = &g_opening_state;
    index = 0;
    scroll = (unsigned int)task->frames * 8.8f;
    for (row = 0; row < 5; row++) {
        column = 0;
        y = row * 86.0f + 15.0f;
        for (; column < 5; column++) {
            left = column * 65.0f;
            for (i = 0; i < 2485; i += 355) {
                float x;
                glyph = text->ch[index];
                x = left - i + scroll + 30.0f;
                if (x > -100.0f && x < SC_SCREEN_WIDTH_F) {
                    letter = &sprite;
                    letter->x = x;
                    letter->y = y;
                    letter->z = BACKDROP_DEPTH;
                    letter->w = 60.0f;
                    letter->h = 81.0f;
                    letter->tex = ((Glyphs *)state)->width[glyph];
                    letter->rotation = text->color[index];
                    letter->alpha = SC_COLOR_MAX;
                    letter->u = 64;
                    letter->v = 64;
                    letter->brightness = 1.0f;
                    render_draw_sprite(letter);
                    letter->x = x;
                    letter->y = y;
                    letter->z = 3.0f;
                    letter->w = 60.0f;
                    letter->h = 81.0f;
                    letter->tex = ((Glyphs *)state)->width[glyph];
                    letter->rotation = text->color[index];
                    letter->alpha = 0x80;
                    letter->u = 64;
                    letter->v = 64;
                    letter->brightness = 1.0f;
                    render_draw_sprite(letter);
                }
                if (0) /* SHC regalloc barrier */
                    debug_print_stub(0, i, i);
                index++;
                if (index > 63)
                    index = 0;
            }
        }
    }
    task->frames++;
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, 60.0f, 1.0f, 1.0f);
}
