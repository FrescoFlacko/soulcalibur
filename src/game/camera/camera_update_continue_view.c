/* @unit 8c0c7f00-8c0c8020 -round=zero -speed */
/* Runs the camera of the continue screen. */
#include "game/opening_scene.h"

extern int g_continue_side;
extern void camera_ease_target(float x, float y, float z, float rate);

#define CONTINUE_YAW_STEP 0.00146484375f
#define CONTINUE_PITCH_STEP 0.0001f /* rises to look down from above */
#define CONTINUE_PITCH_SWAY 0.01f
#define CONTINUE_START_PITCH (-0.04f)
#define CONTINUE_MIN_PITCH (-0.49f)
#define CONTINUE_DISTANCE_SWAY 3.0f
#define CONTINUE_DISTANCE 2.5f
#define CONTINUE_MIN_HEIGHT 0.6f
#define CONTINUE_EASE_RATE 0.001f

void camera_update_continue_view(void)
{
    Fighter *p;
    float unused_c1, unused_c2, pitch_sine, distance_sine;
    int pitch_angle;
    int distance_angle;
    CameraState *camera;
    Mtx *root;
    float y, rate;
    if (0)
        debug_print_stub(0, 0); /* SHC regalloc barrier */
    p = &g_fighters[g_continue_side];
    camera = &g_camera_state;
    distance_angle = 0;
    pitch_angle = distance_angle;
    camera->unk_08++;
    camera->yaw += CONTINUE_YAW_STEP;
    fsca((short)pitch_angle, &pitch_sine, &unused_c1);
    camera->pitch = -(camera->unk_08 * CONTINUE_PITCH_STEP) + pitch_sine * CONTINUE_PITCH_SWAY +
                    CONTINUE_START_PITCH;
    if (CONTINUE_MIN_PITCH > camera->pitch)
        camera->pitch = CONTINUE_MIN_PITCH;
    if (0)
        distance_angle = 1; /* SHC regalloc barrier */
    fsca((short)distance_angle, &distance_sine, &unused_c2);
    camera->distance = distance_sine * CONTINUE_DISTANCE_SWAY + CONTINUE_DISTANCE;
    if (0)
        debug_print_stub(0, 0); /* SHC regalloc barrier */
    y = CONTINUE_MIN_HEIGHT;
    rate = CONTINUE_EASE_RATE;
    root = (Mtx *)p->last_root_matrix;
    camera_ease_target(root->m30, y > root->m31 ? y : root->m31, root->m32, rate);
}
