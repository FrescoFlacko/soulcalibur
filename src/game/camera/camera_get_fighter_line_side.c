/* @unit 8c0ccbe0-8c0cccc0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    char pad_000[0x13C];
    float eye_x, eye_y, eye_z;
} Camera;

typedef struct {
    char pad_0000[0x5DB0];
    Mtx *hip_matrix;
    char pad_5DB4[0x86DC - 0x5DB4];
} Fighter;

extern Camera g_camera_state;
extern Fighter g_fighters[2];
extern void debug_print_stub(char *fmt, ...);

/* Which side of the line through the two fighters the camera is on. */
int camera_get_fighter_line_side(void)
{
    Fighter *a;
    Fighter *b;
    Fighter *p;
    Camera *cam;
    Mtx *m;
    float ax, az, bx, bz;

    a = p = &g_fighters[0];
    m = p->hip_matrix;
    ax = m->m30;
    az = m->m32;
    b = p = &g_fighters[1];
    m = p->hip_matrix;
    bx = m->m30;
    bz = m->m32;
    cam = &g_camera_state;
    if ((ax - bx) * (cam->eye_z - bz) - (az - bz) * (cam->eye_x - bx) > 0.0f)
        return 0;
    return 1;
    /* debug print, compiled out; it keeps a and b in memory */
    if (0) debug_print_stub(0, &a, &b);
}

/* Offset of length len in the direction pitch, yaw (in turns). */
void math_vector_from_pitch_yaw(Vec3 *v, float len, float pitch, float yaw)
{
    float sy, cy, cx, sx;

    fsca((int)(yaw * 65536.0f), &sy, &cy);
    fsca((int)(pitch * 65536.0f), &sx, &cx);
    v->x = len * sx * cy;
    v->y = -(len * sy);
    v->z = len * cx * cy;
}
