/* @unit 8c010380-8c010a60 -round=zero -speed */
#include "game/combat.h"

extern GameState g_match;
extern void fighter_ringout_reset(Fighter *obj);
extern float fighter_load_ground_friction(Fighter *obj);
extern void fighter_set_airborne(Fighter *obj, int n);
extern void mission_apply_drift(Fighter *obj);

void fighter_reset_combo_count(Fighter *obj)
{
    obj->combo_count = 0;
}

void fighter_clear_velocity(Fighter *obj)
{
    if (obj->ringout_state && obj->root_matrix->y > -3.0f)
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
    float s, c;

    angle += obj->angle;
    fsca((int)(angle * 65536.0f), &s, &c);
    obj->move_velocity_x = speed * s;
    obj->move_velocity_z = speed * c;
}

void fighter_integrate_position(Fighter *f)
{
    float zero;
    float vy;
    float lim;
    float k;
    int hold = f->airborne;

    f->pos.x += f->move_velocity_x;
    f->pos.z += f->move_velocity_z;
    f->pos.x += f->velocity_x;
    f->pos.z += f->velocity_z;
    vy = f->velocity_y;
    lim = 0.999f;
    zero = 0.0f;
    if (f->ringout_phase >= 1) {
        if (f->root_matrix->y < -1.0f) {
            if (f->root_matrix->y < -5.0f) {
                f->velocity_x = f->velocity_x * zero;
                f->velocity_z = f->velocity_z * zero;
            } else {
                if (g_match.fall_level != 0.0f) {
                    if (vy > 0.0f) {
                        if (vy > lim)
                            vy = lim;
                    } else {
                        if (vy < -0.06f)
                            vy = -0.06f;
                    }
                    k = 0.8f;
                } else {
                    k = 0.95f;
                }
                f->velocity_x = f->velocity_x * k;
                f->velocity_z = f->velocity_z * k;
            }
        }
    } else {
        if (vy > 0.0f) {
            if (vy > lim)
                vy = lim;
        } else {
            if (vy < -0.6f)
                vy = -0.6f;
        }
    }
    f->pos.y += vy;
    f->pos.y = f->pos.y < -30.0f ? -30.0f : f->pos.y;
    if (f->reaction == -1 && !(f->air_flags & 0x100000)) {
        f->velocity_y -= f->gravity;
    } else {
        k = fighter_load_ground_friction(f);
        switch (f->ringout_phase) {
        case 2:
            f->velocity_y -= f->gravity;
            fighter_set_airborne(f, -1);
            hold = -1;
            break;
        case 6:
            f->velocity_y = zero;
            f->velocity_x = f->velocity_x * k;
            f->velocity_z = f->velocity_z * k;
            if (f->guard) {
                f->move_velocity_x = f->move_velocity_x * k;
                f->move_velocity_z = f->move_velocity_z * k;
            }
            fighter_set_airborne(f, 0);
            hold = 0;
            break;
        default:
            if (hold == 0) {
                if (f->lying) {
                    f->velocity_x = f->velocity_x * k;
                    f->velocity_z = f->velocity_z * k;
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
    if (hold) {
        f->gravity += 0.001f;
        {
            float a = f->gravity, b = f->gravity_limit;
            f->gravity = b > a ? a : b;
        }
    } else
        f->gravity = zero;
    if (g_match.rule == 8)
        mission_apply_drift(f);
}

void fighter_update_approach_delta(Fighter *obj)
{
    float s, c;
    Vec4 v;
    Fighter *opp = obj->opponent;
    Vec4 *p;
    IntVec *q;
    float x, z, d, t;
    int ix, iz;

    t = g_match.fighter_angle + (float)obj->side * 0.5f;
    fsca((int)(t * 65536.0f), &s, &c);
    v.x = obj->root_matrix->x + c * 5.0f;
    v.z = obj->root_matrix->z + s * 5.0f;
    v.y = 0.0f;
    p = (Vec4 *)&opp->last_root_matrix->x;
    x = p->x - v.x;
    z = p->z - v.z;
    d = sqrt(x * x + z * z);
    q = (IntVec *)&opp->root_matrix->x;
    ix = (float)q->x - v.x;
    iz = (float)q->z - v.z;
    t = sqrt((float)(ix * ix + iz * iz));
    t -= d;
    obj->approach_delta = t;
    t = obj->smooth_approach_delta;
    t += obj->approach_delta - t;
    if (t > 0.0f) {
        if (t < 0.016f)
            t = 0.0f;
    } else if (t > -0.016f)
        t = 0.0f;
    obj->smooth_approach_delta = t;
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
    Mtx *m = (Mtx *)f->last_pose_matrices;

    for (i = 0; i < 106u; i++) {
        Mtx *n = m;

        n->x = x;
        n->y = y;
        n->z = z;
    }
    f->opponent->tracked_x = x;
    f->opponent->tracked_y = y;
    f->opponent->tracked_z = z;
}

void fighter_place_opponent_ahead(Fighter *f, float r)
{
    float s, c, x, y, z;
    Fighter *g = f->opponent;

    fsca((int)(f->angle * 65536.0f), &s, &c);
    x = f->root_matrix->x + r * s;
    z = f->root_matrix->z + r * c;
    fighter_set_position(g, x, 1.7f, z, 0.0f);
    fighter_set_pose_origin(g, x, 1.7f, z);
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
