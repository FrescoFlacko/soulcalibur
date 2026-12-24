/* @unit 8c0c8960-8c0c9740 @fill NOP:00 -round=zero -speed */
/* Turns the camera state into an eye position and view matrix, at once or smoothed. */
#include "game/raw_access.h"
#include "game/sc_gameplay_defs.h"

#define IS_NANV(f) (*(int *)&(f) == nan)
#define IS_NAN(f) (*(int *)&(f) == 0x7FBFFFFF)

typedef struct {
    float m[16];
} Matrix;

typedef struct {
    int mode;
    char pad_04[0x48 - 0x04];
    float target_x, target_y, target_z;
    char pad_54[0x58 - 0x54];
    float distance, min_distance, max_distance, distance_speed;
    float pitch, min_pitch, max_pitch, pitch_speed;
    int stay_above_floor;
    float yaw, yaw_speed;
    char pad_84[0x90 - 0x84];
    int shake_state;
    float shake_offset_x, shake_offset_y, shake_offset_z; /* step: sideways, up, forward */
    float shake_decay;
    char pad_A4[0xA8 - 0xA4];
    float roll;
    char pad_AC[0xB8 - 0xAC];
    float pitch_offset, yaw_offset, roll_offset;
    float target_offset_x, target_offset_y, target_offset_z;
    char pad_D0[0xD4 - 0xD0];
    float distance_offset;
    float smoothed_x, smoothed_y, smoothed_z;
    char pad_E4[0xE8 - 0xE4];
    float smoothed_distance, smooth_pitch, smooth_yaw, smooth_roll;
    char pad_F8[0xFC - 0xF8];
    float view_pitch, view_yaw, view_roll; /* angles */
    char pad_108[0x10C - 0x108];
    union {
        Matrix m;
        struct {
            float r[12];
            float x, y, z, w;
        } v;
    } u;
    char throw_shot_override[0x40];
} CameraData;

typedef struct {
    char pad_000[0x118];
    int paused;
    char pad_11C[0x434 - 0x11C];
    int vblank_odd;
} System;

extern CameraData g_camera_state;
extern System g_system;
extern int g_camera_move_mode;
extern void math_mtx_rot_zxy_inverse(Matrix *m, float x, float y, float z);
extern float math_wrap_half_turn(float a);
typedef struct {
    int a, b;
    int c[2];
} Pad;
extern Pad g_system_pads;
extern float math_fraction(float x);
extern float atan2f(float y, float x);
extern float math_atan2_turns(float y, float x);
extern void camera_reset_view(void);
void camera_wrap_angles(void);

#define TARGET_FLOOR_MARGIN \
    (-0.8f) /* near the floor the pitch is limited as if the target were this much lower */
#define TARGET_MIN_HEIGHT 0.2f
#define EYE_MIN_HEIGHT 0.75f

/* Moves the camera towards the place its mode asked for and works out the eye from it. "a" is the share of the
 * remaining angle taken in this frame, "position_rate" the share of the remaining distance; 1 means at once. A value that is not
 * a number resets the whole camera. */
void camera_apply_smoothed(float angle_rate, float position_rate)
{
    CameraData *camera;
    int bad = 0;
    float dist;
    float sin_pitch, cos_pitch, sin_yaw, cos_yaw;
    volatile float signed_gap;
    float yaw_gap, smooth_yaw, yaw_step, pitch_limit, to_x, to_y, to_z, low_limit_a, low_limit_b,
        wanted_yaw;

    camera_wrap_angles();
    /* Is any value broken? */
    if ((camera = &g_camera_state, IS_NAN(camera->pitch)))
        bad = 1;
    if (IS_NAN(camera->yaw))
        bad = 1;
    if (IS_NAN(camera->roll))
        bad = 1;
    if (IS_NAN(camera->pitch_speed))
        bad = 1;
    if (IS_NAN(camera->yaw_speed))
        bad = 1;
    if (IS_NAN(camera->u.v.x))
        bad = 1;
    if (IS_NAN(camera->u.v.y))
        bad = 1;
    if (IS_NAN(camera->u.v.z))
        bad = 1;
    if (IS_NAN(camera->u.v.r[0]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[1]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[2]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[3]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[4]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[5]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[6]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[7]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[8]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[9]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[10]))
        bad = 1;
    if (IS_NAN(camera->u.v.r[11]))
        bad = 1;
    if (IS_NAN(camera->u.v.w))
        bad = 1;
    if (IS_NAN(camera->target_x))
        bad = 1;
    if (IS_NAN(camera->target_y))
        bad = 1;
    if (IS_NAN(camera->target_z))
        bad = 1;
    if (IS_NAN(camera->distance_speed))
        bad = 1;
    if (IS_NAN(camera->distance_offset))
        bad = 1;
    if (bad == 1) {
        camera_reset_view();
    } else {
        low_limit_a = 0.0f > angle_rate ? 0.0f : angle_rate;
        angle_rate = low_limit_a > 1.0f ? 1.0f : low_limit_a;
        if (0.0f > position_rate)
            low_limit_b = 0.0f;
        else
            low_limit_b = position_rate;
        position_rate = low_limit_b > 1.0f ? 1.0f : low_limit_b;
        if (0)
            atan2f(angle_rate, low_limit_b); /* SHC regalloc barrier */
        /* The point that the camera looks at, and the distance from it. */
        camera->smoothed_x += (camera->target_x - camera->smoothed_x) * position_rate;
        camera->smoothed_y += (camera->target_y - camera->smoothed_y) * position_rate;
        camera->smoothed_z += (camera->target_z - camera->smoothed_z) * position_rate;
        camera->distance += camera->distance_speed;
        camera->distance =
            camera->distance < camera->max_distance ? camera->distance : camera->max_distance;
        camera->distance =
            camera->distance > camera->min_distance ? camera->distance : camera->min_distance;
        camera->smoothed_distance += (camera->distance - camera->smoothed_distance) * position_rate;
        /* Yaw, turning the shorter way round. */
        camera->yaw += camera->yaw_speed;
        wanted_yaw = camera->yaw;
        smooth_yaw = camera->smooth_yaw;
        yaw_gap = math_fraction(wanted_yaw);
        if (0.0f > yaw_gap)
            yaw_gap += 1.0f;
        yaw_step = math_fraction(smooth_yaw);
        if (0.0f > yaw_step)
            yaw_step += 1.0f;
        yaw_gap -= yaw_step;
        signed_gap = yaw_gap;
        yaw_step = yaw_gap;
        yaw_step = fabs(yaw_step);
        if (0) {
            yaw_gap += smooth_yaw;
            sin_yaw += yaw_gap;
        } /* SHC regalloc barrier */
        if (yaw_step >= 0.5f) {
            if (signed_gap < 0.0f)
                yaw_step = signed_gap + 1.0f;
            else {
                if (0)
                    yaw_step = signed_gap; /* SHC regalloc barrier */
                yaw_step = signed_gap + -1.0f;
            }
        } else {
            yaw_step = signed_gap;
        }
        camera->smooth_yaw += yaw_step * angle_rate;
        /* Pitch. Near the floor its limit depends on the height of the target. */
        if (camera->stay_above_floor) {
            to_x = camera->target_x - camera->u.v.x;
            to_z = camera->target_z - camera->u.v.z;
            low_limit_a = TARGET_MIN_HEIGHT;
            to_y = camera->target_y + TARGET_FLOOR_MARGIN;
            low_limit_a = low_limit_a > to_y ? low_limit_a : to_y;
            pitch_limit = sqrt(to_x * to_x + to_z * to_z);
            if (to_x == 0.0f && to_z == 0.0f)
                pitch_limit = SC_QUARTER_TURN;
            else
                pitch_limit = atan2f(low_limit_a, pitch_limit) * SC_RADIANS_TO_TURNS;
        } else {
            pitch_limit = camera->max_pitch;
        }
        camera->pitch += camera->pitch_speed;
        camera->pitch = camera->pitch < pitch_limit ? camera->pitch : pitch_limit;
        camera->pitch = camera->pitch > camera->min_pitch ? camera->pitch : camera->min_pitch;
        camera->smooth_pitch += (camera->pitch - camera->smooth_pitch) * angle_rate;
        camera->smooth_pitch = camera->pitch;
        camera->smooth_roll += (camera->roll - camera->smooth_roll) * angle_rate;
        camera->smooth_roll = camera->roll;
        /* Add the offsets and place the eye. */
        dist = camera->smoothed_distance + camera->distance_offset * position_rate;
        camera->view_yaw = camera->smooth_yaw + camera->yaw_offset * angle_rate;
        camera->view_pitch = camera->smooth_pitch + camera->pitch_offset * angle_rate;
        camera->view_roll = camera->smooth_roll + camera->roll_offset * angle_rate;
        fsca((int)((-camera->view_pitch + 0.5f) * SC_ANGLE_UNITS), &sin_pitch, &cos_pitch);
        fsca((int)(camera->view_yaw * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
        camera->u.v.x = (camera->smoothed_x + camera->target_offset_x * position_rate) -
                        dist * cos_pitch * sin_yaw;
        camera->u.v.y =
            (camera->smoothed_y + camera->target_offset_y * position_rate) - dist * sin_pitch;
        camera->u.v.z = (camera->smoothed_z + camera->target_offset_z * position_rate) -
                        dist * cos_pitch * cos_yaw;
        if (camera->stay_above_floor)
            camera->u.v.y = EYE_MIN_HEIGHT > camera->u.v.y ? EYE_MIN_HEIGHT : camera->u.v.y;
    }
}

/* Like camera_apply_smoothed(), but takes over the wanted values at once and leaves out the offset of the distance
 * and of the target. */
void camera_apply_direct(void)
{
    CameraData *camera = &g_camera_state;
    int bad = 0;
    float dist;
    float sin_pitch, cos_pitch, sin_yaw, cos_yaw;
    float pitch_limit, to_x, to_y, to_z;

    if (IS_NAN(camera->pitch))
        bad = 1;
    if (IS_NAN(camera->yaw))
        bad = 1;
    if (IS_NAN(camera->roll))
        bad = 1;
    if (IS_NAN(camera->pitch_speed))
        bad = 1;
    if (IS_NAN(camera->yaw_speed))
        bad = 1;
    if (IS_NAN(camera->u.v.x))
        bad = 1;
    if (IS_NAN(camera->u.v.y))
        bad = 1;
    if (IS_NAN(camera->u.v.z))
        bad = 1;
    if (IS_NAN(camera->target_x))
        bad = 1;
    if (IS_NAN(camera->target_y))
        bad = 1;
    if (IS_NAN(camera->target_z))
        bad = 1;
    if (IS_NAN(camera->distance_speed))
        bad = 1;
    if (IS_NAN(camera->distance_offset))
        bad = 1;
    if (bad == 1) {
        camera_reset_view();
        return;
    }
    g_system_pads.a;
    g_system_pads.b;
    camera->smoothed_x = camera->target_x;
    camera->smoothed_y = camera->target_y;
    camera->smoothed_z = camera->target_z;
    camera->distance += camera->distance_speed;
    camera->distance =
        camera->distance < camera->max_distance ? camera->distance : camera->max_distance;
    camera->distance =
        camera->distance > camera->min_distance ? camera->distance : camera->min_distance;
    camera->smoothed_distance = camera->distance;
    camera->yaw += camera->yaw_speed;
    camera->smooth_yaw = camera->yaw;
    if (camera->stay_above_floor) {
        to_x = camera->target_x - camera->u.v.x;
        to_z = camera->target_z - camera->u.v.z;
        to_y = TARGET_MIN_HEIGHT > camera->target_y + TARGET_FLOOR_MARGIN
                   ? TARGET_MIN_HEIGHT
                   : camera->target_y + TARGET_FLOOR_MARGIN;
        pitch_limit = sqrt(to_x * to_x + to_z * to_z);
        pitch_limit = math_atan2_turns(to_y, pitch_limit) * SC_RADIANS_TO_TURNS;
    } else {
        pitch_limit = camera->max_pitch;
    }
    camera->pitch += camera->pitch_speed;
    camera->pitch = camera->pitch < pitch_limit ? camera->pitch : pitch_limit;
    camera->pitch = camera->pitch > camera->min_pitch ? camera->pitch : camera->min_pitch;
    camera->smooth_pitch = camera->pitch;
    camera->smooth_roll = camera->roll;
    dist = camera->smoothed_distance;
    camera->view_yaw = camera->smooth_yaw + camera->yaw_offset;
    camera->view_pitch = camera->smooth_pitch + camera->pitch_offset;
    camera->view_roll = camera->smooth_roll + camera->roll_offset;
    fsca((int)((-camera->view_pitch + 0.5f) * SC_ANGLE_UNITS), &sin_pitch, &cos_pitch);
    fsca((int)(camera->view_yaw * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
    camera->u.v.x = camera->smoothed_x - dist * cos_pitch * sin_yaw;
    camera->u.v.y = camera->smoothed_y - dist * sin_pitch;
    camera->u.v.z = camera->smoothed_z - dist * cos_pitch * cos_yaw;
    if (camera->stay_above_floor)
        camera->u.v.y = EYE_MIN_HEIGHT > camera->u.v.y ? EYE_MIN_HEIGHT : camera->u.v.y;
}

/* Shaking. It fades when the camera is within three units of a throw. */
#define FULL_SHAKE_CLOSENESS 3.0f
#define SHAKE_DEAD_ZONE 0.0005f
#define CAMERA_MOVE_MODE_SHAKES 4

/* Builds the view matrix from the eye and the angles of the camera, then adds the shake to the eye. The shake is
 * weaker for a close throw shot, and swings to the other side and fades every second frame. */
void camera_build_view_matrix(void)
{
    Vec4 angles;
    Matrix view;
    float cosine, sine;
    CameraData *cam = &g_camera_state;
    float shake_x, shake_y, shake_z, decay;
    float closeness;

    angles.x = cam->view_pitch + 0.5f;
    angles.y = cam->view_yaw;
    angles.z = cam->view_roll;
    math_mtx_rot_zxy_inverse(&cam->u.m, angles.x, angles.y, angles.z);
    view.m[12] = cam->u.m.m[12];
    view.m[13] = cam->u.m.m[13];
    view.m[14] = cam->u.m.m[14];
    view.m[0] = cam->u.m.m[0];
    view.m[4] = cam->u.m.m[1];
    view.m[8] = cam->u.m.m[2];
    view.m[1] = cam->u.m.m[4];
    view.m[5] = cam->u.m.m[5];
    view.m[9] = cam->u.m.m[6];
    view.m[2] = cam->u.m.m[8];
    view.m[6] = cam->u.m.m[9];
    view.m[10] = cam->u.m.m[10];
    view.m[11] = 0.0f;
    view.m[7] = 0.0f;
    view.m[3] = 0.0f;
    view.m[15] = 1.0f;
    cam->u.m = view;
    /* The shake, turned with the camera. */
    decay = cam->shake_decay;
    shake_x = cam->shake_offset_x;
    shake_y = cam->shake_offset_y;
    shake_z = cam->shake_offset_z;
    fsca((int)(cam->view_yaw * SC_ANGLE_UNITS), &sine, &cosine);
    if (cam->mode == SC_CAM_THROW_SHOT) {
        closeness = cam->distance + -1.0f;
        closeness = 0.0f > closeness ? 0.0f : closeness;
        closeness = closeness > FULL_SHAKE_CLOSENESS ? FULL_SHAKE_CLOSENESS : closeness;
        if (0) { /* SHC regalloc barrier */
            cam->distance = closeness;
            cam->distance = FULL_SHAKE_CLOSENESS;
        }
        if (cam->shake_state == 1 && g_camera_move_mode != CAMERA_MOVE_MODE_SHAKES)
            closeness = 0.0f;
        shake_x = closeness / FULL_SHAKE_CLOSENESS * shake_x;
        shake_y = closeness / FULL_SHAKE_CLOSENESS * shake_y;
        shake_z = closeness / FULL_SHAKE_CLOSENESS * shake_z;
    }
    cam->u.v.y -= shake_y;
    if (_builtin_fabsf(shake_x) > SHAKE_DEAD_ZONE) {
        cam->u.v.x -= +shake_x * cosine;
        cam->u.v.z -= (shake_x *= sine, shake_x);
    }
    if (_builtin_fabsf(shake_z) > SHAKE_DEAD_ZONE) {
        cam->u.v.x -= +shake_z * sine;
        cam->u.v.z -= (shake_z *= cosine, shake_z);
    }
    if (g_system.vblank_odd != 0 && g_system.paused == 0) {
        cam->shake_offset_x = -(cam->shake_offset_x * decay);
        cam->shake_offset_y = -(cam->shake_offset_y * decay);
        cam->shake_offset_z = -(cam->shake_offset_z * decay);
    }
    cam->view_pitch = math_wrap_half_turn(cam->view_pitch);
    if (0) /* SHC regalloc barrier */
        angles.z = 18;
}

void camera_ease_target(float x, float y, float z, float rate)
{
    g_camera_state.target_x += (x - g_camera_state.target_x) * rate;
    g_camera_state.target_y += (y - g_camera_state.target_y) * rate;
    g_camera_state.target_z += (z - g_camera_state.target_z) * rate;
}

void camera_compute_eye_direct(void)
{
    float dist = g_camera_state.distance;
    float sin_pitch, cos_pitch, sin_yaw, cos_yaw;

    g_camera_state.view_pitch = g_camera_state.pitch;
    g_camera_state.view_yaw = g_camera_state.yaw;
    g_camera_state.view_roll = g_camera_state.roll;
    fsca((int)((-g_camera_state.view_pitch + 0.5f) * SC_ANGLE_UNITS), &sin_pitch, &cos_pitch);
    fsca((int)(g_camera_state.view_yaw * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
    g_camera_state.u.v.x = g_camera_state.target_x - dist * cos_pitch * sin_yaw;
    g_camera_state.u.v.y = g_camera_state.target_y - dist * sin_pitch;
    g_camera_state.u.v.z = g_camera_state.target_z - dist * cos_pitch * cos_yaw;
}

void camera_compute_eye_offset(float unused_rate, float position_rate)
{
    float dist = g_camera_state.distance;
    float sin_pitch, cos_pitch, sin_yaw, cos_yaw;

    g_camera_state.view_roll = 0.0f;
    g_camera_state.view_yaw = g_camera_state.yaw;
    g_camera_state.view_pitch = g_camera_state.pitch;
    fsca((int)((-g_camera_state.view_pitch + 0.5f) * SC_ANGLE_UNITS), &sin_pitch, &cos_pitch);
    fsca((int)(g_camera_state.view_yaw * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
    g_camera_state.u.v.x =
        (g_camera_state.smoothed_x + g_camera_state.target_offset_x * position_rate) -
        dist * cos_pitch * sin_yaw;
    g_camera_state.u.v.y =
        (g_camera_state.smoothed_y + g_camera_state.target_offset_y * position_rate) -
        dist * sin_pitch;
    g_camera_state.u.v.z =
        (g_camera_state.smoothed_z + g_camera_state.target_offset_z * position_rate) -
        dist * cos_pitch * cos_yaw;
}

void camera_eye_noop_stub(void)
{
}

void camera_wrap_angles(void)
{
    g_camera_state.pitch = math_fraction(g_camera_state.pitch);
    g_camera_state.yaw = math_fraction(g_camera_state.yaw);
    g_camera_state.roll = math_fraction(g_camera_state.roll);
    g_camera_state.smooth_pitch = math_fraction(g_camera_state.smooth_pitch);
    g_camera_state.smooth_yaw = math_fraction(g_camera_state.smooth_yaw);
    g_camera_state.smooth_roll = math_fraction(g_camera_state.smooth_roll);
}

void camera_angles_noop_stub(void)
{
}
