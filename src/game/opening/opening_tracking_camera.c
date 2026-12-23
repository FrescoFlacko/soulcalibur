/* @unit 8c0e0000-8c0e01e0 -round=zero -speed */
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

int opening_head_orbit_camera_step(Fighter *p, SceneState *s, float frame)
{
    CameraState *c = &g_camera_state;
    Mtx *m = (Mtx *)p->model->pose_matrices + 4;
    float k, d;

    d = 0.05f;
    if (frame < 1.0f) {
        c->mode = 16;
        c->target_x = 0.0f;
        c->target_y = 0.0f;
        c->target_z = 1.0f;
        c->yaw = 0.0f;
        c->pitch = 0.0f;
        c->distance = d;
        return 0;
    }
    if (frame < 5.0f) {
        Mtx *h = (Mtx *)(p->model->pose_matrices + 0x1840);
        c->mode = 16;
        c->target_x = h->m30;
        c->target_y = h->m31;
        c->target_z = h->m32;
        c->yaw = 0.0f;
        c->pitch = 0.0f;
        c->distance = d;
        return 0;
    }
    if (frame < 19.0f) {
        c->mode = 16;
        c->distance += 0.1f;
    }
    if (!(frame < 39.0f) && frame < 159.0f) {
        c->mode = 16;
        c->distance += 0.02f;
        c->roll = 0.0f;
        c->pitch += 0.000278f;
        c->yaw += 0.008333333f;
    }
    if (!(frame < 159.0f) && frame < 355.0f) {
        k = (frame - 159.0f) / 200.0f;
        c->target_x = m->m30 * k + c->target_x * (1.0f - k);
        c->target_y = m->m31 * k + c->target_y * (1.0f - k);
        c->target_z = m->m32 * k + c->target_z * (1.0f - k);
        c->distance -= 0.018f;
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
