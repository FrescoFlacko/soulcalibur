/* @unit 8c0ccbe0-8c0cccc0 -round=zero -speed */
/* Which side of the fighters the camera is on, and a vector helper. */
#include "game/raw_access.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char pad_000[0x13C];
    float eye_x, eye_y, eye_z;
} Camera;

typedef struct {
    char pad_0000[0x5DB0];
    Mtx *root_matrix;
    char pad_5DB4[0x86DC - 0x5DB4];
} Fighter;

extern Camera g_camera_state;
extern Fighter g_fighters[2];
extern void debug_print_stub(char *fmt, ...);

/* Which side of the line through the two fighters the camera is on. */
int camera_get_fighter_line_side(void)
{
    Fighter *first;
    Fighter *second;
    Fighter *p;
    Camera *cam;
    Mtx *root;
    float first_x, first_z, second_x, second_z;

    first = p = &g_fighters[0];
    root = p->root_matrix;
    first_x = root->m30;
    first_z = root->m32;
    second = p = &g_fighters[1];
    root = p->root_matrix;
    second_x = root->m30;
    second_z = root->m32;
    cam = &g_camera_state;
    if ((first_x - second_x) * (cam->eye_z - second_z) -
            (first_z - second_z) * (cam->eye_x - second_x) >
        0.0f)
        return 0;
    return 1;
    /* debug print, compiled out; it keeps a and b in memory */
    if (0)
        debug_print_stub(0, &first, &second); /* SHC regalloc barrier */
}

/* Offset of length len in the direction pitch, yaw (in turns). */
void math_vector_from_pitch_yaw(Vec3 *out, float len, float pitch, float yaw)
{
    float sin_pitch_y, cos_pitch_y, cos_x, sin_x;

    fsca((int)(yaw * SC_ANGLE_UNITS), &sin_pitch_y, &cos_pitch_y);
    fsca((int)(pitch * SC_ANGLE_UNITS), &sin_x, &cos_x);
    out->x = len * sin_x * cos_pitch_y;
    out->y = -(len * sin_pitch_y);
    out->z = len * cos_x * cos_pitch_y;
}
