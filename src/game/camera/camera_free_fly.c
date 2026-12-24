/* @unit 8c0c8280-8c0c8960 -round=zero -speed */
/* Debug camera flown with the pad. */
#include <machine.h>
#include "game/sc_gameplay_defs.h"
#include <private.h>

typedef struct {
    unsigned short held;
    char pad_02[0x0C - 0x02];
    char stick_x;
    char stick_y;
} Pad;

typedef struct {
    char pad_00[0x44];
    unsigned int held;
    char pad_48[0x30];
    int build_type;
} PadState;

typedef struct {
    char pad_00[0x30];
    PadState pads;
} System;

typedef struct {
    char mode[0x4C];
    float target_y;
    char pad_50[0x58 - 0x50];
    float distance;
    char pad_5C[0xB0 - 0x5C];
    int pad_index;
    char pad_B4[0xFC - 0xB4];
    float view_pitch, view_yaw, view_roll;
    char pad_108[0x13C - 0x108];
    float eye_x, eye_y, eye_z;
} Camera;

extern Pad *g_match[];
extern System g_system;
extern PadState g_system_pads;
extern float g_camera_fly_speed;
extern unsigned int g_camera_fly_buttons;
extern int g_camera_nudge_buttons;
extern float g_camera_nudge_speed;
extern Camera g_camera_state;
extern int abs(int);
extern void camera_reset_view(void);
extern float math_fraction(float);

#define FLY_STICK_DEAD_ZONE 3
#define FLY_EYE_HEIGHT 1.5f
#define FLY_ROLL_STEP 0.002f
#define SLIDE_SPEED_GAIN 0.03f
#define SLIDE_MAX_SPEED 0.02f
#define FLY_SPEED_DECAY 0.25f
#define STICK_TO_SLIDE 4800.0f
#define FLY_SPEED_GAIN 0.006f
#define FLY_MAX_SPEED 1.024f
#define STICK_TO_FLY_SPEED 65536.0f
#define FLY_YAW_STEP 0.00390625f
#define FLY_PITCH_STEP 0.001953125f
#define STICK_TO_FLY_TURN 87162.0f

/* Flies the camera freely with the pad, for debugging. X with a direction or the stick moves it sideways and up;
 * otherwise directions and stick turn it, and Y, or L with the stick, fly along the view. R with left or right rolls
 * it, and Start resets it. */
void camera_update_free_fly(void)
{
    int analog = 0;
    Pad *pad = g_match[g_camera_state.pad_index];
    long mask = SC_PAD_X;
    char stick_x = pad->stick_x;
    char stick_y = pad->stick_y;
    unsigned int buttons = pad->held;
    register PadState *state = &g_system.pads;
    float sin_yaw, cos_yaw;
    unsigned int up;
    unsigned int down;
    unsigned int reset;
    unsigned int old;
    unsigned int move;
    int flag;
    float sin_pitch, cos_pitch, sin_heading, cos_heading;
    float pitch;
    float yaw;
    float step_y;
    float step_x;
    float step_z;
    unsigned int held;

    state->held;
    if (g_system.pads.build_type == 0) {
        buttons &= ~(SC_PAD_L | SC_PAD_R);
    }
    held = g_system.pads.held;
    if (held & 0x4000) {
        analog = 1;
    }
    if (abs(stick_x) > FLY_STICK_DEAD_ZONE || abs(stick_y) > FLY_STICK_DEAD_ZONE) {
        analog = 1;
    }
    fsca((int)(g_camera_state.view_yaw * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
    if (buttons & SC_PAD_START) {
        camera_reset_view();
    }
    g_camera_state.target_y = FLY_EYE_HEIGHT;
    if (0)
        g_camera_state.view_roll = 0.0f; /* SHC regalloc barrier */
    reset = buttons & SC_PAD_L;
    up = buttons & SC_PAD_LEFT;
    down = buttons & SC_PAD_RIGHT;
    if ((buttons & SC_PAD_R) && !analog) {
        if (reset) {
            g_camera_state.view_roll = 0.0f;
        }
        if (up) {
            g_camera_state.view_roll += FLY_ROLL_STEP;
            return;
        }
        if (down) {
            g_camera_state.view_roll -= FLY_ROLL_STEP;
            return;
        }
    }
    if (0)
        up = pitch; /* SHC regalloc barrier */
    if (g_camera_fly_buttons & SC_PAD_X) {
        g_camera_fly_speed = 0.0f;
    }
    old = g_camera_fly_buttons;
    /* X held: slide sideways, up and down. */
    if (buttons & SC_PAD_X) {
        move = buttons & SC_PAD_DIRECTIONS;
        if (!analog) {
            if (!(old & 8)) {
                g_camera_fly_speed = 0.0f;
            }
            if (move && move == (g_camera_fly_buttons & SC_PAD_DIRECTIONS)) {
                g_camera_fly_speed += SLIDE_SPEED_GAIN;
                g_camera_fly_speed =
                    g_camera_fly_speed > SLIDE_MAX_SPEED ? SLIDE_MAX_SPEED : g_camera_fly_speed;
            } else {
                g_camera_fly_speed *= FLY_SPEED_DECAY;
            }
            if (move & SC_PAD_RIGHT) {
                g_camera_state.eye_x += cos_yaw * g_camera_fly_speed;
                g_camera_state.eye_z -= g_camera_fly_speed * sin_yaw;
            }
            if (move & SC_PAD_LEFT) {
                g_camera_state.eye_x -= g_camera_fly_speed * cos_yaw;
                g_camera_state.eye_z += sin_yaw * g_camera_fly_speed;
            }
            if (move & SC_PAD_UP) {
                g_camera_state.eye_y += g_camera_fly_speed;
            }
            if (move & SC_PAD_DOWN) {
                g_camera_state.eye_y -= g_camera_fly_speed;
            }
            if (0)
                camera_reset_view(); /* SHC regalloc barrier */
        } else {
            if (stick_x > 1) {
                g_camera_state.eye_x += cos_yaw * (stick_x / STICK_TO_SLIDE);
                g_camera_state.eye_z -= stick_x / STICK_TO_SLIDE * sin_yaw;
            }
            if (stick_x < -1) {
                g_camera_state.eye_x += cos_yaw * (stick_x / STICK_TO_SLIDE);
                g_camera_state.eye_z -= stick_x / STICK_TO_SLIDE * sin_yaw;
            }
            if (stick_y > 1) {
                g_camera_state.eye_y -= stick_y / STICK_TO_SLIDE;
            }
            if (stick_y < -1) {
                g_camera_state.eye_y -= stick_y / STICK_TO_SLIDE;
            }
            g_camera_fly_speed *= FLY_SPEED_DECAY;
        }
    } else {
        flag = 0;
        if (old & 0x10) {
            g_camera_fly_speed = 0.0f;
        }
        if (!analog) {
            if (buttons & (SC_PAD_X | SC_PAD_Y)) {
                if (mask & buttons) {
                    g_camera_fly_speed += FLY_SPEED_GAIN;
                    g_camera_fly_speed = 0.0f > g_camera_fly_speed ? 0.0f : g_camera_fly_speed;
                    if (0)
                        g_camera_fly_speed = -1.024f; /* SHC regalloc barrier */
                    g_camera_fly_speed =
                        g_camera_fly_speed > FLY_MAX_SPEED ? FLY_MAX_SPEED : g_camera_fly_speed;
                } else {
                    g_camera_fly_speed -= FLY_SPEED_GAIN;
                    g_camera_fly_speed =
                        -FLY_MAX_SPEED > g_camera_fly_speed ? -FLY_MAX_SPEED : g_camera_fly_speed;
                    g_camera_fly_speed = 0.0f < g_camera_fly_speed ? 0.0f : g_camera_fly_speed;
                }
            } else {
                g_camera_fly_speed *= FLY_SPEED_DECAY;
            }
        } else if (reset) {
            g_camera_fly_speed -= stick_y / STICK_TO_FLY_SPEED;
            if (g_camera_fly_speed > FLY_MAX_SPEED) {
                g_camera_fly_speed = FLY_MAX_SPEED;
            }
            if (-FLY_MAX_SPEED > g_camera_fly_speed) {
                g_camera_fly_speed = -FLY_MAX_SPEED;
            }
            flag = 1;
        }
        if (!flag) {
            if (!analog) {
                if (down) {
                    g_camera_state.view_yaw -= FLY_YAW_STEP;
                }
                if (up) {
                    g_camera_state.view_yaw += FLY_YAW_STEP;
                }
                if (buttons & SC_PAD_UP) {
                    g_camera_state.view_pitch += FLY_PITCH_STEP;
                }
                if (buttons & SC_PAD_DOWN) {
                    g_camera_state.view_pitch -= FLY_PITCH_STEP;
                }
            } else {
                if (stick_y > 1) {
                    g_camera_state.view_pitch -= stick_y / STICK_TO_FLY_TURN;
                    if (0)
                        g_camera_state.eye_y += g_camera_fly_speed; /* SHC regalloc barrier */
                }
                if (stick_y < -1) {
                    g_camera_state.view_pitch -= stick_y / STICK_TO_FLY_TURN;
                }
                if (stick_x > 1) {
                    g_camera_state.view_yaw -= stick_x / STICK_TO_FLY_TURN;
                }
                if (stick_x < -1) {
                    g_camera_state.view_yaw -= stick_x / STICK_TO_FLY_TURN;
                }
            }
        }
        g_camera_state.view_yaw = math_fraction(g_camera_state.view_yaw);
        /* Fly along the view. */
        step_y = g_camera_fly_speed;
        pitch = g_camera_state.view_pitch;
        yaw = g_camera_state.view_yaw;
        fsca((int)(pitch * SC_ANGLE_UNITS), &sin_pitch, &cos_pitch);
        fsca((int)(yaw * SC_ANGLE_UNITS), &sin_heading, &cos_heading);
        step_z = step_y;
        step_z *= cos_pitch;
        step_x = step_z;
        step_x *= sin_heading;
        step_y *= sin_pitch;
        if (0) {
            step_x++;
            step_x++;
        } /* SHC regalloc barrier */
        step_z *= cos_heading;
        step_y = -step_y;
        g_camera_state.eye_x -= step_x;
        g_camera_state.eye_y -= step_y;
        g_camera_state.eye_z -= step_z;
    }
    g_camera_fly_buttons = buttons;
}

/* Moving the camera's distance with the buttons. The turning buttons use the same rising speed. */
#define NUDGE_SPEED_GAIN 0.0005f
#define NUDGE_MAX_SPEED 0.004f
#define NUDGE_SPEED_DECAY 0.25f
#define NUDGE_DISTANCE_SCALE 5.0f

void camera_nudge_by_buttons(int buttons)
{
    int held = buttons;
    Camera *camera;
    float sin_yaw, cos_yaw, sin_2, cos_2;

    if (held && g_camera_nudge_buttons) {
        g_camera_nudge_speed += NUDGE_SPEED_GAIN;
        g_camera_nudge_speed =
            g_camera_nudge_speed > NUDGE_MAX_SPEED ? NUDGE_MAX_SPEED : g_camera_nudge_speed;
    } else {
        g_camera_nudge_speed *= NUDGE_SPEED_DECAY;
    }
    camera = &g_camera_state;
    if (held & SC_PAD_DOWN) {
        fsca((int)(camera->view_yaw * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
        camera->eye_x += cos_yaw * g_camera_nudge_speed;
        camera->eye_z -= g_camera_nudge_speed * sin_yaw;
    }
    if (held & SC_PAD_UP) {
        fsca((int)(camera->view_yaw * SC_ANGLE_UNITS), &sin_2, &cos_2);
        camera->eye_x -= g_camera_nudge_speed * cos_2;
        camera->eye_z += sin_2 * g_camera_nudge_speed;
    }
    if (held & SC_PAD_RIGHT) {
        camera->eye_y += g_camera_nudge_speed;
    }
    if (held & SC_PAD_LEFT) {
        camera->eye_y -= g_camera_nudge_speed;
    }
    if (held & SC_PAD_A) {
        camera->distance += NUDGE_DISTANCE_SCALE * g_camera_nudge_speed;
    }
    if (held & SC_PAD_B) {
        camera->distance -= g_camera_nudge_speed * NUDGE_DISTANCE_SCALE;
    }
    g_camera_nudge_buttons = buttons;
}

void camera_free_fly_stub(void)
{
    PadState *state = &g_system_pads;

    if (0)
        state->build_type = 0; /* SHC regalloc barrier */
}
