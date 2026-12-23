/* @unit 8c0c7960-8c0c7a40 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    unsigned short held;
    unsigned short pressed;
} Pad;

typedef struct {
    Pad *pad[198];
    int cur;
} PadState;

extern PadState g_match;
extern float g_camera_orbit_blend;
extern int g_camera_orbit_active;
extern void camera_read_orbit_input(void);

void camera_update_replay_orbit(void)
{
    float r; float k; float cur; register int *q;
    PadState *ps = &g_match; register CameraState *c = &g_camera_state;
    Pad *pad;
    register int buttons;

    pad = ps->pad[c->input_side];
    buttons = pad->pressed;
    q = &g_camera_orbit_active;
    if (buttons & 0x80)
        *q ^= 1;
    if (buttons & 0x20)
        *q ^= 1;
    k = 0.04f; cur = g_camera_orbit_blend; g_camera_orbit_blend += ((*q ? 1.0f : 0.0f) - cur) * k;
    c->stay_above_floor = 1;
    r = (-(c->distance * 2.0f) + 8.0f) * 0.125f / 6.5f;
    if (0) c->max_pitch = 0.0f; /* SHC regalloc barrier */
    c->max_pitch = 0.0f > r ? 0.0f : r;
    c->input_side = ps->cur;
    *(int *)&c->input_locked = 0;
    camera_read_orbit_input();
}
