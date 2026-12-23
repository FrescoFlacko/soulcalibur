/* @unit 8c010a60-8c011980 -round=zero -speed */
#include "game/battle.h"

typedef struct { short tilt, turn; } Sway;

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

void fighter_ease_to_target_position(Fighter *f)
{
    Vec4 *last = &f->last_pos;
    float r = last->w;

    if (r != 0.0f) {
        f->pos.x += r * (last->x - f->pos.x);
        f->pos.z += r * (last->z - f->pos.z);
        if (ABS_F(last->x - f->pos.x) < 0.001f && ABS_F(last->z - f->pos.z) < 0.001f)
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
            f->opponent->throw_role = 0;
            f->throw_role = 0;
        }
    }
}

float fighter_get_angle_to_opponent(Fighter *f)
{
    Vec4 *to = (Vec4 *)&f->tracked_x;
    Vec4 *at = (Vec4 *)&f->last_root_matrix->x;
    float a, t, half;

    a = math_atan2_turns(to->x - at->x, to->z - at->z);
    if (mission_is_enemy_wave_rule()) {
        if (math_wrap_half_turn(a) > 0.0f)
            a = 0.25f;
        else
            a = -0.25f;
    }
    g_angle_to_opponent[f->side] = a;
    if (f->throw_role >= 1) {
        a -= f->body_angle;
        half = 0.5f + a;
        t = half;
        t -= f->motion_base_turn;
    } else {
        t = a - f->heading;
    }
    return math_wrap_half_turn(t);
}

void fighter_update_tumble_rotation(Fighter *f)
{
    Mtx m;
    Mtx *src;

    if (f->move_flags & 0x10000) {
    src = &f->mtx_354;
    m.up.x = src->right.x;
    m.up.y = src->right.y;
    m.up.z = src->right.z;
    m.front.x = src->up.x;
    m.front.y = src->up.y;
    m.front.z = src->up.z;
    m.right.x = src->front.x;
    m.right.y = src->front.y;
    m.right.z = src->front.z;
    m.w0 = m.w1 = m.w2 = m.w = 0.0f;
    math_mtx_rot_zyx(&f->mtx_3D4, f->tumble_spin_x, f->tumble_spin_y, f->tumble_spin_z);
    f->tumble_spin_x *= 0.98f;
    f->tumble_spin_y *= 0.98f;
    f->tumble_spin_z *= 0.98f;
    math_mtx_mul_rot(&m, &f->mtx_3D4, &m);
    if (f->control_type == 0) {
        Mtx turn;
        Vec4 rot;
        float x, s, c;
        int i;
        Sway *p;

        i = (f->buttons_held.u_7888 >> 10) & 15;
        rot.y = math_fixed12_to_float((p = &g_tumble_wobble_table[i])->turn);
        x = math_fixed12_to_float(p->tilt);
        fsca((int)(g_camera_state.view_yaw * 65536.0f), &s, &c);
        rot.z = x * c; rot.x = x * s;
        math_mtx_rot_zyx(&turn, rot.x, rot.y, rot.z);
        math_mtx_mul_rot(&m, &turn, &m);
    }
    {
        Vec4 v;

        v.x = m.right.x;
        v.y = m.up.x;
        v.z = m.front.x;
        math_vec3_normalize(&v);
        m.right.x = v.x;
        m.up.x = v.y;
        m.front.x = v.z;
        v.x = m.right.y;
        v.y = m.up.y;
        v.z = m.front.y;
        math_vec3_normalize(&v);
        m.right.y = v.x;
        m.up.y = v.y;
        m.front.y = v.z;
        v.x = m.right.z;
        v.y = m.up.z;
        v.z = m.front.z;
        math_vec3_normalize(&v);
        m.right.z = v.x;
        m.up.z = v.y;
        m.front.z = v.z;
    }
    f->mtx_394 = m;
    src->right.x = m.up.x;
    src->right.y = m.up.y;
    src->right.z = m.up.z;
    src->up.x = m.front.x;
    src->up.y = m.front.y;
    src->up.z = m.front.z;
    src->front.x = m.right.x;
    src->front.y = m.right.y;
    src->front.z = m.right.z;
    src->w0 = src->w1 = src->w2 = src->w = 0.0f;
    }
}

void fighter_update_lying_orientation(Fighter *f)
{
    float d, k;
    Vec4 v;
    Vec4 *p;
    Mtx *node = (Mtx *)f->pose_matrices;
    Mtx *m;

    if (f->active == 0)
        return;
    if (f->lying)
        return;
    m = &node[2];
    if (f->airborne == 0 && f->air_flags == 0 && f->throw_role == 0) {
        f->lying_side = 0;
        return;
    }
    ld_ext((float (*)[4])m);
    ftrv((float *)&g_lying_local_axis_y, (float *)&v);
    if (v.y > 0.0f)
        f->lying_side = 1;
    else
        f->lying_side = -1;
    f->last_lying_pitch = f->lying_pitch;
    ld_ext((float (*)[4])m);
    ftrv((float *)&g_lying_local_axis_z, (float *)&v);
    d = sqrt(v.x * v.x + v.z * v.z);
    if (f->lying_side < 0)
        d = -d;
    f->lying_pitch = -math_atan2_turns(v.y, d);
    if (f->lying_pitch - f->last_lying_pitch >= 0.0f) {
        f->lying_pitch_direction = 1;
        k = 0.1875f;
    } else {
        k = 0.0625f;
        f->lying_pitch_direction = -1;
    }
    f->lying_pitch_quadrant = ((int)(f->lying_pitch * 4096.0f + k) >> 10) & 3;
    f->last_lying_roll = f->lying_roll;
    ld_ext((float (*)[4])m);
    ftrv((float *)&g_lying_local_axis_x, (float *)&v);
    d = sqrt(v.x * v.x + v.z * v.z);
    if (f->lying_side < 0)
        d = -d;
    f->lying_roll = math_atan2_turns(v.y, d);
    if (f->lying_roll - f->last_lying_roll >= 0.0f) {
        f->lying_roll_direction = 1;
        k = 0.1875f;
    } else {
        k = 0.0625f;
        f->lying_roll_direction = -1;
    }
    f->lying_roll_quadrant = ((int)(f->lying_roll * 4096.0f + k) >> 10) & 3;
    if (f->airborne == 0)
        return;
    if (f->lying_roll_quadrant & 1) {
        if (f->lying_roll_quadrant & 2)
            p = &g_lying_axis_down;
        else
            p = &g_lying_axis_up;
    } else {
        ld_ext((float (*)[4])m);
        ftrv((float *)&g_lying_axis_up, (float *)&v);
        if (v.y < 0.0f)
            p = &g_lying_axis_right;
        else
            p = &g_lying_axis_left;
    }
    ld_ext((float (*)[4])m);
    ftrv((float *)p, (float *)&v);
    f->lying_angle = math_atan2_turns(v.x, v.z);
}

#define NODE_Y(f) ((f)->node_5DB8->y)

float fighter_get_frames_to_landing(Fighter *f)
{
    float n;
    float v = f->velocity_y;

    if (f->reaction == -1 && v < 0.0f) {
        float y = f->last_root_matrix->y + -0.2f;
        float ground = f->ground_height;
        float g = f->gravity;
        float max = f->gravity_limit;

        n = 0.0f;
        while (y > ground) {
            float d;

            d = v;
            d = -0.6f > d ? -0.6f : d;

            y += d;
            v -= g;
            g += 0.001f;
            g = max > g ? g : max;
            n += 1.0f;
        }
    } else
        n = 9999999.0f;
    return n;
}

void fighter_track_opponent_position(Fighter *f)
{
    Vec4 *p = (Vec4 *)&f->tracked_x;
    Vec4 *q = (Vec4 *)&f->opponent->last_root_matrix->x;
    float t, u, *z;
    Vec4 *r;

    if (f->active) {
        t = f->track_bonus + f->opponent->trackability;
        t = f->track_scale * (t > 1.0f ? 1.0f : t);
        z = &q->z;
        if (t == 1.0f) {
            p->x = q->x;
            p->z = *z;
        } else {
            p->x += t * (q->x - p->x);
            p->z += t * (*z - p->z);
        }
    }
}

void fighter_update_opponent_angle(Fighter *f)
{
    float a, d;
    int n;
    float b;

    if (f->active) {
        f->last_opponent_angle = f->opponent_angle;
        if (g_match.inferno_forced == 0) {
            f->opponent_angle = a = fighter_get_angle_to_opponent(f);
            d = a < 0.0f ? -a : a;
        } else {
            f->opponent_angle = a = 0.0f;
            d = a;
        }
        if (0) d = a; /* SHC regalloc barrier */
        f->back_turned = d > 0.25f;
        f->opponent_angle_abs = d;
        a = g_angle_to_opponent[f->side];
        a -= f->body_angle;
        a = math_wrap_half_turn(a);
        n = (int)(a * 4096.0f);
        f->hit_sector = ((unsigned char *)f->sector_table)[15 - (n >> 7)];
    }
}

int fighter_update_attack_homing(Fighter *f)
{
    unsigned char *p = (unsigned char *)f->attack;
    Fighter *opp = f->opponent;
    float max, scale, v, inv, t, w, step, c, r, half, lim, neg, u;
    int lo, n, d, m;

    if (opp->run_buildup > opp->unk_7ED0) {
        v = opp->run_buildup;
        scale = 1.0f + v * 1.5f;
        max = 1.0f + v * 1.0f;
    } else {
        v = opp->unk_7ED0;
        scale = 1.0f + v * 0.9f;
        max = 1.0f + v * 0.7f;
    }
    switch (f->homing_window) {
    case 0:
        lo = 0;
        n = f->tick_count;
        break;
    case 11:
        if (f->attack_phase != 1) return 0;
        lo = 0;
        n = p[6];
        break;
    case 12:
        if (f->attack_phase != -1) return 0;
        lo = p[7];
        n = f->tick_count;
        break;
    default:
        lo = 0;
        m = f->homing_window;
        n = m;
        break;
    }
    n = (int)((float)n * scale);
    if (f->homing_enabled == 0) return 0;
    if (f->tick < lo || f->tick > n) return 0;

    c = (f->frame - (float)lo) / (float)(n - lo < 1 ? 1 : n - lo);
    inv = 1.0f - c;
    switch (f->homing_ease) {
    case 0:
        w = 1.0f;
        break;
    case 1:
        return 0;
    case 2:
        w = inv;
        break;
    case 3:
        w = c;
        break;
    }
    if (0) t = math_wrap_half_turn(t); /* SHC regalloc barrier */
    half = 0.5f;
    if (f->homing_frames == 0 || f->homing_locks_angle == 0) {
        t = f->opponent_angle;
        if (f->unk_7C98 == 0) t += (float)f->back_turned * half;
        t = math_wrap_half_turn(t);
        f->homing_angle = t;
    } else {
        t = f->homing_angle;
    }
    t = t * f->homing_strength * w;
    lim = max * 0.0555555555f;
    neg = -(max * 0.0555555555f);
    if (t > 0.0f) step = t > lim ? lim : t;
    else step = neg > t ? neg : t;

    switch (f->homing_split) {
    case 0:
        r = 0.0f;
        break;
    case 1:
        r = 1.0f;
        break;
    case 2:
        r = c;
        break;
    case 3:
        r = inv;
        break;
    case 4:
        r = 0.25f;
        break;
    case 5:
        r = half;
        break;
    case 6:
        r = 0.75f;
        break;
    }
    if (0) r = c; /* SHC regalloc barrier */
    u = 1.0f - r;
    f->waist_turn += u * step;
    if (f->throw_role >= 1) f->waist_turn += half;
    f->waist_turn = math_wrap_half_turn(f->waist_turn);
    f->angle += r * step;
    f->angle = math_wrap_half_turn(f->angle);
    f->homing_frames++;
    return 1;
}
