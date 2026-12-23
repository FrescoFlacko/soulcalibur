/* @unit 8c0d5f80-8c0d5fc0 -round=zero -speed */
#include "game/opening_scene.h"

int opening_is_logo_scene(void)
{
    SceneState *s = &g_opening_state;

    if (s->cur < 2)
        return 1;
    return 0;
}
