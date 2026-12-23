/* @unit 8c0c4aa0-8c0c4ce0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    int unk_00;
    int unk_04[7];
    float origin_x, origin_z, yaw_offset;
    int active;                     /* 2C */
    int unk_30[5];
    float ax, ay, az;               /* 44 */
    int unk_50;
    float bx, by, bz;               /* 54 */
    int unk_60;
    int track_source;
} CameraMove;

typedef struct {
    int mode;
    char frame[0x48 - 0x04];
    float target_x, target_y, target_z;
    int unk_54;
    float distance;
    char min_distance[0x64 - 0x5C];
    float distance_step;
    float pitch;
    char min_pitch[0x7C - 0x6C];
    float yaw;
    int yaw_step;
    float blend_rate;
    char pad_88[0xB8 - 0x88];
    float sway_pitch, sway_yaw;
    int sway_roll;
    float offset_x, offset_y, offset_z;
    char pad_D0[0xEC - 0xD0];
    float smoothed_pitch, smoothed_yaw;
    int smoothed_roll;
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

void camera_update_demo_track(void)
{
    register SystemState *g = &g_system;
    DemoFighter *p = &g_fighters;
    register float dx, dy, dz;
    float dist, h;
    int count;
    int frame = g->mode_time;
    CameraMove *m;
    int debug = 0;
    float pitch, yaw;
    float f = frame;
    register int n = 0;
    CameraData *cam;

    if (debug)
        n = 0;
    cam = &g_camera_state;
    m = &g_camera_move;
    if (frame <= 1) {
        m->origin_x = p->px;
        m->origin_z = p->pz;
        m->yaw_offset = -0.25f;
        cam->smoothed_pitch = 0.0f;
        cam->smoothed_yaw = 0.0f;
    }
    cam->distance_step = 0.0f;
    cam->offset_x = 0.0f;
    cam->offset_y = 0.0f;
    cam->offset_z = 0.0f;
    cam->sway_pitch = 0.0f;
    cam->sway_yaw = 0.0f;
    if (g->demo_kind != -1)
        goto stop;
    m->track_source = 2;
    m->active = 1;
    count = camera_eval_demo_track(n, f);
    dx = m->bx - m->ax;
    dy = m->by - m->ay;
    dz = m->bz - m->az;
    dist = sqrt(dx * dx + dy * dy + dz * dz) * 3072.0f / 4096.0f;
    if (frame >= count) {
    stop:
        m->active = 0;
        cam->mode = 23;
        return;
    }
    dx = m->bx - m->ax;
    dy = m->by - m->ay;
    dz = m->bz - m->az;
    m->ax += m->origin_x;
    m->az += m->origin_z;
    m->bx += m->origin_x;
    m->bz += m->origin_z;
    h = sqrt(dx * dx + dz * dz);
    if (!dy && !h)
        pitch = 0.25f;
    else
        pitch = atan2f(dy, h) * 0.159154937f;
    if (!dz && !dx)
        yaw = -0.25f;
    else
        yaw = -(atan2f(dz, dx) * 0.159154937f);
    cam->target_x = m->bx;
    cam->target_y = m->by;
    cam->target_z = m->bz;
    cam->pitch = pitch;
    cam->yaw = yaw + m->yaw_offset;
    cam->distance = dist;
    if (0) debug_print_stub(0, n, dy);      /* compiled out, but keeps n and dy alive across the calls */
    cam->blend_rate = 1.0f;
    cam->unk_F8 = 0;
}
