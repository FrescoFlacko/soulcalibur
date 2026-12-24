/* @unit 8c0305c0-8c031420 @fill NOP:00 -round=zero -speed */
/* The height a fighter stands at: falling off the stage, hanging at its edge and getting back up. */
#include "game/game_state.h"
#include "game/sc_gameplay_defs.h"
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
    f->ringout_phase = SC_RINGOUT_NONE;
    f->edge_contacts[0].w = f->edge_contacts[1].w = f->edge_contacts[2].w = f->edge_contacts[3].w =
        0.0f;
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
    f->ringout_phase = SC_RINGOUT_NONE;
}

#define RECOVERY_RAMP_STEP 0.0625f

void fighter_ringout_update_recovery_ramp(Fighter *f)
{
    if (f->recovering = f->lying || f->airborne || f->air_flags || f->throw_role) {
        f->recovery_ramp = 0.5f;
    } else {
        f->recovery_ramp += RECOVERY_RAMP_STEP;
        f->recovery_ramp = f->recovery_ramp > 1.0f ? 1.0f : f->recovery_ramp;
    }
}

/* A fall starts with the speed of the move, within limits. */
#define LEAST_FALL_SPEED (-0.04f)
#define MAX_SIDE_SPEED 0.1f
#define EDGE_DISTANCE_EASE 16.0f
#define EDGE_DISTANCE_STEP 0.1f
#define OPPONENT_FELL_HEIGHT (-1.5f)
#define EVENT_CHARGE_CLEARED 0xb60005
#define MOVE_FLAG_9 0x200
#define RELEASE_FRAME_MOST 256.0f
#define FALL_HEIGHT 0.6f
#define FALL_MOVE_STEP 0.016f
#define GROUND_BURST_RINGOUT 0x80cf
#define EIGHTH_TURN 0.125f
#define QUADRANT_SHIFT 10
#define QUADRANT_MASK 3
#define ROLLED_TO_A_SIDE 3

void fighter_ringout_clamp_fall_velocity(Fighter *f)
{
    f->velocity_y = f->last_move_y > LEAST_FALL_SPEED ? LEAST_FALL_SPEED : f->last_move_y;
    f->velocity_x = MAX_SIDE_SPEED > f->last_move_x ? f->last_move_x : MAX_SIDE_SPEED;
    f->velocity_x = f->velocity_x > -MAX_SIDE_SPEED ? f->velocity_x : -MAX_SIDE_SPEED;
    f->velocity_z = MAX_SIDE_SPEED > f->last_move_z ? f->last_move_z : MAX_SIDE_SPEED;
    f->velocity_z = f->velocity_z > -MAX_SIDE_SPEED ? f->velocity_z : -MAX_SIDE_SPEED;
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
static int Above(float left, float right)
{
    return left > right;
}
static float Most(float left, float right)
{
    return left > right ? left : right;
}
static float Least(float left, float right)
{
    return left > right ? right : left;
}
/* Runs a fighter near the edge of the stage. */
void fighter_ringout_update(Fighter *f)
{
    int off_balance = f->airborne || f->air_flags || f->throw_role;
    GameState *game = &g_match;
    float base;
    int fall_move;
    float below_ring;
    if (game->scene == SC_SCENE_CHALLENGER_IN_REPLAY)
        return;
    {
        float change = (f->edge_distance - f->smooth_edge_distance) / EDGE_DISTANCE_EASE;
        float step;
        if (change > 0.0f)
            step = EDGE_DISTANCE_STEP > change ? change : EDGE_DISTANCE_STEP;
        else
            step = change > -EDGE_DISTANCE_STEP ? change : -EDGE_DISTANCE_STEP;
        f->smooth_edge_distance += step;
        f->smooth_edge_distance = MAX(0.0f, f->smooth_edge_distance);
    }
    fighter_ringout_update_recovery_ramp(f);
    /* Falling out of the ring only counts in these scenes. */
    switch (game->scene) {
    case SC_SCENE_FIGHT:
    case SC_SCENE_DEMO_FIGHT:
    case SC_SCENE_DEMO_SHOWCASE:
    case SC_SCENE_DEMO_KIND_2:
    case SC_SCENE_PROFILE:
    case SC_SCENE_KO:
    case SC_SCENE_CHALLENGER:
    case SC_SCENE_CHALLENGER_AFTER_KO:
        break;
    case SC_SCENE_GAME_OVER:
        f->can_fall_off_ring = 0;
        f->ringout_state = 0;
        while (0)
            ; /* SHC regalloc barrier */
        f->ring_edge_mode = 1;
        f->recovery_ramp = 1.0f;
        break;
    default:
        return;
    }
    if (f->ringout_phase < SC_RINGOUT_FALLING && f->ringout_state == 0) {
        if (f->opponent->root_matrix->y < OPPONENT_FELL_HEIGHT) {
            f->unk_7EBC = 0;
            f->can_fall_off_ring = -1;
        }
        switch (f->can_fall_off_ring) {
        case 0:
            f->ring_edge_mode = 1;
            break;
        case 1:
            if (off_balance)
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
        f->charge_state = SC_CHARGE_CLEARED;
        replay_record_event(f, EVENT_CHARGE_CLEARED);
    }
    if (f->ringout_phase < SC_RINGOUT_FALLING) {
        if (off_balance) {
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
                near = !(f->edge_contacts[1].w > f->edge_contacts[2].w) ? f->edge_contacts[2].w
                                                                        : f->edge_contacts[1].w;
                {
                    float unused_m;
                    unused_m = near + f->edge_contacts[0].w;
                }
                w = f->edge_contacts[0].w;
                if (77)
                    ;
                else
                    near++; /* SHC regalloc barrier */
                if (near > w)
                    w = near;
            }
            near = 0.0f;
            if (77)
                ;
            else
                near++; /* SHC regalloc barrier */
            if (0)
                near++; /* SHC regalloc barrier */
            if (w > near)
                f->ringout_state = over;
        }
    } else {
        f->ringout_state = 1;
        if (game->fall_level < 0.0f)
            f->pos.y = MAX(game->ground_level + 1.0f, f->pos.y);
    }
    base = game->ground_level;
    if (77)
        ;
    else
        game->round_result = 3; /* SHC regalloc barrier */
    /* Find the ring under the fighter. */
    switch (f->ringout_state) {
    case 1:
        f->ground_height = base;
        f->input_enabled = 0;
        break;
    case 0:
        f->ground_height = 0.0f;
        if (game->scene == SC_SCENE_FIGHT) {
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
    below_ring = -0.5f;
    /* The steps of the fall. */
    switch (f->ringout_phase) {
    case SC_RINGOUT_NONE:
        if (f->ringout_state) {
            fall_move = fighter_ringout_pick_fall_direction(f);
            if (fall_move == -1)
                f->ringout_state = 1;
        }
        switch (f->ringout_state) {
        case -1:
            if (!f->airborne || f->lying) {
                f->ringout_phase = SC_RINGOUT_TEETERING;
                f->turn_pending = 1;
                fighter_start_move(f, fall_move);
                f->last_move_number = f->move_number;
            } else if (f->root_matrix->y < 0.0f) {
                if (fall_move == -1) {
                    f->ringout_phase = SC_RINGOUT_TUMBLING;
                    f->ringout_state = 1;
                } else {
                    f->ringout_phase = SC_RINGOUT_TEETERING;
                    f->turn_pending = 1;
                    f->pos.y = 0.0f;
                    fighter_start_move(f, fall_move);
                    f->last_move_number = f->move_number;
                }
            }
            break;
        case 1:
            if (f->move_flags & MOVE_FLAG_9) {
                if (f->root_matrix->y < 0.0f) {
                    f->ringout_phase = SC_RINGOUT_TUMBLING;
                    f->last_move_number = f->move_number;
                }
            } else if (f->release_frame < RELEASE_FRAME_MOST) {
                if (f->frame < f->release_frame)
                    break;
                f->ringout_phase = SC_RINGOUT_FALLING;
                f->speed = f->target_speed = 0.0f;
                while (0)
                    ; /* SHC regalloc barrier */
                fighter_ringout_clamp_fall_velocity(f);
            } else if (f->airborne) {
                if (f->lowest_y < FALL_HEIGHT) {
                    f->ringout_phase = SC_RINGOUT_FALLING;
                    f->speed = f->target_speed = 0.0f;
                    fighter_ringout_clamp_fall_velocity(f);
                }
            } else {
                fall_move = fighter_ringout_pick_fall_direction(f);
                if (f->edge_distance > below_ring && fall_move != -1) {
                    f->ringout_phase = SC_RINGOUT_FALL_MOVE;
                    if (!f->lying)
                        fall_move += 1;
                    else
                        fall_move += 2;
                    f->turn_pending = 1;
                    fighter_start_move(f, fall_move);
                    f->pos.y = 0.0f;
                    f->last_move_number = f->move_number;
                } else {
                    f->ringout_phase = SC_RINGOUT_FALLING;
                    f->speed = f->target_speed = 0.0f;
                    f->velocity_y =
                        f->last_move_y > LEAST_FALL_SPEED ? LEAST_FALL_SPEED : f->last_move_y;
                    f->gravity = 0.0f;
                }
            }
            break;
        }
        break;
    case SC_RINGOUT_TEETERING:
        f->pos.y = 0.0f;
        f->ground_height = 0.0f;
        if (f->move_number != f->last_move_number) {
            f->last_move_number = f->move_number;
            f->ringout_phase = SC_RINGOUT_FALL_MOVE;
        }
        break;
    case SC_RINGOUT_FALL_MOVE: {
        float cosine, sine;
        float turn = math_atan2_turns(f->pos.x, f->pos.z);
        fsca((int)(turn * SC_ANGLE_UNITS), &sine, &cosine);
        f->pos.x += sine * FALL_MOVE_STEP;
        f->pos.z += cosine * FALL_MOVE_STEP;
        f->pos.y = 0.0f;
        if (f->move_number != f->last_move_number && f->lying) {
            f->ringout_phase = SC_RINGOUT_LANDED;
            f->pos.y = f->ground_height;
            f->fall_phase = -1;
        }
        break;
    }
    case SC_RINGOUT_FALLING:
        f->velocity_y = f->velocity_y > 0.0f ? 0.0f : f->velocity_y;
        pose_overlay_clear(f);
        f->speed = f->target_speed = 0.0f;
        f->next_move = -1;
        f->next_move_delay = 0;
        if (f->landed) {
            f->speed = f->target_speed = 1.0f;
            f->ringout_phase = SC_RINGOUT_LANDED;
            f->pos.y = f->ground_height;
            f->fall_phase = -1;
        } else {
            fighter_ringout_try_edge_catch(f);
        }
        break;
    case SC_RINGOUT_TUMBLING:
        if (f->move_number != f->last_move_number) {
            f->ringout_phase = SC_RINGOUT_LANDED;
            f->fall_phase = -1;
        } else {
            fighter_ringout_try_edge_catch(f);
        }
        break;
    case SC_RINGOUT_EDGE_CATCH:
        if (f->move_number != f->last_move_number) {
            f->ringout_phase = SC_RINGOUT_LANDED;
            f->fall_phase = -1;
        }
        break;
    case SC_RINGOUT_LANDED:
        f->fall_phase = -1;
        f->velocity_y = 0.0f;
        f->ring_edge_mode = -1;
        break;
    }
    /* Hitting the ground below the ring. */
    if (game->fall_level < 0.0f && !(f->root_matrix->y > game->fall_level) &&
        !f->ground_burst_done) {
        replay_record_event(f, effect_start_ground_burst(f, GROUND_BURST_RINGOUT));
        f->ground_burst_done = 1;
    }
    if (f->ringout_state == 1 && below_ring > f->root_matrix->y) {
        if (!f->defeat_kind && !game->round_result) {
            f->defeat_kind = SC_DEFEAT_RING_OUT;
            f->life = 0.0f;
            pause_menu_close();
        }
        if (f->root_matrix->y < -2.0f) {
            f->throw_role = SC_THROW_NONE;
            f->input_enabled = 0;
        }
    }
}
extern unsigned short g_ringout_fall_motions_standing[], g_ringout_fall_motions_downed_front[],
    g_ringout_fall_motions_downed_back[];

int fighter_ringout_pick_fall_direction(Fighter *f)
{
    int quadrant;
    int move;
    float angle = f->body_angle;
    angle -= f->edge_angle;
    angle += EIGHTH_TURN;
    quadrant = ((int)(angle * SC_FIXED_ONE) >> QUADRANT_SHIFT) & QUADRANT_MASK;
    if (f->airborne) {
        switch (f->lying_roll_quadrant) {
        case 1:
        case ROLLED_TO_A_SIDE:
            move = -1;
            break;
        default:
            if (f->lying_side >= 0)
                move = g_ringout_fall_motions_downed_front[quadrant];
            else
                move = g_ringout_fall_motions_downed_back[quadrant];
            move++;
            break;
        }
    } else if (f->lying) {
        if (f->lying_side >= 0)
            move = g_ringout_fall_motions_downed_front[quadrant];
        else
            move = g_ringout_fall_motions_downed_back[quadrant];
    } else
        move = g_ringout_fall_motions_standing[quadrant];
    return move;
}
extern void fighter_start_move(Fighter *p0, int n1);
extern short g_edge_catch_joint_ids[];
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void math_mtx_mul_rot(Mtx *out, Mtx *a, Mtx *b);
extern float math_atan2_turns(float x, float z);

/* Catching the edge with a hand or foot in a fall. */
#define NO_CONTACT 10.0f
#define CONTACTS 4
#define CATCH_HEIGHT 0.3f
#define CATCH_DISTANCE 0.3f
#define LAST_CONTACT 3
#define EDGE_CATCH_MOVE 0x1009
#define CATCH_LIFT 0.05f
#define CATCH_PUSH 0.04f

void fighter_ringout_try_edge_catch(Fighter *f)
{
    float sine;
    float cosine;
    float near;
    Mtx quarter_turn;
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
    near = NO_CONTACT;
    for (i = 1; i < CONTACTS; i++, p++) {
        if (p->w < near) {
            near = p->w;
            best = i;
        }
    }
    if (near == NO_CONTACT)
        return;
    if (((Mtx *)f->pose_matrices)[g_edge_catch_joint_ids[best]].y > CATCH_HEIGHT)
        return;
    if (!(near < CATCH_DISTANCE))
        return;
    if (best != LAST_CONTACT)
        k = 0;
    else
        k = 1;
    if (f->lying_pitch + SC_QUARTER_TURN >= 0.5f)
        k += 2;
    f->start_frame = 0.0f;
    f->mtx_394 = *f->root_matrix;
    f->mtx_354 = f->last_pose_matrices[1].cur;
    math_mtx_rot_zyx(&quarter_turn, 0.0f, 0.25f, 0.0f);
    math_mtx_mul_rot(&f->mtx_354, &quarter_turn, &f->mtx_354);
    f->tumble_spin_x = f->tumble_spin_y = f->tumble_spin_z = 0.0f;
    fighter_start_move(f, k + EDGE_CATCH_MOVE);
    f->last_move_number = f->move_number;
    f->ringout_phase = SC_RINGOUT_EDGE_CATCH;
    f->gravity = 0.0f;
    f->velocity_y = CATCH_LIFT;
    fsca((int)(math_atan2_turns(f->last_root_matrix->x, f->last_root_matrix->z) * SC_ANGLE_UNITS),
         &sine, &cosine);
    f->velocity_x += sine * CATCH_PUSH;
    f->velocity_z += cosine * CATCH_PUSH;
}
