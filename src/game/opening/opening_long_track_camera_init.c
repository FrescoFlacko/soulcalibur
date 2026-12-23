/* @unit 8c0dff60-8c0e0000 -round=zero -speed */
#include "game/opening_scene.h"

int opening_long_track_camera_init(void)
{
    return 0;
}

int opening_long_track_camera_step(Fighter *p)
{
    SceneState *s = &g_opening_state;

    if (s->camera_frame < 1980.0f)
        camera_play_track(p, s->camera_frame);
    return 0;
}

int opening_flying_weapon_camera_init(void)
{
    return 0;
}

int opening_flying_weapon_camera_step(Fighter *p)
{
    SceneState *s = &g_opening_state;

    if (s->camera_frame < 1950.0f)
        camera_play_track(p, s->camera_frame);
    return 0;
}

int opening_fade_in_camera_init_stub(void)
{
    return 0;
}
