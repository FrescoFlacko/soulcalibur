/* @unit 8c01e440-8c01e560 @fill NOP:00 -round=zero -speed */
/* Draws the subtitle of a win quote. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

extern GameState g_match;

typedef struct {
    float x, y, w, h, z;
} Box;
extern char k_fmt_subtitle_text[];
extern void render_fill_box(Box *box, int color, int mode);
extern void text_printf_centered(float x, float y, char *fmt, ...);

void subtitle_draw(void)
{
    GameState *game = &g_match;
    Box box;
    int alpha;
    int max;
    int color;

    switch (game->scene) {
    case SC_SCENE_INTRO_BOTH:
    case SC_SCENE_INTRO_NEW_FIGHTER:
    case SC_SCENE_GAME_OVER:
    case SC_SCENE_CONTINUE:
    case SC_SCENE_NAME_ENTRY:
        return;
    }
    if (game->subtitle_state != 1)
        return;
    max = 255;
    alpha = game->subtitle_time * 4;
    alpha = alpha > max ? max : alpha;
    color = alpha << 24 | 0xe8e8e8;
    box.x = 0.0f;
    box.y = 402.0f;
    box.w = SC_SCREEN_WIDTH_F;
    box.h = 34.0f;
    box.z = 1851.8519f;
    render_fill_box(&box, alpha / 2 << 24, SC_LIST_TRANSLUCENT);
    if (alpha > 0)
        text_printf_centered(SC_SCREEN_CENTER_X, 410.0f, k_fmt_subtitle_text, color, 2000.00013f, 1,
                             game->subtitle_text);
    game->subtitle_time++;
}
