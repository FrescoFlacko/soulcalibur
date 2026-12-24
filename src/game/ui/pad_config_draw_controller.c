/* @unit 8c0bd340-8c0bd640 -round=zero -speed */
/* Options: the turning controller of the pad settings. */
#include "game/sc_ui_defs.h"

typedef struct {
    float xx, xy, xz, xw;
    float yx, yy, yz, yw;
    float zx, zy, zz, zw;
    float x, y, z, w;
} Mtx;

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    int unk_00[4];
    short rx, ry, rz, unk_16; /* 0x10 */
    short x, y, z; /* 0x18, 1/16000 */
    short parent; /* 0x1E */
} Bone;

typedef struct {
    int unk_00[3];
    Mtx *matrix; /* 0x0C */
    int unk_10[3];
    short count; /* 0x1C */
    short unk_1E;
    Bone bone[1]; /* 0x20 */
} Model;

extern Model *g_option_models[];
extern Vec3 g_effect_scratch_vec;
extern int g_system_blink_8;
extern int g_option_model_light[];
extern void math_mtx_rot_zyx_bams(Mtx *matrix, int x, int y, int z);
extern void math_mtx_mul(Mtx *to, Mtx *parent, Mtx *from);
extern void math_matrix_scale_axes(Mtx *matrix, Vec3 *scale);
extern void model_draw_shape_old_format(Model *model, int *skin);

/* Pose and draw the controller model, with the pressed button standing out. */
void pad_config_draw_controller(float turn, int side, int kind, int button, int tilt)
{
    float z;
    register Vec3 *scale;
    float x;
    Model *model;
    int lean;
    Mtx *matrices;
    Mtx *matrix;
    register Bone *bone;
    int i;
    int angle;
    unsigned int parts;

    model = g_option_models[kind];
    matrices = model->matrix;
    parts = 0;
    if (button == 0x200)
        parts |= 2;
    if (button == 0x100)
        parts |= 4;
    if (button == 0x80 || button == 8)
        parts |= 8;
    if (button == 0x40)
        parts |= 0x10;
    if (button == 0x20)
        parts |= 0x20;
    if (button == 0x10 || button == 4)
        parts |= 0x40;
    if (button == 0x8000)
        parts |= 0x80;
    bone = model->bone;
    scale = &g_effect_scratch_vec;
    i = 0;
    angle = turn * SC_ANGLE_UNITS;
    x = side * 0.32f + -0.16f;
    while (i < model->count) {
        if (i == 0) {
            z = -(tilt * 0.1f);
            if (side)
                tilt = -tilt;
            lean = -(tilt << 11);
            math_mtx_rot_zyx_bams(matrix = &matrices[i], bone->rx + lean, bone->ry + angle,
                                  bone->rz + lean / 2);
            matrix->x = x;
            matrix->y = 0.97f;
            matrix->xw = matrix->yw = matrix->zw = 1.0f;
            if (kind == 1) {
                matrices[i].z = z + 0.1f;
                scale->x = scale->y = scale->z = 0.6f;
                math_matrix_scale_axes(&matrices[i], scale);
            } else
                matrices[i].z = z + 0.0f;
        } else {
            math_mtx_rot_zyx_bams(matrix = &matrices[i], bone->rx, bone->ry, bone->rz);
            matrices[i].x = bone->x / SC_BONE_POSITION_ONE;
            matrices[i].y = bone->y / SC_BONE_POSITION_ONE;
            matrices[i].z = bone->z / SC_BONE_POSITION_ONE;
            matrices[i].xw = matrices[i].yw = matrices[i].zw = matrices[i].w = 1.0f;
            math_mtx_mul(matrix, &matrices[bone->parent], matrix);
            if ((parts & 1) && g_system_blink_8) {
                scale->x = scale->y = 1.0f;
                if (button == 4 || button == 8)
                    scale->z = 1.4f;
                else
                    scale->z = 2.0f;
                math_matrix_scale_axes(matrix, scale);
            }
        }
        i++;
        parts >>= 1;
        bone++;
    }
    model_draw_shape_old_format(model, g_option_model_light);
}
