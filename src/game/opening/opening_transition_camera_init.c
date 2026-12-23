/* @unit 8c0dff00-8c0dff60 -round=zero -speed */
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

int opening_logo_track_camera_step(Fighter *p)
{
    SceneState *s = &g_opening_state;

    if (s->camera_frame < 1470.0f)
        camera_play_track(p, s->camera_frame);
    return 0;
}
