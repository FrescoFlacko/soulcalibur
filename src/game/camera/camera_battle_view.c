/* @unit 8c0c66e0-8c0c7960 -round=zero -speed */
/* camera_update() runs the current camera mode; also the battle, follow and free-look cameras. */
#include "game/opening_scene.h"
#include "game/sc_gameplay_defs.h"
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define LIMIT(t, k) ((t) > 0.0f ? ((t) > (k) ? (k) : (t)) : (-(k) > (t) ? -(k) : (t)))
#define FAT(p, o) (*(float *)((char *)(p) + (o)))
#define IAT(p, o) (*(int *)((char *)(p) + (o)))
#define IS_NAN(f) (*(int *)&(f) == 0x7FBFFFFF)
extern Fighter g_fighter_2p;
extern int g_system_paused, g_fighter_heights_overlap, g_round_winner_side;
extern float g_camera_battle_zoom, g_camera_battle_lift, g_camera_battle_height;
extern float g_camera_orbit_blend, g_camera_turn_speed_limit;
extern int g_camera_orbit_active;
extern int camera_get_fighter_line_side(void);
extern int rand(void);
extern float math_atan2_turns(float y, float x);
extern float math_fraction(float x);
extern float atan2f(float y, float x);
extern float math_wrap_half_turn(float x);
typedef struct {
    unsigned short held;
    unsigned short pressed;
    char pad_04[8];
    signed char stick_x, stick_y;
} Pad;
extern Pad *g_match[];
extern float g_camera_free_look_turn;
typedef struct {
    char pad_000[0x74];
    int unk_074;
    char pad_078[0x118 - 0x78];
    int paused;
} SystemState;
extern SystemState g_system;
extern int g_system_freeze_frames, g_system_active_fighters;
extern unsigned int g_text_color;
extern int abs(int x);
extern int math_sign_int(int x);
extern void camera_update_round_intro(void);
extern void camera_update_demo_track(void);
extern void camera_update_throw_shot(void);
extern void camera_update_pose_shot(void);
extern void camera_update_continue_view(float t);
extern void camera_update_join_view(void);
extern void camera_apply_smoothed(float x, float y);
extern void camera_apply_direct(void);
void camera_read_orbit_input(void);
void camera_follow_fighter(Fighter *p, float t);
void camera_update_fighter_eye_view(Fighter *p, float t);
void camera_follow_both_fighters(void);
void camera_update_free_look(void);
void camera_update_battle_view(int n, int mode);

/* Limits of the angles and the distance after a change of mode. */
#define MODE_DEFAULT_MAX_DISTANCE 20.0f
#define WIDE_LIMIT_MAX_DISTANCE 1024.767f
#define STATE_WORDS_CLEARED 16
#define EASE_RATE_IN_USE 0.0001f /* smaller rates count as zero */

/* Runs the camera for one frame. A change of mode clears the speeds and limits; then the current mode moves the
 * camera's target, and the result is applied, smoothed or at once. */
void camera_update(void)
{
    CameraState *camera;
    Fighter *fighter;
    register int mode;
    register int i;
    register float one;
    int unused_k;
    float blend;
    g_text_color = SC_COLOR_WHITE;
    if (g_system_freeze_frames)
        return;
    camera = &g_camera_state;
    camera->mode_time++;
    if ((one = 1.0f, camera->mode != camera->last_mode) && camera->last_mode != SC_CAM_THROW_SHOT &&
        camera->mode != SC_CAM_THROW_SHOT) {
        int *word = (int *)&camera->unk_08;
        for (i = 0; i < STATE_WORDS_CLEARED; i++)
            *word++ = 0;
        camera->mode_time = 0;
        camera->shake_offset_z = 0.0f;
        camera->shake_offset_y = 0.0f;
        camera->shake_offset_x = 0.0f;
        camera->yaw_speed = 0.0f;
        camera->pitch_speed = 0.0f;
        camera->min_pitch = -SC_QUARTER_TURN;
        camera->max_pitch = SC_QUARTER_TURN;
        camera->min_distance = 0.0f;
        camera->max_distance = MODE_DEFAULT_MAX_DISTANCE;
        camera->distance_speed = 0.0f;
        if (camera->last_mode != SC_CAM_THROW_SHOT) {
            camera->roll_offset = 0.0f;
            camera->yaw_offset = 0.0f;
            camera->pitch_offset = 0.0f;
            camera->position_ease_rate = 0.0f;
            camera->angle_ease_rate = 0.0f;
            camera->distance_offset = 0.0f;
            camera->target_offset_z = 0.0f;
            camera->target_offset_y = 0.0f;
            camera->target_offset_x = 0.0f;
        }
        g_camera_orbit_blend = one;
        camera->unk_F8 = 0;
    }
    camera->last_mode = camera->mode;
    blend = g_camera_orbit_blend;
    /* Let the current mode set the target. */
    switch (camera->mode) {
    case SC_CAM_ROUND_INTRO:
        camera_update_round_intro();
        break;
    case SC_CAM_BATTLE:
        camera_update_battle_view(0, 0);
        break;
    case SC_CAM_HOLD:
        break;
    case SC_CAM_THROW_SHOT:
        camera_update_throw_shot();
        break;
    case SC_CAM_WIDE_LIMIT:
        camera->max_distance = WIDE_LIMIT_MAX_DISTANCE;
        break;
    case SC_CAM_JOIN:
        camera_update_join_view();
        break;
    case SC_CAM_FOLLOW_BOTH:
        camera_follow_both_fighters();
        break;
    case SC_CAM_FOLLOW_1P:
        camera_follow_fighter(&g_fighters[0], blend);
        break;
    case SC_CAM_FOLLOW_2P:
        camera_follow_fighter(&g_fighters[1], blend);
        break;
    case SC_CAM_DEMO_TRACK:
        camera_update_demo_track();
        break;
    case SC_CAM_POSE_SHOT:
        camera_update_pose_shot();
        break;
    case SC_CAM_FREE_LOOK:
    case SC_CAM_FREE_LOOK_SMOOTH:
        camera_update_free_look();
        break;
    case SC_CAM_EYES_1P:
        blend = one;
        fighter = &g_fighters[0];
        goto follow;
    case SC_CAM_EYES_2P:
        blend = one;
        fighter = &g_fighters[1];
        if (0)
            camera->mode = mode; /* SHC regalloc barrier */
    follow:
        camera_update_fighter_eye_view(fighter, blend);
        return;
    case SC_CAM_CONTINUE:
        camera_update_continue_view(0.0f);
        break;
    case SC_CAM_OFF:
        break;
    }
    mode = camera->mode;
    if (0)
        camera_apply_direct(); /* SHC regalloc barrier */
    if (mode != SC_CAM_OFF) {
        if (mode != SC_CAM_FOLLOW_BOTH && mode != SC_CAM_FREE_LOOK) {
            if (fabs(camera->angle_ease_rate) > EASE_RATE_IN_USE ||
                fabs(g_camera_state.position_ease_rate) > EASE_RATE_IN_USE) {
                camera_apply_smoothed(camera->angle_ease_rate, camera->position_ease_rate);
            } else {
                camera->ease_rate = MIN(one, camera->ease_rate);
                camera->ease_rate = MAX(0.0f, camera->ease_rate);
                camera_apply_smoothed(camera->ease_rate, camera->ease_rate);
            }
        } else {
            camera_apply_direct();
        }
    }
    camera->input_locked = 1;
end:;
}
void camera_clear_orbit_input(void)
{
    g_camera_state.yaw_speed = 0.0f;
    g_camera_state.pitch_speed = 0.0f;
    g_camera_state.distance_speed = 0.0f;
}

/* The free camera on the pad. */
#define ORBIT_STICK_DEAD_ZONE 3
#define MAX_STICK_DISTANCE_SPEED 1.024f
#define PAD_DISTANCE_STEP 0.02f
#define MAX_PAD_DISTANCE_SPEED 5.0f
#define DISTANCE_SPEED_DECAY \
    0.25f /* what is left of the speed one frame after the buttons are let go */
#define PAD_TURN_FASTEST 0.005f
#define PAD_TURN_STEP 0.001f
#define STICK_TO_TURN_SPEED 2000000.0f

/* Lets a player turn a free camera with the pad: the stick or the directions turn it, L with the stick or X and Y
 * move it nearer or further. While the mode has locked the input, a pause stops the camera. */
void camera_read_orbit_input(void)
{
    CameraState *camera;
    SystemState *sys;
    Pad *pad;
    int buttons, used, analog, up, down;
    signed char stick_x, stick_y;
    int yaw_input, pitch_input, flags;
    float unused_v, step, fastest, slowest;
    sys = &g_system;
    analog = 0;
    used = 0;
    camera = &g_camera_state;
    flags = camera->input_locked;
    if (flags == 0) {
        pad = g_match[camera->input_side];
        up = SC_PAD_X;
        down = SC_PAD_Y;
    } else {
        if (sys->paused != 1)
            return;
        camera->yaw_speed = 0.0f;
        camera->pitch_speed = 0.0f;
        camera->distance_speed = 0.0f;
        return;
    }
    stick_x = pad->stick_x;
    stick_y = pad->stick_y;
    buttons = pad->held;
    flags = sys->unk_074;
    if (flags & 0x4000)
        analog = 1;
    if (abs(stick_x) > ORBIT_STICK_DEAD_ZONE || abs(stick_y) > ORBIT_STICK_DEAD_ZONE)
        analog = 1;
    /* Distance. */
    if (buttons & SC_PAD_L) {
        camera->distance_speed = (float)stick_y / SC_FIXED_ONE;
        if (camera->distance_speed > MAX_STICK_DISTANCE_SPEED)
            camera->distance_speed = MAX_STICK_DISTANCE_SPEED;
        if (-MAX_STICK_DISTANCE_SPEED > camera->distance_speed)
            camera->distance_speed = -MAX_STICK_DISTANCE_SPEED;
        used = 1;
    } else if (buttons & (SC_PAD_X | SC_PAD_Y)) {
        step = PAD_DISTANCE_STEP;
        if (buttons & up) {
            camera->distance_speed = MIN(0.0f, camera->distance_speed) - step;
            if (0)
                camera->distance_speed = -MAX_PAD_DISTANCE_SPEED; /* SHC regalloc barrier */
            camera->distance_speed = MAX(-MAX_PAD_DISTANCE_SPEED, camera->distance_speed);
        }
        if (buttons & down) {
            camera->distance_speed = MAX(0.0f, camera->distance_speed) + step;
            camera->distance_speed = MIN(MAX_PAD_DISTANCE_SPEED, camera->distance_speed);
        }
    } else {
        camera->distance_speed = camera->distance_speed * DISTANCE_SPEED_DECAY;
    }
    if (used)
        return;
    /* Turning with the directions: the speed builds up while one is held. With the stick it grows with the square of
     * the tilt. */
    if (!analog) {
        fastest = PAD_TURN_FASTEST;
        slowest = -PAD_TURN_FASTEST;
        step = PAD_TURN_STEP;
        if (0)
            step = slowest; /* SHC regalloc barrier */
        if (0)
            fastest = step; /* SHC regalloc barrier */
        if (buttons & SC_PAD_LEFT_RIGHT) {
            if (buttons & SC_PAD_RIGHT) {
                camera->yaw_speed = MAX(0.0f, camera->yaw_speed);
                camera->yaw_speed += step;
                camera->yaw_speed = MIN(fastest, camera->yaw_speed);
            }
            if (buttons & SC_PAD_LEFT) {
                camera->yaw_speed = MIN(0.0f, camera->yaw_speed);
                camera->yaw_speed -= step;
                camera->yaw_speed = MAX(slowest, camera->yaw_speed);
            }
        } else {
            camera->yaw_speed = 0.0f;
        }
        if (buttons & SC_PAD_UP_DOWN) {
            if (buttons & SC_PAD_DOWN) {
                camera->pitch_speed = MAX(0.0f, camera->pitch_speed) + step;
                if (0)
                    step++; /* SHC regalloc barrier */
                camera->pitch_speed = MIN(fastest, camera->pitch_speed);
            }
            if (buttons & SC_PAD_UP) {
                camera->pitch_speed = MIN(0.0f, camera->pitch_speed) - step;
                if (0)
                    camera->pitch_speed *= slowest; /* SHC regalloc barrier */
                camera->pitch_speed = MAX(slowest, camera->pitch_speed);
            }
        } else {
            camera->pitch_speed = 0.0f;
        }
    } else {
        down = math_sign_int(stick_x);
        up = math_sign_int(stick_y);
        yaw_input = stick_x * stick_x * down;
        pitch_input = stick_y * stick_y * up;
        if (0)
            yaw_input++; /* SHC regalloc barrier */
        camera->pitch_speed = (float)pitch_input / STICK_TO_TURN_SPEED;
        camera->yaw_speed = (float)yaw_input / STICK_TO_TURN_SPEED;
    }
}

/* The cameras that follow a fighter. */
#define FOLLOW_MIN_DISTANCE 1.2f
#define FOLLOW_MAX_DISTANCE 25.0f
#define FOLLOW_CLOSE_LIFT 0.3f /* looks this much above the chest from the nearest point */
#define FOLLOW_BOTH_MAX_DISTANCE 250.0f
#define CHEST_MATRIX 0x40 /* the second bone of a row of 64-byte matrices */
#define HEAD_MATRIX 0x100
#define FREE_LOOK_MIN_DISTANCE 0.2f
#define FREE_LOOK_EASE_RATE 0.25f

void camera_follow_fighter(Fighter *f, float blend)
{
    CameraState *camera = &g_camera_state;
    Mtx *chest, *opp_chest;
    float lift;
    camera->stay_above_floor = 1;
    if (camera->mode_time == 0) {
        camera->min_distance = FOLLOW_MIN_DISTANCE;
        camera->max_distance = FOLLOW_MAX_DISTANCE;
    }
    lift = (camera->max_distance - camera->distance) * FOLLOW_CLOSE_LIFT /
           (camera->max_distance - camera->min_distance);
    chest = (Mtx *)(f->root_matrix + CHEST_MATRIX);
    opp_chest = (Mtx *)(f->opponent->root_matrix + CHEST_MATRIX);
    blend = 1.0f - blend;
    camera->target_x = chest->m30;
    camera->target_x += (opp_chest->m30 - camera->target_x) * blend;
    camera->target_y = chest->m31 + lift;
    camera->target_y += (opp_chest->m31 + lift - camera->target_y) * blend;
    camera->target_z = chest->m32;
    camera->target_z += (opp_chest->m32 - camera->target_z) * blend;
    camera->target_y = MAX(camera->target_y, 0.0f);
    camera_read_orbit_input();
}
void camera_follow_fighter_snap(Fighter *p, float other_share)
{
    CameraState *camera = &g_camera_state;
    Mtx *chest, *opp_chest;
    float lift;
    camera->stay_above_floor = 1;
    camera->ease_rate = 1.0f;
    if (camera->mode_time == 0) {
        camera->min_distance = FOLLOW_MIN_DISTANCE;
        camera->max_distance = FOLLOW_MAX_DISTANCE;
    }
    lift = (camera->max_distance - camera->distance) * FOLLOW_CLOSE_LIFT /
           (camera->max_distance - camera->min_distance);
    chest = (Mtx *)(p->root_matrix + CHEST_MATRIX);
    opp_chest = (Mtx *)(p->opponent->root_matrix + CHEST_MATRIX);
    other_share = 1.0f - other_share;
    camera->target_x = chest->m30;
    camera->target_x += (opp_chest->m30 - camera->target_x) * other_share;
    camera->target_y = chest->m31 + lift;
    camera->target_y += (opp_chest->m31 + lift - camera->target_y) * other_share;
    camera->target_z = chest->m32;
    camera->target_z += (opp_chest->m32 - camera->target_z) * other_share;
    camera->target_y = MAX(camera->target_y, 0.0f);
    camera_read_orbit_input();
}
void camera_update_fighter_eye_view(Fighter *p, float t)
{
    register float delta_z;
    float cos_pitch;
    float dist;
    CameraState *camera;
    register float delta_y;
    register float delta_x;
    float sin_yaw, cos_yaw, sin_pitch;
    float yaw, pitch;
    camera = &g_camera_state;
    camera->eye_x = ((Mtx *)(p->last_pose_matrices + HEAD_MATRIX))->m30;
    camera->eye_y = ((Mtx *)(HEAD_MATRIX + p->last_pose_matrices))->m31;
    camera->eye_z = ((Mtx *)(p->last_pose_matrices + HEAD_MATRIX))->m32;
    camera->target_x = p->look_x;
    camera->target_y = p->look_y;
    camera->target_z = p->look_z;
    delta_x = camera->target_x - camera->eye_x;
    delta_y = camera->target_y - camera->eye_y;
    delta_z = camera->target_z - camera->eye_z;
    camera->view_yaw =
        -(math_atan2_turns(delta_z, delta_x) * SC_RADIANS_TO_TURNS) + -SC_QUARTER_TURN;
    camera->view_pitch = math_atan2_turns(delta_y, sqrt(delta_x * delta_x + delta_z * delta_z)) *
                         SC_RADIANS_TO_TURNS;
    pitch = camera->view_pitch;
    yaw = camera->view_yaw;
    dist = sqrt(delta_x * delta_x + delta_y * delta_y + delta_z * delta_z);
    fsca((int)(pitch * SC_ANGLE_UNITS), &sin_pitch, &cos_pitch);
    fsca((int)(SC_ANGLE_UNITS * yaw), &sin_yaw, &cos_yaw);
    if (0)
        debug_print_stub(0, 1); /* SHC regalloc barrier */
    if (0)
        *(int *)camera = 0; /* SHC regalloc barrier */
    if (0)
        debug_print_stub(0, 1); /* SHC regalloc barrier */
}
void camera_follow_both_fighters(void)
{
    CameraState *camera = &g_camera_state;
    Mtx *chest_1, *chest_2;
    float unused;
    if (camera->mode_time == 0) {
        camera->min_distance = FOLLOW_MIN_DISTANCE;
        camera->max_distance = FOLLOW_BOTH_MAX_DISTANCE;
        camera->ease_rate = 1.0f;
        camera->smooth_yaw = 0.0f;
        camera->yaw = 0.0f;
    }
    if (g_system_active_fighters >= 2) {
        chest_1 = (Mtx *)(g_fighters[0].root_matrix + CHEST_MATRIX);
        chest_2 = (Mtx *)(g_fighters[1].root_matrix + CHEST_MATRIX);
        camera->target_x = (chest_1->m30 + chest_2->m30) / 2.0f;
        camera->target_y = MAX(0.0f, (chest_1->m31 + chest_2->m31) / 2.0f);
        camera->target_z = (chest_1->m32 + chest_2->m32) / 2.0f;
    }
    camera_read_orbit_input();
}
void camera_update_free_look(void)
{
    float cos_yaw, sin_yaw, cos_opposite, sin_opposite;
    CameraState *camera = &g_camera_state;
    Pad *pad;
    int buttons;
    fsca((int)(camera->view_yaw * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
    fsca((int)((camera->view_yaw + -0.5f) * SC_ANGLE_UNITS), &sin_opposite, &cos_opposite);
    pad = g_match[camera->input_side];
    buttons = pad->pressed;
    if (camera->mode_time == 0) {
        camera->min_distance = FREE_LOOK_MIN_DISTANCE;
        camera->max_distance = FOLLOW_BOTH_MAX_DISTANCE;
        camera->ease_rate = FREE_LOOK_EASE_RATE;
        camera->smooth_yaw = 0.0f;
        camera->yaw = 0.0f;
        g_camera_free_look_turn = 0.0f;
    }
}

/* The point of a fighter that the battle camera follows. It never sinks below the height of a standing fighter. */
#define ANCHOR_MIN_HEIGHT 1.2f
#define ANCHOR_HEIGHT_RATE 0.9375f

void camera_smooth_fighter_anchor(Fighter *f)
{
    float x, z, y;
    int bad = 0;
    int unused_flag = 0;
    while (bad)
        ;
    x = ((Mtx *)f->root_matrix)->m30;
    y = ((Mtx *)f->root_matrix)->m31;
    z = ((Mtx *)f->root_matrix)->m32;
    if (IS_NAN(x))
        bad = 1;
    if (IS_NAN(y))
        bad = 1;
    if (IS_NAN(z))
        bad = 1;
    if (!bad) {
        f->camera_anchor_x += (x - f->camera_anchor_x) * f->camera_follow_rate;
        f->camera_anchor_z += (z - f->camera_anchor_z) * f->camera_follow_rate;
        f->camera_anchor_y +=
            ((ANCHOR_MIN_HEIGHT > y ? ANCHOR_MIN_HEIGHT : y) - f->camera_anchor_y) *
            ANCHOR_HEIGHT_RATE;
    }
}
void camera_snap_fighter_anchor(Fighter *p)
{
    Mtx *root = (Mtx *)p->root_matrix;
    float x, y, z;
    x = root->m30;
    y = ANCHOR_MIN_HEIGHT > root->m31 ? ANCHOR_MIN_HEIGHT : root->m31;
    z = root->m32;
    p->camera_anchor_x = x;
    p->camera_anchor_y = y;
    p->camera_anchor_z = z;
    FAT(p, 0x8038) = FAT(p, 0x5B24);
    FAT(p, 0x8040) = FAT(p, 0x5B2C);
    FAT(p, 0x803C) = FAT(p, 0x5B28);
    p->smooth_edge_distance = FAT(p, 0x280);
}

/* Distance of the battle camera. */
#define MIDDLE_FOLLOW_RATE 0.375f
#define FAR_VIEW_EXTRA_DISTANCE 5.0f
#define GAP_TO_DISTANCE 1.21875f
#define EDGE_ZOOM_RANGE 4.096f
#define EDGE_ZOOM_GAP_SHARE 0.75f
#define EDGE_ZOOM_RATE 0.0078125f
#define EDGE_ZOOM_MAX_STEP 0.00390625f
#define BATTLE_MIN_DISTANCE 3.6f
#define BATTLE_MAX_DISTANCE 28.0f
#define DISTANCE_DEAD_ZONE 0.06f
#define MOVE_IN_RATE 0.0625f
#define MOVE_BACK_RATE 0.075f
#define MAX_DISTANCE_STEP 0.2f

/* Height of the battle camera. */
#define HEIGHT_DEAD_ZONE 0.3f
#define HEIGHT_GAP_SHARE 1.125f
#define HEIGHT_SINK_RATE 0.046875f
#define LIFT_RATE 0.25f
#define BATTLE_TARGET_HEIGHT 1.1f
#define HEIGHT_TO_DISTANCE 8.0f

/* Turning of the battle camera. */
#define LINE_MIN_GAP_OVERLAP \
    0.6f /* the least gap that gives a line to turn to while one fighter is above the other */
#define TURN_DEAD_ZONE 0.05f
#define TURN_SPEED_CURVE 0.25f
#define MAX_TURN_SPEED 0.0138888885f /* 5 degrees */
#define TURN_SPEED_GAIN 0.0055555553f /* 2 degrees */

/* Pitch of the battle camera: from level when near to 8 degrees down when far. */
#define FAR_PITCH_SCALE 0.0546875f
#define BATTLE_DISTANCE_RANGE 24.4f
#define MIN_BATTLE_PITCH (-0.0222222f)
#define HEIGHT_TO_PITCH 65.536f
#define EDGE_ZOOM_TO_PITCH 0.0703125f
#define MAX_PITCH_STEP 0.0055555553f
#define EASE_RATE_GAIN 0.015625f

/* The normal fight camera. It looks at the middle between both fighters from the side of their line, moves back as
 * they part and up as one is launched, and turns with them when they circle. "snap" jumps to the final view (-1 takes
 * the other side); "mode" 1 stands further away. */
void camera_update_battle_view(int snap, int mode)
{
    float rise, base, line_yaw;
    float one, half, zero, rate, minus_one;
    CameraState *camera;
    Fighter *first, *second;
    float first_x, first_z, second_x, second_z, delta_x, delta_z, middle_x, middle_z, dist, wanted,
        min_gap, turn_sign, wanted_pitch;
    float rate_z, zoom, zoom_step, zoom_limit, height, lift, min_distance, max_distance, zoom_rate,
        gap, distance_step, step_limit, step, yaw_gap, yaw_step, dead_zone, turn_speed, pitch_gap,
        pitch_limit, pitch_step;
    one = 1.0f;
    zero = 0.0f;
    if (0)
        one = zero; /* SHC regalloc barrier */
    if (0)
        one = zero; /* SHC regalloc barrier */
    if (mode)
        base = one;
    else
        base = zero;
    if (0)
        one = zero; /* SHC regalloc barrier */
    if ((camera = &g_camera_state, snap)) {
        g_camera_battle_height = zero;
        camera->ease_rate = one;
        camera->last_mode = camera->mode;
    } else if (camera->mode_time == 0) {
        g_camera_battle_height = zero;
        camera->ease_rate = zero;
        g_camera_battle_zoom = zero;
        g_camera_battle_lift = zero;
    }
    if (g_system_paused == 0)
        ;
    else
        return;
    /* Who stands on the left? */
    if (snap == -1 || camera_get_fighter_line_side()) {
        first = &g_fighter_2p;
        second = g_fighters;
        if (0)
            g_camera_battle_height = zero; /* SHC regalloc barrier */
    } else {
        first = g_fighters;
        second = &g_fighters[1];
        if (0)
            g_camera_battle_height += dist; /* SHC regalloc barrier */
    }
    if (snap == 0) {
        camera_smooth_fighter_anchor(first);
        camera_smooth_fighter_anchor(second);
    } else {
        camera_snap_fighter_anchor(first);
        camera_snap_fighter_anchor(second);
    }
    /* Look at the middle between the two. */
    first_x = first->camera_anchor_x;
    first_z = first->camera_anchor_z;
    second_x = second->camera_anchor_x;
    second_z = second->camera_anchor_z;
    delta_x = second_x;
    delta_x -= first_x;
    delta_z = second_z - first_z;
    middle_x = delta_x / 2.0f + first_x;
    if (0)
        middle_x = delta_z; /* SHC regalloc barrier */
    middle_z = delta_z / 2.0f + first_z;
    rate = MIDDLE_FOLLOW_RATE;
    if (snap) {
        camera->target_x = middle_x;
        camera->target_z = middle_z;
    } else {
        if (0)
            rate_z = delta_x;
        else
            rate_z = rate; /* SHC regalloc barrier */
        camera->target_x += (middle_x - camera->target_x) * rate;
        camera->target_z += (middle_z - camera->target_z) * rate_z;
    }
    /* The wanted distance: it grows with the gap between them, and by up to 2 more when they are close together near
     * the edge of the ring. */
    dist = sqrt(delta_x * delta_x + delta_z * delta_z);
    wanted = FAR_VIEW_EXTRA_DISTANCE * base + dist * GAP_TO_DISTANCE;
    if (0)
        wanted = EDGE_ZOOM_RANGE; /* SHC regalloc barrier */
    zoom = MIN(first->smooth_edge_distance, second->smooth_edge_distance) / 2.0f / EDGE_ZOOM_RANGE;
    zoom += MAX(0.0f, dist * EDGE_ZOOM_GAP_SHARE / EDGE_ZOOM_RANGE);
    if (0)
        dist = EDGE_ZOOM_RANGE; /* SHC regalloc barrier */
    zoom = MAX(0.0f, one - zoom);
    if (0)
        zoom++; /* SHC regalloc barrier */
    if (snap == 0) {
        zoom -= g_camera_battle_zoom;
        zoom_step = zoom * EDGE_ZOOM_RATE;
        if (zoom_step > 0.0f) {
            if (0)
                zoom_step = zoom; /* SHC regalloc barrier */
            zoom_limit = EDGE_ZOOM_MAX_STEP;
            zoom = zoom_step > zoom_limit ? zoom_limit : zoom_step;
        } else {
            zoom_limit = -EDGE_ZOOM_MAX_STEP;
            zoom = zoom_limit > zoom_step ? zoom_limit : zoom_step;
        }
        if (0)
            zoom = zoom_step; /* SHC regalloc barrier */
        g_camera_battle_zoom += zoom;
    } else {
        g_camera_battle_zoom = zoom;
    }
    wanted += g_camera_battle_zoom * 2.0f;
    /* The height: rise quickly with a launched fighter, sink slowly. */
    height = MAX(fabs(first->camera_anchor_y - second->camera_anchor_y) + -HEIGHT_DEAD_ZONE, 0.0f) *
             HEIGHT_GAP_SHARE;
    rise = height - g_camera_battle_height;
    if (snap == 0) {
        if (0.0f > rise)
            g_camera_battle_height += rise * HEIGHT_SINK_RATE;
        else
            g_camera_battle_height += rise * rate;
    } else {
        g_camera_battle_height = height;
    }
    lift = MAX(0.0f, MIN(first->camera_anchor_y, second->camera_anchor_y) + -2.0f);
    if (snap == 0)
        g_camera_battle_lift += (lift - g_camera_battle_lift) * LIFT_RATE;
    else
        g_camera_battle_lift = lift;
    camera->target_y =
        g_camera_battle_height / 2.0f + g_camera_battle_lift + base + BATTLE_TARGET_HEIGHT;
    /* Move towards the wanted distance, by a limited step. */
    min_distance = BATTLE_MIN_DISTANCE;
    min_distance = min_distance > wanted ? min_distance : wanted;
    if (0)
        min_distance = max_distance; /* SHC regalloc barrier */
    max_distance = BATTLE_MAX_DISTANCE;
    max_distance = min_distance > max_distance ? max_distance : min_distance;
    gap = max_distance - camera->distance;
    if (snap) {
        camera->distance = g_camera_battle_height / HEIGHT_TO_DISTANCE + max_distance;
    } else {
        zoom_rate =
            fabs(gap) > DISTANCE_DEAD_ZONE ? 0.0f > gap ? MOVE_IN_RATE : MOVE_BACK_RATE : zero;
        distance_step = g_camera_battle_height / HEIGHT_TO_DISTANCE + gap * zoom_rate;
        if (distance_step > 0.0f) {
            step_limit = MAX_DISTANCE_STEP;
            if (0)
                step = distance_step;
            else
                step = distance_step > step_limit ? step_limit
                                                  : distance_step; /* SHC regalloc barrier */
        } else {
            step_limit = -MAX_DISTANCE_STEP;
            if (step_limit > distance_step)
                step = step_limit;
            else
                step = distance_step;
            if (0)
                one = g_camera_battle_height; /* SHC regalloc barrier */
        }
        camera->distance += step;
    }
    if (0)
        *(int *)first = snap; /* SHC regalloc barrier */
    if (0)
        *(int *)second = snap; /* SHC regalloc barrier */
    if (0)
        snap++; /* SHC regalloc barrier */
    /* Turn to the side of the line between the fighters, unless one is out of the ring or they stand too close. */
    min_gap = g_fighter_heights_overlap ? LINE_MIN_GAP_OVERLAP : one;
    if (first->ringout_phase <= 1 && second->ringout_phase <= 1 && (dist > min_gap || snap)) {
        if (delta_x == 0.0f && delta_z == 0.0f)
            line_yaw = zero;
        else
            line_yaw =
                math_fraction(atan2f(delta_x, delta_z) * SC_RADIANS_TO_TURNS + -SC_QUARTER_TURN);
        camera->yaw = math_fraction(camera->yaw);
        half = -0.5f;
        if (0)
            half++; /* SHC regalloc barrier */
        yaw_gap = math_fraction(line_yaw + half);
        minus_one = -1.0f;
        yaw_gap -= camera->yaw;
        if (yaw_gap >= 0.5f)
            yaw_gap += minus_one;
        else if (yaw_gap <= half)
            yaw_gap += one;
        yaw_step = math_wrap_half_turn(yaw_gap);
        if (snap) {
            camera->yaw += yaw_step;
        } else {
            turn_sign = 0.0f > yaw_step ? minus_one : one;
            yaw_step = fabs(yaw_step);
            if (0)
                turn_sign = yaw_step; /* SHC regalloc barrier */
            dead_zone = TURN_DEAD_ZONE;
            turn_speed = MAX(yaw_step - dead_zone, 0.0f);
            turn_speed = turn_speed * turn_speed / TURN_SPEED_CURVE;
            if (g_camera_turn_speed_limit < MAX_TURN_SPEED)
                g_camera_turn_speed_limit += TURN_SPEED_GAIN;
            turn_speed =
                g_camera_turn_speed_limit > turn_speed ? turn_speed : g_camera_turn_speed_limit;
            camera->yaw += turn_sign * turn_speed;
        }
    }
    /* Look down more from further away. */
    wanted_pitch =
        -((camera->distance + -BATTLE_MIN_DISTANCE) * FAR_PITCH_SCALE) / BATTLE_DISTANCE_RANGE;
    if (0)
        wanted_pitch = turn_speed; /* SHC regalloc barrier */
    wanted_pitch = wanted_pitch < MIN_BATTLE_PITCH ? MIN_BATTLE_PITCH : wanted_pitch;
    wanted_pitch += g_camera_battle_height / HEIGHT_TO_PITCH;
    wanted_pitch -= g_camera_battle_zoom * EDGE_ZOOM_TO_PITCH;
    if (snap == 0) {
        pitch_gap = wanted_pitch - math_wrap_half_turn(camera->pitch);
        if (pitch_gap > 0.0f) {
            pitch_step = pitch_gap > MAX_PITCH_STEP ? MAX_PITCH_STEP : pitch_gap;
        } else {
            pitch_limit = -MAX_PITCH_STEP;
            pitch_step = pitch_limit > pitch_gap ? pitch_limit : pitch_gap;
        }
        camera->pitch += pitch_step;
    } else {
        camera->pitch = wanted_pitch;
    }
    camera->ease_rate += EASE_RATE_GAIN;
}

/* The camera that circles the fighters in a replay. */
#define REPLAY_MAX_PITCH 0.03125f
#define REPLAY_DISTANCE 4.0f
#define REPLAY_MIN_DISTANCE 1.5f
#define REPLAY_MAX_DISTANCE 8.0f
#define REPLAY_EASE_RATE 0.75f

void camera_setup_replay_orbit(void)
{
    CameraState *camera;

    camera_reset();
    camera = &g_camera_state;
    camera->mode = camera->last_mode = g_round_winner_side + SC_CAM_FOLLOW_1P;
    camera->pitch = (float)(rand() & 0x1FF);
    camera->min_pitch = -SC_QUARTER_TURN;
    camera->max_pitch = REPLAY_MAX_PITCH;
    camera->yaw = (float)rand();
    camera->distance = REPLAY_DISTANCE;
    camera->min_distance = REPLAY_MIN_DISTANCE;
    camera->max_distance = REPLAY_MAX_DISTANCE;
    camera->ease_rate = REPLAY_EASE_RATE;
    g_camera_orbit_blend = 1.0f;
    g_camera_orbit_active = 1;
}
