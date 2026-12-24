/* @unit 8c0c7960-8c0c7a40 -round=zero -speed */
/* Lets the winner turn the camera during a replay. */
#include "game/opening_scene.h"

typedef struct {
    unsigned short held;
    unsigned short pressed;
} Pad;

typedef struct {
    Pad *pad[198];
    int winner_side;
} PadState;

extern PadState g_match;
extern float g_camera_orbit_blend;
extern int g_camera_orbit_active;
extern void camera_read_orbit_input(void);

#define ORBIT_BLEND_RATE 0.04f

/* The camera may only look down on the fighters while it is near. */
#define PITCH_LIMIT_DISTANCE 8.0f
#define PITCH_LIMIT_SCALE 0.125f
#define PITCH_LIMIT_RANGE 6.5f

void camera_update_replay_orbit(void)
{
    float pitch_limit;
    float rate;
    float blend;
    register int *active;
    PadState *match = &g_match;
    register CameraState *camera = &g_camera_state;
    Pad *pad;
    register int buttons;

    pad = match->pad[camera->input_side];
    buttons = pad->pressed;
    active = &g_camera_orbit_active;
    if (buttons & 0x80)
        *active ^= 1;
    if (buttons & 0x20)
        *active ^= 1;
    rate = ORBIT_BLEND_RATE;
    blend = g_camera_orbit_blend;
    g_camera_orbit_blend += ((*active ? 1.0f : 0.0f) - blend) * rate;
    camera->stay_above_floor = 1;
    pitch_limit =
        (-(camera->distance * 2.0f) + PITCH_LIMIT_DISTANCE) * PITCH_LIMIT_SCALE / PITCH_LIMIT_RANGE;
    if (0)
        camera->max_pitch = 0.0f; /* SHC regalloc barrier */
    camera->max_pitch = 0.0f > pitch_limit ? 0.0f : pitch_limit;
    camera->input_side = match->winner_side;
    *(int *)&camera->input_locked = 0;
    camera_read_orbit_input();
}
