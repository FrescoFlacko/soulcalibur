/* @unit 8c0e04e0-8c0e0620 -round=zero -speed */
#include "game/opening_scene.h"

int opening_faces_camera_step(Fighter *p, SceneState *s, float frame)
{
    CameraState *c;

    if (frame < 5.0f) {
        c = &g_camera_state;
        c->mode = 16;
        c->target_x = 0.0f;
        c->target_y = 1.0f;
        c->target_z = 0.0f;
        c->yaw = 0.0f;
        c->pitch = 0.0f;
        c->roll = 0.0f;
        c->distance = 4.0f;
    }
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_fire_camera_init(void)
{
    return 0;
}

int opening_fire_camera_step(Fighter *p, SceneState *s, float frame)
{
    CameraState *c;

    if (frame < 5.0f) {
        c = &g_camera_state;
        c->mode = 16;
        c->target_x = 0.0f;
        c->target_y = 1.0f;
        c->target_z = 0.0f;
        c->yaw = 0.0f;
        c->pitch = 0.0f;
        c->roll = 0.0f;
        c->distance = 4.0f;
    }
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_inferno_camera_init(void)
{
    return 0;
}

int opening_inferno_camera_step(Fighter *p, SceneState *s, float frame)
{
    CameraState *c;

    if (frame < 5.0f) {
        c = &g_camera_state;
        c->mode = 16;
        c->target_x = 0.0f;
        c->target_y = 1.0f;
        c->target_z = 0.0f;
        c->yaw = 0.0f;
        c->pitch = 0.0f;
        c->roll = 0.0f;
        c->distance = 4.0f;
    }
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_ivy_camera_init(void)
{
    CameraState *c = &g_camera_state;

    c->mode = 23;
    c->target_x = 0.0f;
    c->target_y = 1.0f;
    c->target_z = 0.0f;
    c->yaw = 0.0f;
    c->pitch = -0.01f;
    c->roll = 0.0f;
    c->distance = 4.0f;
    return 0;
}
