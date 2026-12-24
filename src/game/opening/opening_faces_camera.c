/* @unit 8c0e04e0-8c0e0620 -round=zero -speed */
/* Opening: camera moves of the faces, fire and inferno scenes. */
#include "game/opening_scene.h"

int opening_faces_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    CameraState *camera;

    if (frame < 5.0f) {
        camera = &g_camera_state;
        camera->mode = 16;
        camera->target_x = 0.0f;
        camera->target_y = 1.0f;
        camera->target_z = 0.0f;
        camera->yaw = 0.0f;
        camera->pitch = 0.0f;
        camera->roll = 0.0f;
        camera->distance = 4.0f;
    }
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_fire_camera_init(void)
{
    return 0;
}

int opening_fire_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    CameraState *camera;

    if (frame < 5.0f) {
        camera = &g_camera_state;
        camera->mode = 16;
        camera->target_x = 0.0f;
        camera->target_y = 1.0f;
        camera->target_z = 0.0f;
        camera->yaw = 0.0f;
        camera->pitch = 0.0f;
        camera->roll = 0.0f;
        camera->distance = 4.0f;
    }
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_inferno_camera_init(void)
{
    return 0;
}

int opening_inferno_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    CameraState *camera;

    if (frame < 5.0f) {
        camera = &g_camera_state;
        camera->mode = 16;
        camera->target_x = 0.0f;
        camera->target_y = 1.0f;
        camera->target_z = 0.0f;
        camera->yaw = 0.0f;
        camera->pitch = 0.0f;
        camera->roll = 0.0f;
        camera->distance = 4.0f;
    }
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_ivy_camera_init(void)
{
    CameraState *camera = &g_camera_state;

    camera->mode = 23;
    camera->target_x = 0.0f;
    camera->target_y = 1.0f;
    camera->target_z = 0.0f;
    camera->yaw = 0.0f;
    camera->pitch = -0.01f;
    camera->roll = 0.0f;
    camera->distance = 4.0f;
    return 0;
}
