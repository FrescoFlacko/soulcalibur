/* @unit 8c0c4aa0-8c0c4ce0 -round=zero -speed */
/* Runs the camera along a recorded demo track. */
#include "game/raw_access.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_00;
    int unk_04[7];
    float origin_x, origin_z, yaw_offset;
    int active; /* 2C */
    int unk_30[5];
    float ax, ay, az; /* 44 */
    int unk_50;
    float bx, by, bz; /* 54 */
    int unk_60;
    int track_source;
} CameraMove;

typedef struct {
    int mode;
    char pad_04[0x48 - 0x04];
    float target_x, target_y, target_z;
    int unk_54;
    float distance;
    char pad_5C[0x64 - 0x5C];
    float distance_speed;
    float pitch;
    char pad_6C[0x7C - 0x6C];
    float yaw;
    int yaw_speed;
    float ease_rate;
    char pad_88[0xB8 - 0x88];
    float pitch_offset, yaw_offset;
    int roll_offset;
    float target_offset_x, target_offset_y, target_offset_z;
    char pad_D0[0xEC - 0xD0];
    float smooth_pitch, smooth_yaw;
    int smooth_roll;
    int unk_F8;
} CameraData;

typedef struct {
    char pad_00[0xB4];
    int mode_time;
    char pad_B8[0xE0 - 0xB8];
    int demo_kind;
} SystemState;

typedef struct {
    char pad_0000[0x78BC];
    float px, py, pz;
} DemoFighter;

extern CameraMove g_camera_move;
extern CameraData g_camera_state;
extern SystemState g_system;
extern DemoFighter g_fighters;
extern void debug_print_stub(char *fmt, ...);
extern int camera_eval_demo_track(int n, float f);
extern float atan2f(float y, float x);

#define TRACK_DISTANCE_SHARE \
    3072.0f /* the camera stands at three quarters of the recorded distance */

/* Runs the camera of an exhibition along its recorded track, moved to where the fighter started. When the track is
 * over the camera changes to SC_CAM_MANUAL. */
void camera_update_demo_track(void)
{
    register SystemState *sys = &g_system;
    DemoFighter *fighter = &g_fighters;
    register float delta_x, delta_y, delta_z;
    float dist, flat_len;
    int count;
    int frame = sys->mode_time;
    CameraMove *move;
    int debug = 0;
    float pitch, yaw;
    float now = frame;
    register int track_no = 0;
    CameraData *cam;

    if (debug)
        track_no = 0;
    cam = &g_camera_state;
    move = &g_camera_move;
    if (frame <= 1) {
        move->origin_x = fighter->px;
        move->origin_z = fighter->pz;
        move->yaw_offset = -SC_QUARTER_TURN;
        cam->smooth_pitch = 0.0f;
        cam->smooth_yaw = 0.0f;
    }
    cam->distance_speed = 0.0f;
    cam->target_offset_x = 0.0f;
    cam->target_offset_y = 0.0f;
    cam->target_offset_z = 0.0f;
    cam->pitch_offset = 0.0f;
    cam->yaw_offset = 0.0f;
    if (sys->demo_kind != SC_DEMO_ENBU)
        goto stop;
    move->track_source = 2;
    move->active = 1;
    count = camera_eval_demo_track(track_no, now);
    delta_x = move->bx - move->ax;
    delta_y = move->by - move->ay;
    delta_z = move->bz - move->az;
    dist = sqrt(delta_x * delta_x + delta_y * delta_y + delta_z * delta_z) * TRACK_DISTANCE_SHARE /
           SC_FIXED_ONE;
    if (frame >= count) {
    stop:
        move->active = 0;
        cam->mode = SC_CAM_MANUAL;
        return;
    }
    delta_x = move->bx - move->ax;
    delta_y = move->by - move->ay;
    delta_z = move->bz - move->az;
    move->ax += move->origin_x;
    move->az += move->origin_z;
    move->bx += move->origin_x;
    move->bz += move->origin_z;
    flat_len = sqrt(delta_x * delta_x + delta_z * delta_z);
    if (!delta_y && !flat_len)
        pitch = SC_QUARTER_TURN;
    else
        pitch = atan2f(delta_y, flat_len) * SC_RADIANS_TO_TURNS;
    if (!delta_z && !delta_x)
        yaw = -SC_QUARTER_TURN;
    else
        yaw = -(atan2f(delta_z, delta_x) * SC_RADIANS_TO_TURNS);
    cam->target_x = move->bx;
    cam->target_y = move->by;
    cam->target_z = move->bz;
    cam->pitch = pitch;
    cam->yaw = yaw + move->yaw_offset;
    cam->distance = dist;
    if (0)
        debug_print_stub(
            0, track_no,
            delta_y); /* compiled out, but keeps n and delta_y alive across the calls */
    cam->ease_rate = 1.0f;
    cam->unk_F8 = 0;
}
