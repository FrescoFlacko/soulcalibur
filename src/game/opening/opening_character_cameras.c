/* @unit 8c0e01e0-8c0e03e0 -round=zero -speed */
/* Opening: camera moves of the character scenes, from Mitsurugi to Kilik. */
#include "game/opening_scene.h"

int opening_mitsurugi_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_nightmare_camera_init(void)
{
    return 0;
}

int opening_nightmare_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    CameraState *camera = &g_camera_state;

    if (frame < 5.0f) {
        camera->mode = 16;
        camera->target_x = 0.0f;
        camera->target_y = 1.45f;
        camera->target_z = 0.0f;
        camera->yaw = 0.0f;
        camera->pitch = 0.0f;
        camera->roll = 0.0f;
        camera->distance = 1.0f;
        return 0;
    }
    if (frame > 20.0f && frame < 356.0f) {
        camera->target_y -= 0.00089f;
        camera->distance += 0.015f;
    }
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_astaroth_camera_init(void)
{
    return 0;
}

int opening_astaroth_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    CameraState *camera = &g_camera_state;

    if (frame < 5.0f) {
        camera->mode = 16;
        camera->target_x = 0.0f;
        camera->target_y = 1.0f;
        camera->target_z = 0.0f;
        camera->yaw = 0.0f;
        camera->pitch = 0.0f;
        camera->roll = 0.0f;
        camera->distance = 5.0f;
        return 0;
    }
    if (frame > 20.0f && frame < 356.0f) {
        camera->target_y += 0.00089f;
        camera->distance -= 0.012f;
    }
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_xianghua_camera_init(void)
{
    camera_start_track(0);
    return 0;
}

int opening_xianghua_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    if (!(frame < 350.0f))
        return 1;
    return 0;
}

int opening_edge_master_camera_init(void)
{
    camera_start_track(10);
    return 0;
}

int opening_edge_master_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    if (!(frame < 356.0f))
        return 1;
    return 0;
}

int opening_kilik_camera_init(void)
{
    camera_start_track(3);
    return 0;
}

int opening_kilik_camera_step(Fighter *fighter, SceneState *scene, float frame)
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

int opening_lady_camera_init(void)
{
    camera_start_track(13);
    return 0;
}
