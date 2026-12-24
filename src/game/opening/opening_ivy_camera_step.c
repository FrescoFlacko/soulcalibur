/* @unit 8c0e0620-8c0e0660 @fill nop:00 -round=zero -speed */
/* Opening: the end of Ivy's camera move, after 356 frames. */
#include "game/opening_scene.h"

int opening_ivy_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    if (!(frame < 356.0f))
        return 1;
    return 0;
}
