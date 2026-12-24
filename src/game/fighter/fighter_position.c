/* @unit 8c010380-8c010a60 -round=zero -speed */
/* A fighter's velocity, gravity and position on the ring. */
#include "game/combat.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern void fighter_ringout_reset(Fighter *obj);
extern float fighter_load_ground_friction(Fighter *obj);
extern void fighter_set_airborne(Fighter *obj, int n);
extern void mission_apply_drift(Fighter *obj);

void fighter_reset_combo_count(Fighter *obj)
{
    obj->combo_count = 0;
}

#define STOP_FALL_HEIGHT (-3.0f)
#define FRICTION_LIMIT 0.999f
#define DEEP_FALL_HEIGHT (-5.0f)
#define DEEP_FALL_SPEED (-0.06f)
#define GROUND_FRICTION 0.8f
#define AIR_FRICTION 0.95f
#define FASTEST_FALL (-0.6f)
#define LOWEST_POSITION (-30.0f)
#define AIR_FLAG_NO_LIFT 0x100000
#define GRAVITY_STEP 0.001f
#define APPROACH_POINT_DISTANCE 5.0f
#define APPROACH_STEP 0.016f
#define STANDING_HIP_HEIGHT 1.7f

void fighter_clear_velocity(Fighter *obj)
{
    if (obj->ringout_state && obj->root_matrix->y > STOP_FALL_HEIGHT)
        return;
    obj->velocity_z = 0.0f;
    obj->velocity_y = 0.0f;
    obj->velocity_x = 0.0f;
    obj->move_velocity_z = 0.0f;
    obj->move_velocity_y = 0.0f;
    obj->move_velocity_x = 0.0f;
    obj->gravity = 0.0f;
}

void fighter_set_move_velocity(Fighter *obj, float angle, float speed)
{
    float sine, cosine;

    angle += obj->angle;
    fsca((int)(angle * SC_ANGLE_UNITS), &sine, &cosine);
    obj->move_velocity_x = speed * sine;
    obj->move_velocity_z = speed * cosine;
}

/* Moves a fighter by its velocity for one frame, then applies gravity in the air and friction on the ground. Falling
 * off the ring has its own limits: the fall slows down below the edge, and it stops on landing. */
void fighter_integrate_position(Fighter *f)
{
    float zero;
    float fall_speed;
    float max_speed;
    float friction;
    int in_air = f->airborne;

    f->pos.x += f->move_velocity_x;
    f->pos.z += f->move_velocity_z;
    f->pos.x += f->velocity_x;
    f->pos.z += f->velocity_z;
    fall_speed = f->velocity_y;
    max_speed = FRICTION_LIMIT;
    zero = 0.0f;
    if (f->ringout_phase >= 1) {
        if (f->root_matrix->y < -1.0f) {
            if (f->root_matrix->y < DEEP_FALL_HEIGHT) {
                f->velocity_x = f->velocity_x * zero;
                f->velocity_z = f->velocity_z * zero;
            } else {
                if (g_match.fall_level != 0.0f) {
                    if (fall_speed > 0.0f) {
                        if (fall_speed > max_speed)
                            fall_speed = max_speed;
                    } else {
                        if (fall_speed < DEEP_FALL_SPEED)
                            fall_speed = DEEP_FALL_SPEED;
                    }
                    friction = GROUND_FRICTION;
                } else {
                    friction = AIR_FRICTION;
                }
                f->velocity_x = f->velocity_x * friction;
                f->velocity_z = f->velocity_z * friction;
            }
        }
    } else {
        if (fall_speed > 0.0f) {
            if (fall_speed > max_speed)
                fall_speed = max_speed;
        } else {
            if (fall_speed < FASTEST_FALL)
                fall_speed = FASTEST_FALL;
        }
    }
    f->pos.y += fall_speed;
    f->pos.y = f->pos.y < LOWEST_POSITION ? LOWEST_POSITION : f->pos.y;
    if (f->reaction == SC_REACTION_LAUNCHED && !(f->air_flags & AIR_FLAG_NO_LIFT)) {
        f->velocity_y -= f->gravity;
    } else {
        friction = fighter_load_ground_friction(f);
        switch (f->ringout_phase) {
        case SC_RINGOUT_FALLING:
            f->velocity_y -= f->gravity;
            fighter_set_airborne(f, -1);
            in_air = -1;
            break;
        case SC_RINGOUT_LANDED:
            f->velocity_y = zero;
            f->velocity_x = f->velocity_x * friction;
            f->velocity_z = f->velocity_z * friction;
            if (f->guard) {
                f->move_velocity_x = f->move_velocity_x * friction;
                f->move_velocity_z = f->move_velocity_z * friction;
            }
            fighter_set_airborne(f, 0);
            in_air = 0;
            break;
        default:
            if (in_air == 0) {
                if (f->lying) {
                    f->velocity_x = f->velocity_x * friction;
                    f->velocity_z = f->velocity_z * friction;
                } else {
                    f->velocity_x = f->velocity_x * f->ground_friction;
                    f->velocity_z = f->velocity_z * f->ground_friction;
                }
                if (f->guard) {
                    f->move_velocity_x = f->move_velocity_x * f->ground_friction;
                    f->move_velocity_z = f->move_velocity_z * f->ground_friction;
                }
            }
            break;
        }
    }
    if (in_air) {
        f->gravity += GRAVITY_STEP;
        {
            float gravity = f->gravity, limit = f->gravity_limit;
            f->gravity = limit > gravity ? gravity : limit;
        }
    } else
        f->gravity = zero;
    if (g_match.rule == SC_RULE_MISSION)
        mission_apply_drift(f);
}

void fighter_update_approach_delta(Fighter *obj)
{
    float sine, cosine;
    Vec4 point;
    Fighter *opp = obj->opponent;
    Vec4 *p;
    IntVec *int_vec;
    float x, z, distance_now, change;
    int last_x, last_z;

    change = g_match.fighter_angle + (float)obj->side * 0.5f;
    fsca((int)(change * SC_ANGLE_UNITS), &sine, &cosine);
    point.x = obj->root_matrix->x + cosine * APPROACH_POINT_DISTANCE;
    point.z = obj->root_matrix->z + sine * APPROACH_POINT_DISTANCE;
    point.y = 0.0f;
    p = (Vec4 *)&opp->last_root_matrix->x;
    x = p->x - point.x;
    z = p->z - point.z;
    distance_now = sqrt(x * x + z * z);
    int_vec = (IntVec *)&opp->root_matrix->x;
    last_x = (float)int_vec->x - point.x;
    last_z = (float)int_vec->z - point.z;
    change = sqrt((float)(last_x * last_x + last_z * last_z));
    change -= distance_now;
    obj->approach_delta = change;
    change = obj->smooth_approach_delta;
    change += obj->approach_delta - change;
    if (change > 0.0f) {
        if (change < APPROACH_STEP)
            change = 0.0f;
    } else if (change > -APPROACH_STEP)
        change = 0.0f;
    obj->smooth_approach_delta = change;
}

void fighter_set_position(Fighter *f, float x, float y, float z, float angle)
{
    f->last_pos.x = x;
    f->pos.x = x;
    f->last_pos.y = y;
    f->pos.y = y;
    f->last_pos.z = z;
    f->pos.z = z;
    f->last_pos.w = 0.0f;
    f->roll = 0.0f;
    f->pitch = 0.0f;
    f->angle = angle;
    f->waist_turn = 0.0f;
    f->depth_offset = 0.0f;
    f->height_offset = 0.0f;
    ((Mtx *)f->pose_matrices)[1].x = ((Mtx *)f->last_pose_matrices)[1].x = x;
    ((Mtx *)f->pose_matrices)[1].y = ((Mtx *)f->last_pose_matrices)[1].y = y;
    ((Mtx *)f->pose_matrices)[1].z = ((Mtx *)f->last_pose_matrices)[1].z = z;
    f->opponent->tracked_x = x;
    f->opponent->tracked_y = y;
    f->opponent->tracked_z = z;
    fighter_clear_velocity(f);
    fighter_ringout_reset(f);
}

void fighter_set_pose_origin(Fighter *f, float x, float y, float z)
{
    int i;
    Mtx *bones = (Mtx *)f->last_pose_matrices;

    for (i = 0; i < 106u; i++) {
        Mtx *bone = bones;

        bone->x = x;
        bone->y = y;
        bone->z = z;
    }
    f->opponent->tracked_x = x;
    f->opponent->tracked_y = y;
    f->opponent->tracked_z = z;
}

void fighter_place_opponent_ahead(Fighter *f, float distance)
{
    float sine, cosine, x, y, z;
    Fighter *opponent = f->opponent;

    fsca((int)(f->angle * SC_ANGLE_UNITS), &sine, &cosine);
    x = f->root_matrix->x + distance * sine;
    z = f->root_matrix->z + distance * cosine;
    fighter_set_position(opponent, x, STANDING_HIP_HEIGHT, z, 0.0f);
    fighter_set_pose_origin(opponent, x, STANDING_HIP_HEIGHT, z);
}

void fighter_sync_position_from_pose(Fighter *f)
{
    if (f->unk_7A9C != -1) {
        f->pos.x = f->motion_hip_x;
        f->pos.z = f->motion_hip_z;
    } else {
        f->pos.x = f->last_root_matrix->x;
        f->pos.z = f->last_root_matrix->z;
    }
    f->angle += f->waist_turn;
    f->waist_turn = 0.0f;
}
