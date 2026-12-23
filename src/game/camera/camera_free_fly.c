/* @unit 8c0c8280-8c0c8960 -round=zero -speed */
#include <machine.h>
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
    char target_z[0x58 - 0x50];
    float distance;
    char min_distance[0xB0 - 0x5C];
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

void camera_update_free_fly(void)
{
    int analog = 0;
    Pad *pad = g_match[g_camera_state.pad_index];
    long mask = 0x200;
    char sx = pad->stick_x;
    char sy = pad->stick_y;
    unsigned int buttons = pad->held;
    register PadState *state = &g_system.pads;
    float s, c;
    unsigned int up;
    unsigned int down;
    unsigned int reset;
    unsigned int old;
    unsigned int move;
    int flag;
    float s1, c1, s2, c2;
    float pitch;
    float yaw;
    float v;
    float dx;
    float dz;
    unsigned int held;

    state->held;
    if (g_system.pads.build_type == 0) {
        buttons &= ~0xC;
    }
    held = g_system.pads.held;
    if (held & 0x4000) {
        analog = 1;
    }
    if (abs(sx) > 3 || abs(sy) > 3) {
        analog = 1;
    }
    fsca((int)(g_camera_state.view_yaw * 65536.0f), &s, &c);
    if (buttons & 0x8000) {
        camera_reset_view();
    }
    g_camera_state.target_y = 1.5f;
    if (0) g_camera_state.view_roll = 0.0f; /* SHC regalloc barrier */
    reset = buttons & 4;
    up = buttons & 0x800;
    down = buttons & 0x400;
    if ((buttons & 8) && !analog) {
        if (reset) {
            g_camera_state.view_roll = 0.0f;
        }
        if (up) {
            g_camera_state.view_roll += 0.002f;
            return;
        }
        if (down) {
            g_camera_state.view_roll -= 0.002f;
            return;
        }
    }
        if (0) up = pitch; /* SHC regalloc barrier */
    if (g_camera_fly_buttons & 0x200) {
        g_camera_fly_speed = 0.0f;
    }
    old = g_camera_fly_buttons;
    if (buttons & 0x200) {
        move = buttons & 0x3C00;
        if (!analog) {
            if (!(old & 8)) {
                g_camera_fly_speed = 0.0f;
            }
            if (move && move == (g_camera_fly_buttons & 0x3C00)) {
                g_camera_fly_speed += 0.03f;
                g_camera_fly_speed = g_camera_fly_speed > 0.02f ? 0.02f : g_camera_fly_speed;
            } else {
                g_camera_fly_speed *= 0.25f;
            }
            if (move & 0x400) {
                g_camera_state.eye_x += c * g_camera_fly_speed;
                g_camera_state.eye_z -= g_camera_fly_speed * s;
            }
            if (move & 0x800) {
                g_camera_state.eye_x -= g_camera_fly_speed * c;
                g_camera_state.eye_z += s * g_camera_fly_speed;
            }
            if (move & 0x2000) {
                g_camera_state.eye_y += g_camera_fly_speed;
            }
            if (move & 0x1000) {
                g_camera_state.eye_y -= g_camera_fly_speed;
            }
        if (0) camera_reset_view(); /* SHC regalloc barrier */
        } else {
            if (sx > 1) {
                g_camera_state.eye_x += c * (sx / 4800.0f);
                g_camera_state.eye_z -= sx / 4800.0f * s;
            }
            if (sx < -1) {
                g_camera_state.eye_x += c * (sx / 4800.0f);
                g_camera_state.eye_z -= sx / 4800.0f * s;
            }
            if (sy > 1) {
                g_camera_state.eye_y -= sy / 4800.0f;
            }
            if (sy < -1) {
                g_camera_state.eye_y -= sy / 4800.0f;
            }
            g_camera_fly_speed *= 0.25f;
        }
    } else {
        flag = 0;
        if (old & 0x10) {
            g_camera_fly_speed = 0.0f;
        }
        if (!analog) {
            if (buttons & 0x300) {
                if (mask & buttons) {
                    g_camera_fly_speed += 0.006f;
                    g_camera_fly_speed = 0.0f > g_camera_fly_speed ? 0.0f : g_camera_fly_speed;
        if (0) g_camera_fly_speed = -1.024f; /* SHC regalloc barrier */
                    g_camera_fly_speed = g_camera_fly_speed > 1.024f ? 1.024f : g_camera_fly_speed;
                } else {
                    g_camera_fly_speed -= 0.006f;
                    g_camera_fly_speed = -1.024f > g_camera_fly_speed ? -1.024f : g_camera_fly_speed;
                    g_camera_fly_speed = 0.0f < g_camera_fly_speed ? 0.0f : g_camera_fly_speed;
                }
            } else {
                g_camera_fly_speed *= 0.25f;
            }
        } else if (reset) {
            g_camera_fly_speed -= sy / 65536.0f;
            if (g_camera_fly_speed > 1.024f) {
                g_camera_fly_speed = 1.024f;
            }
            if (-1.024f > g_camera_fly_speed) {
                g_camera_fly_speed = -1.024f;
            }
            flag = 1;
        }
        if (!flag) {
            if (!analog) {
                if (down) {
                    g_camera_state.view_yaw -= 0.00390625f;
                }
                if (up) {
                    g_camera_state.view_yaw += 0.00390625f;
                }
                if (buttons & 0x2000) {
                    g_camera_state.view_pitch += 0.001953125f;
                }
                if (buttons & 0x1000) {
                    g_camera_state.view_pitch -= 0.001953125f;
                }
            } else {
                if (sy > 1) {
                    g_camera_state.view_pitch -= sy / 87162.0f;
        if (0) g_camera_state.eye_y += g_camera_fly_speed; /* SHC regalloc barrier */
                }
                if (sy < -1) {
                    g_camera_state.view_pitch -= sy / 87162.0f;
                }
                if (sx > 1) {
                    g_camera_state.view_yaw -= sx / 87162.0f;
                }
                if (sx < -1) {
                    g_camera_state.view_yaw -= sx / 87162.0f;
                }
            }
        }
        g_camera_state.view_yaw = math_fraction(g_camera_state.view_yaw);
        v = g_camera_fly_speed;
        pitch = g_camera_state.view_pitch;
        yaw = g_camera_state.view_yaw;
        fsca((int)(pitch * 65536.0f), &s1, &c1);
        fsca((int)(yaw * 65536.0f), &s2, &c2);
        dz = v;
        dz *= c1;
        dx = dz;
        dx *= s2;
        v *= s1;
        if (0) { dx++; dx++; } /* SHC regalloc barrier */
        dz *= c2;
        v = -v;
        g_camera_state.eye_x -= dx;
        g_camera_state.eye_y -= v;
        g_camera_state.eye_z -= dz;
    }
    g_camera_fly_buttons = buttons;
}

void camera_nudge_by_buttons(int buttons)
{
    int b = buttons;
    Camera *camera;
    float s1, c1, s2, c2;

    if (b && g_camera_nudge_buttons) {
        g_camera_nudge_speed += 0.0005f;
        g_camera_nudge_speed = g_camera_nudge_speed > 0.004f ? 0.004f : g_camera_nudge_speed;
    } else {
        g_camera_nudge_speed *= 0.25f;
    }
    camera = &g_camera_state;
    if (b & 0x1000) {
        fsca((int)(camera->view_yaw * 65536.0f), &s1, &c1);
        camera->eye_x += c1 * g_camera_nudge_speed;
        camera->eye_z -= g_camera_nudge_speed * s1;
    }
    if (b & 0x2000) {
        fsca((int)(camera->view_yaw * 65536.0f), &s2, &c2);
        camera->eye_x -= g_camera_nudge_speed * c2;
        camera->eye_z += s2 * g_camera_nudge_speed;
    }
    if (b & 0x400) {
        camera->eye_y += g_camera_nudge_speed;
    }
    if (b & 0x800) {
        camera->eye_y -= g_camera_nudge_speed;
    }
    if (b & 0x40) {
        camera->distance += 5.0f * g_camera_nudge_speed;
    }
    if (b & 0x20) {
        camera->distance -= g_camera_nudge_speed * 5.0f;
    }
    g_camera_nudge_buttons = buttons;
}

void camera_free_fly_stub(void)
{
    PadState *state = &g_system_pads;

    if (0) state->build_type = 0; /* SHC regalloc barrier */
}
