/* @unit 8c0e0000-8c0e01e0 -round=zero -speed */
/* Opening: the camera that follows a fighter and the one that circles a head; the others are
   empty. */
#include "game/opening_scene.h"

int opening_fade_in_camera_step_stub(void)
{
    return 0;
}

int opening_tracking_camera_init(void)
{
    return 0;
}

int opening_tracking_camera_step(void)
{
    return 0;
}

int opening_spare_camera_init_stub(void)
{
    return 0;
}

int opening_spare_camera_step_stub(void)
{
    return 0;
}

int opening_head_orbit_camera_init(void)
{
    return 0;
}

int opening_head_orbit_camera_step(Fighter *fighter, SceneState *scene, float frame)
{
    CameraState *camera = &g_camera_state;
    Mtx *chest = (Mtx *)fighter->model->pose_matrices + 4;
    float k, distance;

    distance = 0.05f;
    if (frame < 1.0f) {
        camera->mode = 16;
        camera->target_x = 0.0f;
        camera->target_y = 0.0f;
        camera->target_z = 1.0f;
        camera->yaw = 0.0f;
        camera->pitch = 0.0f;
        camera->distance = distance;
        return 0;
    }
    if (frame < 5.0f) {
        Mtx *head = (Mtx *)(fighter->model->pose_matrices + 0x1840);
        camera->mode = 16;
        camera->target_x = head->m30;
        camera->target_y = head->m31;
        camera->target_z = head->m32;
        camera->yaw = 0.0f;
        camera->pitch = 0.0f;
        camera->distance = distance;
        return 0;
    }
    if (frame < 19.0f) {
        camera->mode = 16;
        camera->distance += 0.1f;
    }
    if (!(frame < 39.0f) && frame < 159.0f) {
        camera->mode = 16;
        camera->distance += 0.02f;
        camera->roll = 0.0f;
        camera->pitch += 0.000278f;
        camera->yaw += 0.008333333f;
    }
    if (!(frame < 159.0f) && frame < 355.0f) {
        k = (frame - 159.0f) / 200.0f;
        camera->target_x = chest->m30 * k + camera->target_x * (1.0f - k);
        camera->target_y = chest->m31 * k + camera->target_y * (1.0f - k);
        camera->target_z = chest->m32 * k + camera->target_z * (1.0f - k);
        camera->distance -= 0.018f;
    }
    if (!(frame < 355.0f))
        return 1;
    return 0;
}

int opening_unused_camera_stub_first(void)
{
    return 0;
}

int opening_unused_camera_stub_second(void)
{
    return 0;
}

int opening_unused_camera_stub_third(void)
{
    return 0;
}

int opening_unused_camera_stub_fourth(void)
{
    return 0;
}

int opening_unused_camera_stub_fifth(void)
{
    return 0;
}

int opening_unused_camera_stub_sixth(void)
{
    return 0;
}

int opening_mitsurugi_camera_init(void)
{
    camera_start_track(2);
    return 0;
}
