/* @unit 8c0d5f80-8c0d5fc0 -round=zero -speed */
/* Opening: is one of the first two scenes, the logos, on? */
#include "game/opening_scene.h"

int opening_is_logo_scene(void)
{
    SceneState *scene = &g_opening_state;

    if (scene->cur < 2)
        return 1;
    return 0;
}
