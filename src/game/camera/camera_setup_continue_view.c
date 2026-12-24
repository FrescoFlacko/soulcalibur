/* @unit 8c0c7e60-8c0c7f00 -round=zero -speed */
/* Sets up the camera of the continue screen. */
#include "game/opening_scene.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char pad_0000[0x5DB8];
    Mtx *last_root_matrix;
    char pad_5DBC[0x78F8 - 0x5DBC];
    float angle;
    char pad_78FC[0x86DC - 0x78FC];
} ContinueFighter;

typedef struct {
    int mode;
    int frame;
    int unk_08;
    char pad_0C[0x48 - 0x0C];
    float target_x, target_y, target_z;
    char pad_54[0x7C - 0x54];
    float yaw;
    int yaw_step;
    float blend_rate;
    char pad_88[0xA4 - 0x88];
    int previous_mode;
} CameraData;

extern int g_continue_side;

#define CONTINUE_VIEW_YAW 0.625f /* seen from the fighter's front */
#define CONTINUE_VIEW_MIN_HEIGHT 0.6f

void camera_setup_continue_view(void)
{
    ContinueFighter *p = (ContinueFighter *)&g_fighters[g_continue_side];
    CameraData *camera = (CameraData *)&g_camera_state;

    camera->previous_mode = -1;
    camera->mode = SC_CAM_MANUAL;
    camera->yaw = p->angle - CONTINUE_VIEW_YAW;
    camera->target_x = p->last_root_matrix->m30;
    camera->target_z = p->last_root_matrix->m32;
    camera->target_y = (CONTINUE_VIEW_MIN_HEIGHT > p->last_root_matrix->m31)
                           ? CONTINUE_VIEW_MIN_HEIGHT
                           : p->last_root_matrix->m31;
    camera->blend_rate = 1.0f;
    camera->unk_08 = 0;
}
