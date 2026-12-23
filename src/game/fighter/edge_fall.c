/* @unit 8c0305c0-8c031420 @fill NOP:00 -round=zero -speed */
/* The height a fighter stands at: falling off the stage, hanging at its edge and getting back up. */
#include "game/game_state.h"
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

void fighter_ringout_reset(Fighter *f)
{
    f->edge_distance = f->smooth_edge_distance = MAX(0.0f, f->edge_distance);
    f->can_fall_off_ring = 0;
    f->ringout_state = f->fall_phase = 0;
    f->unk_0008 = 0;
    f->ground_burst_done = 0;
    f->ground_height = 0.0f;
    f->landed = 0;
    f->gravity = 0.0f;
    f->ringout_phase = 0;
    f->edge_contacts[0].w = f->edge_contacts[1].w = f->edge_contacts[2].w = f->edge_contacts[3].w = 0.0f;
}

void fighter_ringout_clear_state(Fighter *f)
{
    f->can_fall_off_ring = 0;
    f->ringout_state = f->fall_phase = 0;
    f->unk_0008 = 0;
    f->ground_height = 0.0f;
    f->landed = 0;
    f->ground_burst_done = 0;
    f->gravity = 0.0f;
    f->ringout_phase = 0;
}

void fighter_ringout_update_recovery_ramp(Fighter *f)
{
    if (f->recovering = f->lying || f->airborne || f->air_flags || f->throw_role) {
        f->recovery_ramp = 0.5f;
    } else {
        f->recovery_ramp += 0.0625f;
        f->recovery_ramp = f->recovery_ramp > 1.0f ? 1.0f : f->recovery_ramp;
    }
}

void fighter_ringout_clamp_fall_velocity(Fighter *f)
{
    f->velocity_y = f->last_move_y > -0.04f ? -0.04f : f->last_move_y;
    f->velocity_x = 0.1f > f->last_move_x ? f->last_move_x : 0.1f;
    f->velocity_x = f->velocity_x > -0.1f ? f->velocity_x : -0.1f;
    f->velocity_z = 0.1f > f->last_move_z ? f->last_move_z : 0.1f;
    f->velocity_z = f->velocity_z > -0.1f ? f->velocity_z : -0.1f;
    f->gravity = f->gravity_limit;
}
extern GameState g_match;
extern int cmdlist_is_demo_playing(void);
extern void replay_record_event(Fighter *f, int id);
extern int mission_is_enemy_wave_rule(void);
extern int mission_can_control_fighter(Fighter *f);
extern void fighter_start_move(Fighter *f, int n);
extern float math_atan2_turns(float x, float z);
extern void pose_overlay_clear(Fighter *f);
extern int effect_start_ground_burst(Fighter *f, int id);
extern void pause_menu_close(void);
int fighter_ringout_pick_fall_direction(Fighter *f);
void fighter_ringout_try_edge_catch(Fighter *f);
#pragma inline(Above, Most, Least)
static int Above(float a, float b) { return a > b; }
static float Most(float a, float b) { return a > b ? a : b; }
static float Least(float a, float b) { return a > b ? b : a; }
/* Runs a fighter near the edge of the stage. */
void fighter_ringout_update(Fighter *f)
{
    int hurt = f->airborne || f->air_flags || f->throw_role;
    GameState *gs = &g_match;
    float base;
    int dir;
    float edge;
    if (gs->scene == 21)
        return;
    {

        float d = (f->edge_distance - f->smooth_edge_distance) / 16.0f;
        float step;
        if (d > 0.0f)
            step = 0.1f > d ? d : 0.1f;
        else
            step = d > -0.1f ? d : -0.1f;

        f->smooth_edge_distance += step;

        f->smooth_edge_distance = MAX(0.0f, f->smooth_edge_distance);

    }
    fighter_ringout_update_recovery_ramp(f);

    switch (gs->scene) {

    case 1:
    case 17:
    case 18:
    case 19:
    case 15:
    case 22:
    case 6:
    case 25:
        break;

    case 3:
        f->can_fall_off_ring = 0;

        f->ringout_state = 0;

        while (0) ; /* SHC regalloc barrier */

        f->ring_edge_mode = 1;
        f->recovery_ramp = 1.0f;

        break;

    default:
        return;

    }
    if (f->ringout_phase < 2 && f->ringout_state == 0) {

        if (f->opponent->root_matrix->y < -1.5f) {

            f->unk_7EBC = 0;

            f->can_fall_off_ring = -1;

        }
        switch (f->can_fall_off_ring) {

        case 0:
            f->ring_edge_mode = 1;

            break;

        case 1:
            if (hurt)
                f->ring_edge_mode = 0;
            else
                f->ring_edge_mode = 1;

            break;

        case -1:
            f->ring_edge_mode = 0;

            break;

        }
        if (!(f->ring_edge_rules & 1)) {

            f->unk_7EBC = 0;

            f->can_fall_off_ring = -1;

        }
        if (f->ring_edge_rules & 2 || cmdlist_is_demo_playing()) {

            f->ring_edge_mode = 1;

            f->can_fall_off_ring = 0;

        }
    } else {

        f->ring_edge_mode = -1;

        f->charge_state = 5;

        replay_record_event(f, 0xb60005);

    }
    if (f->ringout_phase < 2) {

        if (hurt) {

            if (f->can_fall_off_ring) {

                if (f->edge_contacts[0].w > 0.0f)
                    f->ringout_state = 1;
                else
                    f->ringout_state = 0;

                fighter_ringout_try_edge_catch(f);

            } else {

                f->ringout_state = 0;

            }
        } else {

            int over;
            float w, near;
            (void)&over;

            if (f->can_fall_off_ring) {

                over = 1;

            } else {

                if (f->unk_7EBC)
                    over = -1;
                else
                    over = 0;

                if (f->lying) {

                    over = (char *)&g_match - ((char *)&g_match + 1);

                    over = 0;

                }
            }
            if (f->recovering || f->recovery_ramp < 1.0f) {

                w = f->edge_contacts[0].w;

            } else {

                near = !(f->edge_contacts[1].w > f->edge_contacts[2].w) ? f->edge_contacts[2].w : f->edge_contacts[1].w; {

                    float m;
                    m = near + f->edge_contacts[0].w;

                } w = f->edge_contacts[0].w;

                if (77) ; else near++; /* SHC regalloc barrier */
                if (near > w)
                    w = near;
            }
            near = 0.0f;

            if (77) ; else near++; /* SHC regalloc barrier */
            if (0) near++;

            if (w > near)
                f->ringout_state = over;
        }
    } else {

        f->ringout_state = 1;

        if (gs->fall_level < 0.0f)
            f->pos.y = MAX(gs->ground_level + 1.0f, f->pos.y);
    }
    base = gs->ground_level;

    if (77) ; else gs->round_result = 3; /* SHC regalloc barrier */
    switch (f->ringout_state) {

    case 1:
        f->ground_height = base;

        f->input_enabled = 0;

        break;

    case 0:
        f->ground_height = 0.0f;

        if (gs->scene == 1) {

            if (mission_is_enemy_wave_rule())
                f->input_enabled = mission_can_control_fighter(f);
            else if (!f->defeat_kind)
                f->input_enabled = 1;
        }
        break;

    case -1:
        if (!f->unk_7EBC)
            f->ground_height = base;
        else
            f->ground_height = 0.0f;

        f->input_enabled = 0;

        break;

    }
    if (f->pos.y < f->ground_height) {

        f->pos.y = f->ground_height;

        f->landed = 1;

    }
    edge = -0.5f;

    switch (f->ringout_phase) {

    case 0:
        if (f->ringout_state) {

            dir = fighter_ringout_pick_fall_direction(f);

            if (dir == -1)
                f->ringout_state = 1;
        }
        switch (f->ringout_state) {

        case -1:
            if (!f->airborne || f->lying) {

                f->ringout_phase = 1;

                f->turn_pending = 1;

                fighter_start_move(f, dir);

                f->last_move_number = f->move_number;

            } else if (f->root_matrix->y < 0.0f) {

                if (dir == -1) {

                    f->ringout_phase = 3;

                    f->ringout_state = 1;

                } else {

                    f->ringout_phase = 1;

                    f->turn_pending = 1;

                    f->pos.y = 0.0f;

                    fighter_start_move(f, dir);

                    f->last_move_number = f->move_number;

                }
            }
            break;

        case 1:
            if (f->move_flags & 0x200) {

                if (f->root_matrix->y < 0.0f) {

                    f->ringout_phase = 3;

                    f->last_move_number = f->move_number;

                }
            } else if (f->release_frame < 256.0f) {

                if (f->frame < f->release_frame)
                    break;
                f->ringout_phase = 2;

                f->speed = f->target_speed = 0.0f;

                while (0); /* SHC regalloc barrier */

                fighter_ringout_clamp_fall_velocity(f);
            } else if (f->airborne) {

                if (f->lowest_y < 0.6f) {

                    f->ringout_phase = 2;

                    f->speed = f->target_speed = 0.0f;

                    fighter_ringout_clamp_fall_velocity(f);

                }
            } else {

                dir = fighter_ringout_pick_fall_direction(f);

                if (f->edge_distance > edge && dir != -1) {

                    f->ringout_phase = 5;

                    if (!f->lying)
                        dir += 1;
                    else
                        dir += 2;

                    f->turn_pending = 1;

                    fighter_start_move(f, dir);

                    f->pos.y = 0.0f;

                    f->last_move_number = f->move_number;

                } else {

                    f->ringout_phase = 2;

                    f->speed = f->target_speed = 0.0f;

                    f->velocity_y = f->last_move_y > -0.04f ? -0.04f : f->last_move_y;

                    f->gravity = 0.0f;

                }
            }
            break;

        }
        break;

    case 1:
        f->pos.y = 0.0f;

        f->ground_height = 0.0f;

        if (f->move_number != f->last_move_number) {

            f->last_move_number = f->move_number;

            f->ringout_phase = 5;

        }
        break;

    case 5: {

            float c, s;
            float turn = math_atan2_turns(f->pos.x, f->pos.z);
            fsca((int)(turn * 65536.0f), &s, &c);

            f->pos.x += s * 0.016f;

            f->pos.z += c * 0.016f;

            f->pos.y = 0.0f;

            if (f->move_number != f->last_move_number && f->lying) {

                f->ringout_phase = 6;

                f->pos.y = f->ground_height;

                f->fall_phase = -1;

            }
            break;

        }
    case 2:
        f->velocity_y = f->velocity_y > 0.0f ? 0.0f : f->velocity_y;

        pose_overlay_clear(f);

        f->speed = f->target_speed = 0.0f;

        f->next_move = -1;

        f->next_move_delay = 0;

        if (f->landed) {


            f->speed = f->target_speed = 1.0f;
            f->ringout_phase = 6;

            f->pos.y = f->ground_height;

            f->fall_phase = -1;

        } else {

            fighter_ringout_try_edge_catch(f);

        }
        break;

    case 3:
        if (f->move_number != f->last_move_number) {

            f->ringout_phase = 6;

            f->fall_phase = -1;

        } else {

            fighter_ringout_try_edge_catch(f);

        }
        break;

    case 4:
        if (f->move_number != f->last_move_number) {

            f->ringout_phase = 6;

            f->fall_phase = -1;

        }
        break;

    case 6:
        f->fall_phase = -1;

        f->velocity_y = 0.0f;

        f->ring_edge_mode = -1;

        break;

    }
    if (gs->fall_level < 0.0f && !(f->root_matrix->y > gs->fall_level) && !f->ground_burst_done) {

        replay_record_event(f, effect_start_ground_burst(f, 0x80cf));

        f->ground_burst_done = 1;

    }
    if (f->ringout_state == 1 && edge > f->root_matrix->y) {

        if (!f->defeat_kind && !gs->round_result) {

            f->defeat_kind = 3;

            f->life = 0.0f;

            pause_menu_close();

        }
        if (f->root_matrix->y < -2.0f) {

            f->throw_role = 0;

            f->input_enabled = 0;

        }
    }
}
extern unsigned short g_ringout_fall_motions_standing[], g_ringout_fall_motions_downed_front[], g_ringout_fall_motions_downed_back[];

int fighter_ringout_pick_fall_direction(Fighter *f)
{
    int n;
    int r;
    float t = f->body_angle;
    t -= f->edge_angle;
    t += 0.125f;
    n = ((int)(t * 4096.0f) >> 10) & 3;
    if (f->airborne) {
        switch (f->lying_roll_quadrant) {
        case 1:
        case 3:
            r = -1;
            break;
        default:
            if (f->lying_side >= 0)
                r = g_ringout_fall_motions_downed_front[n];
            else
                r = g_ringout_fall_motions_downed_back[n];
            r++;
            break;
        }
    } else if (f->lying) {
        if (f->lying_side >= 0)
            r = g_ringout_fall_motions_downed_front[n];
        else
            r = g_ringout_fall_motions_downed_back[n];
    } else
    r = g_ringout_fall_motions_standing[n];
    return r;
}
extern void fighter_start_move(Fighter *p0, int n1);
extern short g_edge_catch_joint_ids[];
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void math_mtx_mul_rot(Mtx *out, Mtx *a, Mtx *b);
extern float math_atan2_turns(float x, float z);

void fighter_ringout_try_edge_catch(Fighter *f)
{
    float s;
    float c;
    float near;
    Mtx m;
    Vec4 *p;
    Mtx *node;
    int best;
    int i;
    int k;
    if (f->throw_role)
        return;
    if (!f->ringout_state)
        return;
    if (f->lying_roll_quadrant & 1)
        return;
    p = &f->edge_contacts[1];
    near = 10.0f;
    for (i = 1; i < 4; i++, p++) {
        if (p->w < near) {
            near = p->w;
            best = i;
        }
    }
    if (near == 10.0f)
        return;
    if (((Mtx *)f->pose_matrices)[g_edge_catch_joint_ids[best]].y > 0.3f)
        return;
    if (!(near < 0.3f))
        return;
    if (best != 3)
        k = 0;
    else
        k = 1;
    if (f->lying_pitch + 0.25f >= 0.5f)
        k += 2;
    f->start_frame = 0.0f;
    f->mtx_394 = *f->root_matrix;
    f->mtx_354 = f->last_pose_matrices[1].cur;
    math_mtx_rot_zyx(&m, 0.0f, 0.25f, 0.0f);
    math_mtx_mul_rot(&f->mtx_354, &m, &f->mtx_354);
    f->tumble_spin_x = f->tumble_spin_y = f->tumble_spin_z = 0.0f;
    fighter_start_move(f, k + 0x1009);
    f->last_move_number = f->move_number;
    f->ringout_phase = 4;
    f->gravity = 0.0f;
    f->velocity_y = 0.05f;
    fsca((int)(math_atan2_turns(f->last_root_matrix->x, f->last_root_matrix->z) * 65536.0f), &s, &c);
    f->velocity_x += s * 0.04f;
    f->velocity_z += c * 0.04f;
}
