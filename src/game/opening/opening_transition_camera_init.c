/* @unit 8c0dff00-8c0dff60 -round=zero -speed */
/* Opening: cameras between scenes and of the logos; only the logo track moves. */
#include "game/opening_scene.h"

int opening_transition_camera_init(void)
{
    return 0;
}

int opening_transition_camera_step(void)
{
    return 0;
}

int opening_name_logo_camera_init(void)
{
    return 0;
}

int opening_name_logo_camera_step(void)
{
    return 0;
}

int opening_logo_track_camera_init(void)
{
    return 0;
}

int opening_logo_track_camera_step(Fighter *fighter)
{
    SceneState *scene = &g_opening_state;

    if (scene->camera_frame < 1470.0f)
        camera_play_track(fighter, scene->camera_frame);
    return 0;
}
