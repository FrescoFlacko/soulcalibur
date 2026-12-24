/* @unit 8c010a60-8c011980 -round=zero -speed */
/* Turning towards the opponent: angles, homing during attacks, tumbling and lying orientation. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    short tilt, turn;
} Sway;

extern float g_angle_to_opponent[];
extern GameState g_match;
extern float math_wrap_half_turn(float x);
extern float math_atan2_turns(float x, float z);
extern int mission_is_enemy_wave_rule(void);
extern void fighter_update_opponent_angle(Fighter *f);
extern void input_decode_direction(Fighter *f);
extern Camera g_camera_state;
extern Sway g_tumble_wobble_table[];
extern float math_fixed12_to_float(int angle);
extern float math_vec3_normalize(Vec4 *v);
extern void math_mtx_mul_rot(Mtx *a, Mtx *b, Mtx *out);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern Vec4 g_lying_local_axis_x, g_lying_local_axis_y, g_lying_local_axis_z;
extern Vec4 g_lying_axis_up, g_lying_axis_down, g_lying_axis_right, g_lying_axis_left;

#define ABS_F(x) ((x) < 0.0f ? -(x) : (x))

#define ARRIVED_DISTANCE 0.001f
#define SPIN_KEEP 0.98f
#define DIRECTION_SHIFT 10
#define DIRECTION_MASK 15

void fighter_ease_to_target_position(Fighter *f)
{
    Vec4 *last = &f->last_pos;
    float ease = last->w;

    if (ease != 0.0f) {
        f->pos.x += ease * (last->x - f->pos.x);
        f->pos.z += ease * (last->z - f->pos.z);
        if (ABS_F(last->x - f->pos.x) < ARRIVED_DISTANCE &&
            ABS_F(last->z - f->pos.z) < ARRIVED_DISTANCE)
            f->last_pos.w = 0.0f;
    } else {
        f->last_pos = f->pos;
        f->last_pos.w = 0.0f;
    }
}

void fighter_snap_pose_to_position(Fighter *f)
{
    f->last_pos = f->pos;
    f->last_pos.w = 0.0f;
    f->root_matrix->x = f->last_root_matrix->x = f->pos.x;
    f->root_matrix->z = f->last_root_matrix->z = f->pos.z;
}

void fighter_apply_move_turn(Fighter *f)
{
    if (f->turn_pending) {
        if (f->move_turn)
            f->angle += f->move_turn;
        else
            f->angle += f->motion_turn + f->motion_base_turn;
        f->heading = f->angle + f->waist_turn;
        if (f->throw_role >= 1)
            f->heading += 0.5f;
        f->heading = math_wrap_half_turn(f->heading);
        f->body_angle = f->heading + f->motion_turn;
        f->body_angle = math_wrap_half_turn(f->body_angle);
        fighter_update_opponent_angle(f);
        input_decode_direction(f);
        f->turn_pending = 0;
        if (f->throw_role >= 1) {
            f->opponent->throw_role = SC_THROW_NONE;
            f->throw_role = SC_THROW_NONE;
        }
    }
}

float fighter_get_angle_to_opponent(Fighter *f)
{
    Vec4 *to = (Vec4 *)&f->tracked_x;
    Vec4 *at = (Vec4 *)&f->last_root_matrix->x;
    float angle, turn, half;

    angle = math_atan2_turns(to->x - at->x, to->z - at->z);
    if (mission_is_enemy_wave_rule()) {
        if (math_wrap_half_turn(angle) > 0.0f)
            angle = 0.25f;
        else
            angle = -0.25f;
    }
    g_angle_to_opponent[f->side] = angle;
    if (f->throw_role >= 1) {
        angle -= f->body_angle;
        half = 0.5f + angle;
        turn = half;
        turn -= f->motion_base_turn;
    } else {
        turn = angle - f->heading;
    }
    return math_wrap_half_turn(turn);
}

/* Spins a fighter that tumbles through the air. The spin slows by 2 percent a frame, and a human player can wobble
 * the body with the direction pad. The result is made square again (its columns normalized) and written back. */
void fighter_update_tumble_rotation(Fighter *fighter)
{
    Mtx mat;
    Mtx *saved;

    if (fighter->move_flags & SC_MOVE_FLAG_TUMBLE) {
        saved = &fighter->mtx_354;
        mat.up.x = saved->right.x;
        mat.up.y = saved->right.y;
        mat.up.z = saved->right.z;
        mat.front.x = saved->up.x;
        mat.front.y = saved->up.y;
        mat.front.z = saved->up.z;
        mat.right.x = saved->front.x;
        mat.right.y = saved->front.y;
        mat.right.z = saved->front.z;
        mat.w0 = mat.w1 = mat.w2 = mat.w = 0.0f;
        math_mtx_rot_zyx(&fighter->mtx_3D4, fighter->tumble_spin_x, fighter->tumble_spin_y,
                         fighter->tumble_spin_z);
        fighter->tumble_spin_x *= SPIN_KEEP;
        fighter->tumble_spin_y *= SPIN_KEEP;
        fighter->tumble_spin_z *= SPIN_KEEP;
        math_mtx_mul_rot(&mat, &fighter->mtx_3D4, &mat);
        if (fighter->control_type == SC_CONTROL_HUMAN) {
            Mtx turn;
            Vec4 rot;
            float tilt, sine, cosine;
            int direction;
            Sway *sway;

            direction = (fighter->buttons_held.u_7888 >> DIRECTION_SHIFT) & DIRECTION_MASK;
            rot.y = math_fixed12_to_float((sway = &g_tumble_wobble_table[direction])->turn);
            tilt = math_fixed12_to_float(sway->tilt);
            fsca((int)(g_camera_state.view_yaw * SC_ANGLE_UNITS), &sine, &cosine);
            rot.z = tilt * cosine;
            rot.x = tilt * sine;
            math_mtx_rot_zyx(&turn, rot.x, rot.y, rot.z);
            math_mtx_mul_rot(&mat, &turn, &mat);
        }
        {
            Vec4 column;

            column.x = mat.right.x;
            column.y = mat.up.x;
            column.z = mat.front.x;
            math_vec3_normalize(&column);
            mat.right.x = column.x;
            mat.up.x = column.y;
            mat.front.x = column.z;
            column.x = mat.right.y;
            column.y = mat.up.y;
            column.z = mat.front.y;
            math_vec3_normalize(&column);
            mat.right.y = column.x;
            mat.up.y = column.y;
            mat.front.y = column.z;
            column.x = mat.right.z;
            column.y = mat.up.z;
            column.z = mat.front.z;
            math_vec3_normalize(&column);
            mat.right.z = column.x;
            mat.up.z = column.y;
            mat.front.z = column.z;
        }
        fighter->mtx_394 = mat;
        saved->right.x = mat.up.x;
        saved->right.y = mat.up.y;
        saved->right.z = mat.up.z;
        saved->up.x = mat.front.x;
        saved->up.y = mat.front.y;
        saved->up.z = mat.front.z;
        saved->front.x = mat.right.x;
        saved->front.y = mat.right.y;
        saved->front.z = mat.right.z;
        saved->w0 = saved->w1 = saved->w2 = saved->w = 0.0f;
    }
}

/* Quarters of a turn: rounded a little to the way the body turns. */
#define ROUND_UP 0.1875f
#define ROUND_DOWN 0.0625f
#define QUADRANT_SHIFT 10
#define QUADRANT_MASK 3

/* Works out how an airborne or thrown body is turned from its waist bone: face up or down, pitch and roll with their
 * quarter turns and directions, and for an airborne body the direction it would lie in. */
void fighter_update_lying_orientation(Fighter *f)
{
    float flat, rounding;
    Vec4 world;
    Vec4 *axis;
    Mtx *node = (Mtx *)f->pose_matrices;
    Mtx *waist;

    if (f->active == 0)
        return;
    if (f->lying)
        return;
    waist = &node[2];
    if (f->airborne == 0 && f->air_flags == 0 && f->throw_role == SC_THROW_NONE) {
        f->lying_side = 0;
        return;
    }
    ld_ext((float(*)[4])waist);
    ftrv((float *)&g_lying_local_axis_y, (float *)&world);
    if (world.y > 0.0f)
        f->lying_side = 1;
    else
        f->lying_side = -1;
    f->last_lying_pitch = f->lying_pitch;
    ld_ext((float(*)[4])waist);
    ftrv((float *)&g_lying_local_axis_z, (float *)&world);
    flat = sqrt(world.x * world.x + world.z * world.z);
    if (f->lying_side < 0)
        flat = -flat;
    f->lying_pitch = -math_atan2_turns(world.y, flat);
    if (f->lying_pitch - f->last_lying_pitch >= 0.0f) {
        f->lying_pitch_direction = 1;
        rounding = ROUND_UP;
    } else {
        rounding = ROUND_DOWN;
        f->lying_pitch_direction = -1;
    }
    f->lying_pitch_quadrant =
        ((int)(f->lying_pitch * SC_FIXED_ONE + rounding) >> QUADRANT_SHIFT) & QUADRANT_MASK;
    f->last_lying_roll = f->lying_roll;
    ld_ext((float(*)[4])waist);
    ftrv((float *)&g_lying_local_axis_x, (float *)&world);
    flat = sqrt(world.x * world.x + world.z * world.z);
    if (f->lying_side < 0)
        flat = -flat;
    f->lying_roll = math_atan2_turns(world.y, flat);
    if (f->lying_roll - f->last_lying_roll >= 0.0f) {
        f->lying_roll_direction = 1;
        rounding = ROUND_UP;
    } else {
        rounding = ROUND_DOWN;
        f->lying_roll_direction = -1;
    }
    f->lying_roll_quadrant =
        ((int)(f->lying_roll * SC_FIXED_ONE + rounding) >> QUADRANT_SHIFT) & QUADRANT_MASK;
    if (f->airborne == 0)
        return;
    if (f->lying_roll_quadrant & 1) {
        if (f->lying_roll_quadrant & 2)
            axis = &g_lying_axis_down;
        else
            axis = &g_lying_axis_up;
    } else {
        ld_ext((float(*)[4])waist);
        ftrv((float *)&g_lying_axis_up, (float *)&world);
        if (world.y < 0.0f)
            axis = &g_lying_axis_right;
        else
            axis = &g_lying_axis_left;
    }
    ld_ext((float(*)[4])waist);
    ftrv((float *)axis, (float *)&world);
    f->lying_angle = math_atan2_turns(world.x, world.z);
}

#define NODE_Y(f) ((f)->node_5DB8->y)

/* Counting the frames of a fall. */
#define LANDING_HEIGHT (-0.2f)
#define FASTEST_FALL (-0.6f)
#define GRAVITY_STEP 0.001f
#define NEVER_LANDS 9999999.0f
#define LAST_SECTOR 15
#define SECTOR_SHIFT 7

float fighter_get_frames_to_landing(Fighter *f)
{
    float frames;
    float speed = f->velocity_y;

    if (f->reaction == SC_REACTION_LAUNCHED && speed < 0.0f) {
        float y = f->last_root_matrix->y + LANDING_HEIGHT;
        float ground = f->ground_height;
        float gravity = f->gravity;
        float max = f->gravity_limit;

        frames = 0.0f;
        while (y > ground) {
            float step;

            step = speed;
            step = FASTEST_FALL > step ? FASTEST_FALL : step;

            y += step;
            speed -= gravity;
            gravity += GRAVITY_STEP;
            gravity = max > gravity ? gravity : max;
            frames += 1.0f;
        }
    } else
        frames = NEVER_LANDS;
    return frames;
}

void fighter_track_opponent_position(Fighter *f)
{
    Vec4 *p = (Vec4 *)&f->tracked_x;
    Vec4 *opponent_pos = (Vec4 *)&f->opponent->last_root_matrix->x;
    float follow, unused_u, *z;
    Vec4 *unused_r;

    if (f->active) {
        follow = f->track_bonus + f->opponent->trackability;
        follow = f->track_scale * (follow > 1.0f ? 1.0f : follow);
        z = &opponent_pos->z;
        if (follow == 1.0f) {
            p->x = opponent_pos->x;
            p->z = *z;
        } else {
            p->x += follow * (opponent_pos->x - p->x);
            p->z += follow * (*z - p->z);
        }
    }
}

void fighter_update_opponent_angle(Fighter *f)
{
    float angle, size;
    int angle_12;
    float unused_b;

    if (f->active) {
        f->last_opponent_angle = f->opponent_angle;
        if (g_match.inferno_forced == 0) {
            f->opponent_angle = angle = fighter_get_angle_to_opponent(f);
            size = angle < 0.0f ? -angle : angle;
        } else {
            f->opponent_angle = angle = 0.0f;
            size = angle;
        }
        if (0)
            size = angle; /* SHC regalloc barrier */
        f->back_turned = size > SC_QUARTER_TURN;
        f->opponent_angle_abs = size;
        angle = g_angle_to_opponent[f->side];
        angle -= f->body_angle;
        angle = math_wrap_half_turn(angle);
        angle_12 = (int)(angle * SC_FIXED_ONE);
        f->hit_sector =
            ((unsigned char *)f->sector_table)[LAST_SECTOR - (angle_12 >> SECTOR_SHIFT)];
    }
}

/* Homing: a running opponent makes the window longer and the steps larger. */
#define WINDOW_RUN_SCALE 1.5f
#define WINDOW_WALK_SCALE 0.9f
#define STEP_WALK_SCALE 0.7f
#define WINDOW_STARTUP 11
#define WINDOW_RECOVERY 12
#define EASE_GROWING 3
#define MAX_HOMING_STEP 0.0555555555f /* 20 degrees */
#define SPLIT_REMAINING 3
#define SPLIT_QUARTER 4
#define SPLIT_HALF 5
#define SPLIT_THREE_QUARTERS 6
#define THREE_QUARTERS 0.75f
#define QUARTER 0.25f

/* Turns an attacking fighter towards the opponent during the homing part of the move. The window, the easing and the
 * split between turning the waist and the whole body come from the move; a running opponent widens the window and the
 * largest step. Returns 1 when it turned. */
int fighter_update_attack_homing(Fighter *f)
{
    unsigned char *attack = (unsigned char *)f->attack;
    Fighter *opp = f->opponent;
    float max, scale, buildup, remaining, angle, ease, step, progress, turn_share, half, max_step,
        min_step, waist_share;
    int first, last, unused_d, window;

    if (opp->run_buildup > opp->unk_7ED0) {
        buildup = opp->run_buildup;
        scale = 1.0f + buildup * WINDOW_RUN_SCALE;
        max = 1.0f + buildup * 1.0f;
    } else {
        buildup = opp->unk_7ED0;
        scale = 1.0f + buildup * WINDOW_WALK_SCALE;
        max = 1.0f + buildup * STEP_WALK_SCALE;
    }
    /* The frames in which the attack homes. */
    switch (f->homing_window) {
    case 0:
        first = 0;
        last = f->tick_count;
        break;
    case WINDOW_STARTUP:
        if (f->attack_phase != SC_ATTACK_STARTUP)
            return 0;
        first = 0;
        last = attack[6];
        break;
    case WINDOW_RECOVERY:
        if (f->attack_phase != SC_ATTACK_RECOVERY)
            return 0;
        first = attack[7];
        last = f->tick_count;
        break;
    default:
        first = 0;
        window = f->homing_window;
        last = window;
        break;
    }
    last = (int)((float)last * scale);
    if (f->homing_enabled == 0)
        return 0;
    if (f->tick < first || f->tick > last)
        return 0;

    progress = (f->frame - (float)first) / (float)(last - first < 1 ? 1 : last - first);
    remaining = 1.0f - progress;
    /* How the strength changes over the window. */
    switch (f->homing_ease) {
    case 0:
        ease = 1.0f;
        break;
    case 1:
        return 0;
    case 2:
        ease = remaining;
        break;
    case EASE_GROWING:
        ease = progress;
        break;
    }
    if (0)
        angle = math_wrap_half_turn(angle); /* SHC regalloc barrier */
    half = 0.5f;
    if (f->homing_frames == 0 || f->homing_locks_angle == 0) {
        angle = f->opponent_angle;
        if (f->unk_7C98 == 0)
            angle += (float)f->back_turned * half;
        angle = math_wrap_half_turn(angle);
        f->homing_angle = angle;
    } else {
        angle = f->homing_angle;
    }
    angle = angle * f->homing_strength * ease;
    max_step = max * MAX_HOMING_STEP;
    min_step = -(max * MAX_HOMING_STEP);
    if (angle > 0.0f)
        step = angle > max_step ? max_step : angle;
    else
        step = min_step > angle ? min_step : angle;

    /* How much of the step goes to the whole body; the waist gets the rest. */
    switch (f->homing_split) {
    case 0:
        turn_share = 0.0f;
        break;
    case 1:
        turn_share = 1.0f;
        break;
    case 2:
        turn_share = progress;
        break;
    case SPLIT_REMAINING:
        turn_share = remaining;
        break;
    case SPLIT_QUARTER:
        turn_share = QUARTER;
        break;
    case SPLIT_HALF:
        turn_share = half;
        break;
    case SPLIT_THREE_QUARTERS:
        turn_share = THREE_QUARTERS;
        break;
    }
    if (0)
        turn_share = progress; /* SHC regalloc barrier */
    waist_share = 1.0f - turn_share;
    f->waist_turn += waist_share * step;
    if (f->throw_role >= 1)
        f->waist_turn += half;
    f->waist_turn = math_wrap_half_turn(f->waist_turn);
    f->angle += turn_share * step;
    f->angle = math_wrap_half_turn(f->angle);
    f->homing_frames++;
    return 1;
}
