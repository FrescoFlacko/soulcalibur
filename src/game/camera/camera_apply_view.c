/* @unit 8c0c8960-8c0c9740 @fill NOP:00 -round=zero -speed */
#include "game/raw_access.h"

#define IS_NANV(f) (*(int *)&(f) == nan)
#define IS_NAN(f) (*(int *)&(f) == 0x7FBFFFFF)

typedef struct {
    float m[16];
} Matrix;

typedef struct {
    int mode;
    char frame[0x48 - 0x04];
    float target_x, target_y, target_z;
    char pad_54[0x58 - 0x54];
    float distance, min_distance, max_distance, distance_step;
    float pitch, min_pitch, max_pitch, pitch_step;
    int keep_above_ground;
    float yaw, yaw_step;
    char blend_rate[0x90 - 0x84];
    int shake_state;
    float shake_x, shake_y, shake_z;       /* step: sideways, up, forward */
    float shake_decay;
    char previous_mode[0xA8 - 0xA4];
    float roll;
    char pad_AC[0xB8 - 0xAC];
    float sway_pitch, sway_yaw, sway_roll;
    float offset_x, offset_y, offset_z;
    char pad_D0[0xD4 - 0xD0];
    float distance_offset;
    float smoothed_x, smoothed_y, smoothed_z;
    char pad_E4[0xE8 - 0xE4];
    float smoothed_distance, smoothed_pitch, smoothed_yaw, smoothed_roll;
    char pad_F8[0xFC - 0xF8];
    float view_pitch, view_yaw, view_roll;     /* angles */
    char pad_108[0x10C - 0x108];
    union { Matrix m; struct { float r[12]; float x, y, z, w; } v; } u;
    char throw_shot_override[0x40];
} CameraData;

typedef struct {
    char pad_000[0x118];
    int paused;
    char pad_11C[0x434 - 0x11C];
    int vblank_parity;
} System;

extern CameraData g_camera_state;
extern System g_system;
extern int g_camera_move_mode;
extern void math_mtx_rot_zxy_inverse(Matrix *m, float x, float y, float z);
extern float math_wrap_half_turn(float a);
typedef struct { int a, b; int c[2]; } Pad;
extern Pad g_system_pads;
extern float math_fraction(float x);
extern float atan2f(float y, float x);
extern float math_atan2_turns(float y, float x);
extern void camera_reset_view(void);
void camera_wrap_angles(void);

void camera_apply_smoothed(float a, float b)
{
    CameraData *cs;
    int bad = 0;
    float dist;
    float s2, c2, s1, c1;
    volatile float d;
    float e, f, g, h, x, y, z, t, u, v;

    camera_wrap_angles();
    if ((cs = &g_camera_state, IS_NAN(cs->pitch))) bad = 1;
    if (IS_NAN(cs->yaw)) bad = 1;
    if (IS_NAN(cs->roll)) bad = 1;
    if (IS_NAN(cs->pitch_step)) bad = 1;
    if (IS_NAN(cs->yaw_step)) bad = 1;
    if (IS_NAN(cs->u.v.x)) bad = 1;
    if (IS_NAN(cs->u.v.y)) bad = 1;
    if (IS_NAN(cs->u.v.z)) bad = 1;
    if (IS_NAN(cs->u.v.r[0])) bad = 1;
    if (IS_NAN(cs->u.v.r[1])) bad = 1;
    if (IS_NAN(cs->u.v.r[2])) bad = 1;
    if (IS_NAN(cs->u.v.r[3])) bad = 1;
    if (IS_NAN(cs->u.v.r[4])) bad = 1;
    if (IS_NAN(cs->u.v.r[5])) bad = 1;
    if (IS_NAN(cs->u.v.r[6])) bad = 1;
    if (IS_NAN(cs->u.v.r[7])) bad = 1;
    if (IS_NAN(cs->u.v.r[8])) bad = 1;
    if (IS_NAN(cs->u.v.r[9])) bad = 1;
    if (IS_NAN(cs->u.v.r[10])) bad = 1;
    if (IS_NAN(cs->u.v.r[11])) bad = 1;
    if (IS_NAN(cs->u.v.w)) bad = 1;
    if (IS_NAN(cs->target_x)) bad = 1;
    if (IS_NAN(cs->target_y)) bad = 1;
    if (IS_NAN(cs->target_z)) bad = 1;
    if (IS_NAN(cs->distance_step)) bad = 1;
    if (IS_NAN(cs->distance_offset)) bad = 1;
    if (bad == 1) {
        camera_reset_view();
    } else {
        t = 0.0f > a ? 0.0f : a;
        a = t > 1.0f ? 1.0f : t;
        if (0.0f > b)
            u = 0.0f;
        else
            u = b;
        b = u > 1.0f ? 1.0f : u;
        if (0) atan2f(a, u); /* SHC regalloc barrier */
        cs->smoothed_x += (cs->target_x - cs->smoothed_x) * b;
        cs->smoothed_y += (cs->target_y - cs->smoothed_y) * b;
        cs->smoothed_z += (cs->target_z - cs->smoothed_z) * b;
        cs->distance += cs->distance_step;
        cs->distance = cs->distance < cs->max_distance ? cs->distance : cs->max_distance;
        cs->distance = cs->distance > cs->min_distance ? cs->distance : cs->min_distance;
        cs->smoothed_distance += (cs->distance - cs->smoothed_distance) * b;
        cs->yaw += cs->yaw_step;
        v = cs->yaw;
        f = cs->smoothed_yaw;
        e = math_fraction(v);
        if (0.0f > e)
            e += 1.0f;
        g = math_fraction(f);
        if (0.0f > g)
            g += 1.0f;
        e -= g;
        d = e;
        g = e;
        g = fabs(g);
        if (0) { e += f; s1 += e; } /* SHC regalloc barrier */
        if (g >= 0.5f) {
            if (d < 0.0f)
                g = d + 1.0f;
            else {
                if (0) g = d; /* SHC regalloc barrier */
                g = d + -1.0f;
            }
        } else {
            g = d;
        }
        cs->smoothed_yaw += g * a;
        if (cs->keep_above_ground) {
            x = cs->target_x - cs->u.v.x;
            z = cs->target_z - cs->u.v.z;
            t = 0.2f;
            y = cs->target_y + -0.8f;
            t = t > y ? t : y;
            h = sqrt(x * x + z * z);
            if (x == 0.0f && z == 0.0f)
                h = 0.25f;
            else
                h = atan2f(t, h) * 0.15915494f;
        } else {
            h = cs->max_pitch;
        }
        cs->pitch += cs->pitch_step;
        cs->pitch = cs->pitch < h ? cs->pitch : h;
        cs->pitch = cs->pitch > cs->min_pitch ? cs->pitch : cs->min_pitch;
        cs->smoothed_pitch += (cs->pitch - cs->smoothed_pitch) * a;
        cs->smoothed_pitch = cs->pitch;
        cs->smoothed_roll += (cs->roll - cs->smoothed_roll) * a;
        cs->smoothed_roll = cs->roll;
        dist = cs->smoothed_distance + cs->distance_offset * b;
        cs->view_yaw = cs->smoothed_yaw + cs->sway_yaw * a;
        cs->view_pitch = cs->smoothed_pitch + cs->sway_pitch * a;
        cs->view_roll = cs->smoothed_roll + cs->sway_roll * a;
        fsca((int)((-cs->view_pitch + 0.5f) * 65536.0f), &s2, &c2);
        fsca((int)(cs->view_yaw * 65536.0f), &s1, &c1);
        cs->u.v.x = (cs->smoothed_x + cs->offset_x * b) - dist * c2 * s1;
        cs->u.v.y = (cs->smoothed_y + cs->offset_y * b) - dist * s2;
        cs->u.v.z = (cs->smoothed_z + cs->offset_z * b) - dist * c2 * c1;
        if (cs->keep_above_ground)
            cs->u.v.y = 0.75f > cs->u.v.y ? 0.75f : cs->u.v.y;
    }
}

void camera_apply_direct(void)
{
    CameraData *cs = &g_camera_state;
    int bad = 0;
    float d;
    float s2, c2, s1, c1;
    float h, x, y, z;

    if (IS_NAN(cs->pitch)) bad = 1;
    if (IS_NAN(cs->yaw)) bad = 1;
    if (IS_NAN(cs->roll)) bad = 1;
    if (IS_NAN(cs->pitch_step)) bad = 1;
    if (IS_NAN(cs->yaw_step)) bad = 1;
    if (IS_NAN(cs->u.v.x)) bad = 1;
    if (IS_NAN(cs->u.v.y)) bad = 1;
    if (IS_NAN(cs->u.v.z)) bad = 1;
    if (IS_NAN(cs->target_x)) bad = 1;
    if (IS_NAN(cs->target_y)) bad = 1;
    if (IS_NAN(cs->target_z)) bad = 1;
    if (IS_NAN(cs->distance_step)) bad = 1;
    if (IS_NAN(cs->distance_offset)) bad = 1;
    if (bad == 1) {
        camera_reset_view();
        return;
    }
    g_system_pads.a;
    g_system_pads.b;
    cs->smoothed_x = cs->target_x;
    cs->smoothed_y = cs->target_y;
    cs->smoothed_z = cs->target_z;
    cs->distance += cs->distance_step;
    cs->distance = cs->distance < cs->max_distance ? cs->distance : cs->max_distance;
    cs->distance = cs->distance > cs->min_distance ? cs->distance : cs->min_distance;
    cs->smoothed_distance = cs->distance;
    cs->yaw += cs->yaw_step;
    cs->smoothed_yaw = cs->yaw;
    if (cs->keep_above_ground) {
        x = cs->target_x - cs->u.v.x;
        z = cs->target_z - cs->u.v.z;
        y = 0.2f > cs->target_y + -0.8f ? 0.2f : cs->target_y + -0.8f;
        h = sqrt(x * x + z * z);
        h = math_atan2_turns(y, h) * 0.15915494f;
    } else {
        h = cs->max_pitch;
    }
    cs->pitch += cs->pitch_step;
    cs->pitch = cs->pitch < h ? cs->pitch : h;
    cs->pitch = cs->pitch > cs->min_pitch ? cs->pitch : cs->min_pitch;
    cs->smoothed_pitch = cs->pitch;
    cs->smoothed_roll = cs->roll;
    d = cs->smoothed_distance;
    cs->view_yaw = cs->smoothed_yaw + cs->sway_yaw;
    cs->view_pitch = cs->smoothed_pitch + cs->sway_pitch;
    cs->view_roll = cs->smoothed_roll + cs->sway_roll;
    fsca((int)((-cs->view_pitch + 0.5f) * 65536.0f), &s2, &c2);
    fsca((int)(cs->view_yaw * 65536.0f), &s1, &c1);
    cs->u.v.x = cs->smoothed_x - d * c2 * s1;
    cs->u.v.y = cs->smoothed_y - d * s2;
    cs->u.v.z = cs->smoothed_z - d * c2 * c1;
    if (cs->keep_above_ground)
        cs->u.v.y = 0.75f > cs->u.v.y ? 0.75f : cs->u.v.y;
}

void camera_build_view_matrix(void)
{
    Vec4 ang;
    Matrix m;
    float c, s;
    CameraData *cam = &g_camera_state;
    float x, y, z, k;
    float t;

    ang.x = cam->view_pitch + 0.5f;
    ang.y = cam->view_yaw;
    ang.z = cam->view_roll;
    math_mtx_rot_zxy_inverse(&cam->u.m, ang.x, ang.y, ang.z);
    m.m[12] = cam->u.m.m[12];
    m.m[13] = cam->u.m.m[13];
    m.m[14] = cam->u.m.m[14];
    m.m[0] = cam->u.m.m[0];
    m.m[4] = cam->u.m.m[1];
    m.m[8] = cam->u.m.m[2];
    m.m[1] = cam->u.m.m[4];
    m.m[5] = cam->u.m.m[5];
    m.m[9] = cam->u.m.m[6];
    m.m[2] = cam->u.m.m[8];
    m.m[6] = cam->u.m.m[9];
    m.m[10] = cam->u.m.m[10];
    m.m[11] = 0.0f;
    m.m[7] = 0.0f;
    m.m[3] = 0.0f;
    m.m[15] = 1.0f;
    cam->u.m = m;
    k = cam->shake_decay;
    x = cam->shake_x;
    y = cam->shake_y;
    z = cam->shake_z;
    fsca((int)(cam->view_yaw * 65536.0f), &s, &c);
    if (cam->mode == 18) {
        t = cam->distance + -1.0f;
        t = 0.0f > t ? 0.0f : t;
        t = t > 3.0f ? 3.0f : t;
        if (0) { /* SHC regalloc barrier */
            cam->distance = t;
            cam->distance = 3.0f;
        }
        if (cam->shake_state == 1 && g_camera_move_mode != 4)
            t = 0.0f;
        x = t / 3.0f * x;
        y = t / 3.0f * y;
        z = t / 3.0f * z;
    }
    cam->u.v.y -= y;
    if (_builtin_fabsf(x) > 0.0005f) {
        cam->u.v.x -= +x * c;
        cam->u.v.z -= (x *= s, x);
    }
    if (_builtin_fabsf(z) > 0.0005f) {
        cam->u.v.x -= +z * s;
        cam->u.v.z -= (z *= c, z);
    }
    if (g_system.vblank_parity != 0 && g_system.paused == 0) {
        cam->shake_x = -(cam->shake_x * k);
        cam->shake_y = -(cam->shake_y * k);
        cam->shake_z = -(cam->shake_z * k);
    }
    cam->view_pitch = math_wrap_half_turn(cam->view_pitch);
    if (0) /* SHC regalloc barrier */
        ang.z = 18;
}

void camera_ease_target(float x, float y, float z, float t)
{
    g_camera_state.target_x += (x - g_camera_state.target_x) * t;
    g_camera_state.target_y += (y - g_camera_state.target_y) * t;
    g_camera_state.target_z += (z - g_camera_state.target_z) * t;
}

void camera_compute_eye_direct(void)
{
    float d = g_camera_state.distance;
    float s2, c2, s1, c1;

    g_camera_state.view_pitch = g_camera_state.pitch;
    g_camera_state.view_yaw = g_camera_state.yaw;
    g_camera_state.view_roll = g_camera_state.roll;
    fsca((int)((-g_camera_state.view_pitch + 0.5f) * 65536.0f), &s2, &c2);
    fsca((int)(g_camera_state.view_yaw * 65536.0f), &s1, &c1);
    g_camera_state.u.v.x = g_camera_state.target_x - d * c2 * s1;
    g_camera_state.u.v.y = g_camera_state.target_y - d * s2;
    g_camera_state.u.v.z = g_camera_state.target_z - d * c2 * c1;
}

void camera_compute_eye_offset(float a, float t)
{
    float d = g_camera_state.distance;
    float s2, c2, s1, c1;

    g_camera_state.view_roll = 0.0f;
    g_camera_state.view_yaw = g_camera_state.yaw;
    g_camera_state.view_pitch = g_camera_state.pitch;
    fsca((int)((-g_camera_state.view_pitch + 0.5f) * 65536.0f), &s2, &c2);
    fsca((int)(g_camera_state.view_yaw * 65536.0f), &s1, &c1);
    g_camera_state.u.v.x = (g_camera_state.smoothed_x + g_camera_state.offset_x * t) - d * c2 * s1;
    g_camera_state.u.v.y = (g_camera_state.smoothed_y + g_camera_state.offset_y * t) - d * s2;
    g_camera_state.u.v.z = (g_camera_state.smoothed_z + g_camera_state.offset_z * t) - d * c2 * c1;
}

void camera_eye_noop_stub(void)
{
}

void camera_wrap_angles(void)
{
    g_camera_state.pitch = math_fraction(g_camera_state.pitch);
    g_camera_state.yaw = math_fraction(g_camera_state.yaw);
    g_camera_state.roll = math_fraction(g_camera_state.roll);
    g_camera_state.smoothed_pitch = math_fraction(g_camera_state.smoothed_pitch);
    g_camera_state.smoothed_yaw = math_fraction(g_camera_state.smoothed_yaw);
    g_camera_state.smoothed_roll = math_fraction(g_camera_state.smoothed_roll);
}

void camera_angles_noop_stub(void)
{
}
