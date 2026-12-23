/* @unit 8c0c7e60-8c0c7f00 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    char pad_0000[0x5DB8];
    Mtx *unk_5DB8;
    char pad_5DBC[0x78F8 - 0x5DBC];
    float ry;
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

void camera_setup_continue_view(void)
{
    ContinueFighter *p = (ContinueFighter *)&g_fighters[g_continue_side];
    CameraData *c = (CameraData *)&g_camera_state;

    c->previous_mode = -1;
    c->mode = 23;
    c->yaw = p->ry - 0.625f;
    c->target_x = p->unk_5DB8->m30;
    c->target_z = p->unk_5DB8->m32;
    c->target_y = (0.6f > p->unk_5DB8->m31) ? 0.6f : p->unk_5DB8->m31;
    c->blend_rate = 1.0f;
    c->unk_08 = 0;
}
