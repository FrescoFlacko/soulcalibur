/* @unit 8c0166e0-8c018420 @fill NOP -round=zero -speed */
/* Starts moves and checks the cancel rules that lead from one move to the next. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern int g_match_rule, g_system_demo_kind, g_attack_guard_point_enabled;
extern float g_air_combo_angle_table[], g_air_combo_power_table[];
extern char g_airborne_sector_table[];
extern void fighter_reset_move_queue(Fighter *f);
extern void motion_orders_run_entry(Fighter *f);
extern void motion_run_op(Fighter *f, int op, int arg);
extern void fighter_apply_move_turn(Fighter *f);
extern float njFraction(float x);
extern void weapon_set_visible_parts(Fighter *f, int n);
extern void fighter_load_move_header(Fighter *f, int v, int start);
extern int motion_id_get_pack(int id);
extern int motion_id_get_number(int id);
extern int motion_get_pack_count(int pack);
extern int mission_filter_hit(Fighter *f);
extern void fighter_sync_position_from_pose(Fighter *f);
extern int motion_get_frame_count(int pack, int no);
extern void motion_get_hip_offset(int pack, int no, Vec4 *out, Fighter *f, float t);
extern int motion_get_flags(int pack, int no);
extern float motion_get_base_turn(int pack, int no);
extern float math_wrap_half_turn(float x);
extern float math_fixed12_to_float(int n);
extern void fighter_ringout_clear_state(Fighter *f);
extern void pose_clear_limb_goals(Fighter *f);
extern void fighter_set_homing_params(Fighter *f, int n);
extern void fighter_set_airborne(Fighter *f, int n);
extern void fighter_clear_airborne(Fighter *f);
extern void pose_overlay_start_fade(Fighter *f, float x);
extern void pose_overlay_clear(Fighter *f);
extern void fighter_reset_combo_count(Fighter *f);
extern int move_get_reaction_type(Fighter *f, int v);
extern void fighter_ringout_update_recovery_ramp(Fighter *f);
extern void charge_reset(Fighter *f);
extern void fighter_reset_run_buildup(Fighter *f);
extern void math_polar_to_vector(float *out, float r, float a, float b);
extern void pose_pin_limbs_to_current(Fighter *f);
extern void effect_kill_for_fighter(Fighter *f);
extern void fighter_update_attack_phase(Fighter *f);
extern void noop_stub_move_started(Fighter *f);
extern void fighter_count_move_use(Fighter *f, int *move, int n);
extern void motion_events_skip_to_frame(Fighter *f);
extern void fighter_update_relative_side_flags(Fighter *f);
extern int move_id_get_bank(int v);
extern int script_test_conditions(Fighter *f, int arg, int test);
extern void motion_orders_run_cancel(Fighter *f);
extern int move_is_attack(Fighter *f, int v);

/* One line of a move's cancel list: which input, in which frames, starts which move. */
typedef struct {
    unsigned char code;
    union {
        signed char s;
        unsigned char u;
    } test;
    unsigned short buttons;
    unsigned char from;
    unsigned char to;
    unsigned char start;
    unsigned char pad_0007;
    unsigned short move;
    unsigned short arg;
} Rule;

/* A shared list of rules, by number */
typedef struct {
    char pad_0000[0x34];
    int first[64];
    int count[64];
} RuleBook;

/* The rule tables of a fighter's own moves [0] and of the shared ones [1] */
typedef struct {
    char pad_0000[0x7B5C];
    RuleBook *book[2]; /* 0x7B5C */
    char *unk_7B64[2];
    Rule *list[2]; /* 0x7B6C */
} RuleTables;

/* The head of a move: its flags, the pose it plays, how the player turns while it runs and how it homes in. */
typedef struct {
    union {
        int bits;
        struct {
            unsigned short unk_0000;
            unsigned short next;
        } w;
    } flags;
    int unk_0004;
    unsigned short pose;
    char pad_000A[0x8];
    unsigned char weight;
    char pad_0013[0x5];
    signed char early_end;
    signed char turn;
    unsigned short homing;
} MoveHead;

extern void charge_set_hold_buttons(Fighter *f, Rule *r);
int fighter_start_move(Fighter *f, int move);
int fighter_check_cancel_group(Fighter *f, Rule *r, int count, int from, float start, int to,
                               int check);

typedef struct StepPower {
    unsigned int power;
    short angle;
    short turn;
} StepPower;

typedef struct {
    char pad_0000[0x28];
    StepPower steps[4];
    StepPower alt_steps[4];
} StepTable;

#pragma inline(set_table)
static void set_table(Fighter *f, char *table)
{
    f->sector_table = table;
}

#pragma inline(clear_step)
static void clear_step(StepPower *step_power)
{
    step_power->power = 0;
}

#pragma inline(clear_steps)
static void clear_steps(StepPower *step_power)
{
    step_power[0].power = step_power[1].power = step_power[2].power = step_power[3].power =
        step_power[4].power = 0;
}

#pragma inline(fill_steps)
static void fill_steps(StepPower *step_power, unsigned int v)
{
    step_power[0].power = step_power[1].power = step_power[2].power = step_power[3].power =
        step_power[4].power = v;
}

#pragma inline(clear_eight_way_run)
static void clear_eight_way_run(Fighter *f)
{
    f->eight_way_run_state = 0;
    f->eight_way_run_time = 0;
}

/* Bits of the flags that come with a motion. */
#define MOTION_IS_THROW 1
#define MOTION_IS_VICTIM 2
#define MOTION_FLAG_7AF0 4
#define MOTION_LOOKS_AWAY 8
#define THROW_POS_WEIGHT 0x200
#define SOUND_VARIANT_NORMAL 3

/* State a move sets when it starts. */
#define FADE_STEP (-0.125f)

/* The stick is at the back of a fighter who runs backwards. */
#define STICK_DOWN_RIGHT 3
#define STICK_RIGHT 6
#define STICK_UP_RIGHT 9
#define CAMERA_FOLLOW_FAST 0.6875f
#define CAMERA_FOLLOW_SLOW 0.1875f
#define FIRST_ATTACK_MOVE 114
#define AIRBORNE_PUSH_SHARE 0.125f

/* Expressions of the face. */
#define EXPRESSION_GUARD 5
#define EXPRESSION_HIT 8
#define EXPRESSION_KEPT 9
#define LOW_LIFE 50.0f
#define LAST_AIR_COMBO_ROW 9
#define AIR_FLAG_NO_LIFT 0x100000

/* Starts a move, or runs a single script command when the top bit of the number is set (it then returns 1). Starting
 * a move loads its header and motion, places the fighter so that the motion goes on where the last one stopped, puts
 * the victim of a throw into its own move, and sets every state flag that the header asks for. A reaction also gets
 * its knockback here. */
int fighter_start_move(Fighter *f, int arg)
{
    int move = arg;
    Fighter *opp = f->opponent;
    int motion_no;
    int pack;
    int flags;
    int pack_id;
    int last_motion;
    float time;
    Vec4 hip;
    float sine;
    float cosine;
    int unused_hits;
    int header_value;
    int index;
    float offset_x;
    float offset_z;
    StepPower *step;
    float power;
    float angle;
    float turn;
    float own_part;
    float opp_part;
    float total_weight;

    if (f->active == 0)
        return 0;
    if (move == -1)
        move = 0;
    for (;;) {
        break;
    } /* SHC regalloc barrier */
    if (g_match_rule != SC_RULE_MISSION)
        f->motion_rate = 1.0f;
    f->flags_to_set = 0;
    f->flags_to_keep = -1;
    f->move_variation = 0;
    motion_orders_run_entry(f);
    f->skip_cancel_rules = 0;
    /* An ordinary move: clean up after the last one and load the header. */
    if ((move & SC_MOVE_IS_OP) == 0) {
        move += f->move_variation;
        fighter_apply_move_turn(f);
        clear_eight_way_run(f);
        if (f->last_move_id != move)
            f->unk_7A98 = 0;
        f->last_move_id = f->move_id = move;
        if (f->unk_7A98 == 0) {
            if (f->is_running == 0)
                f->frames_played = f->frame = f->start_frame;
            else {
                time = njFraction(f->frame);
                f->frames_played = f->frame = f->start_frame + time;
            }
        } else {
            f->frame = njFraction(f->frame);
        }
        f->ticks_played = (int)f->frames_played;
        f->follow_header = -1;
        weapon_set_visible_parts(f, -1);
        if (f->continue_motion == 0) {
            f->turn_offset_mode = 0;
            f->turn_offset = 0.0f;
            f->turn_offset_target = 0.0f;
            f->homing_enabled = 1;
        }
        fighter_load_move_header(f, move, 1);
        f->start_move_header = f->move_header;
        /* Find the motion; the victim of a throw plays one from the thrower's pack. */
        if (f->throw_role != SC_THROW_VICTIM) {
            motion_no = ((MoveHead *)f->move_header)->pose;
            pack_id = f->motion_pack_id = motion_id_get_pack(motion_no);
            motion_no = motion_id_get_number(motion_no);
            pack = f->motion_packs[pack_id];
            f->motion_pack = pack;
            last_motion = motion_get_pack_count(pack) - 1;
            motion_no = motion_no > 0 ? motion_no : 0;
            motion_no = motion_no < last_motion ? motion_no : last_motion;
            f->motion_id = motion_no;
            f->contact_blend_motion = motion_no + 1 < last_motion ? motion_no + 1 : last_motion;
            if (f->throw_role == SC_THROW_ATTACKER)
                f->turn_pending = 1;
        } else {
            motion_no = ((MoveHead *)f->move_header)->pose;
            pack_id = f->motion_pack_id = motion_id_get_pack(motion_no);
            motion_no = motion_id_get_number(motion_no);
            pack = opp->motion_packs[pack_id];
            f->motion_pack = pack;
            f->motion_id = motion_no;
            f->damage = opp->attack_damage * opp->attack_scale * f->defense_scale;
            if (g_match_rule == SC_RULE_MISSION && mission_filter_hit(f)) {
                f->damage = 0.0f;
                opp->attack_damage = 0.0f;
            }
            f->down_power = (float)((unsigned char *)opp->attack)[10];
        }
        if (f->continue_motion == 0) {
            fighter_sync_position_from_pose(f);
            f->move_velocity_z = 0.0f;
            f->move_velocity_y = 0.0f;
            f->move_velocity_x = 0.0f;
        } else if (f->pose_updates > 0.0f) {
            float end = f->last_frame;

            time = end < (float)motion_get_frame_count(pack, motion_no) - 1.0f
                       ? end
                       : (float)motion_get_frame_count(pack, motion_no) - 1.0f;
            time = time > 0.0f ? time : 0.0f;
            if (0) {
                f->hold_distance_step = hip.x;
                f->hold_distance_step = hip.x;
            } /* SHC regalloc barrier */
            motion_get_hip_offset(pack, motion_no, &hip, f, time);
            angle = -f->angle;
            fsca(angle * SC_ANGLE_UNITS, &sine, &cosine);
            {
                offset_x = f->pos.x + hip.x * cosine - hip.z * sine;
                offset_z = f->pos.z + hip.x * sine + hip.z * cosine;
                f->pos.x -= offset_x - f->last_root_matrix->x;
                f->pos.z -= offset_z - f->last_root_matrix->z;
            }
        }
        switch (move) {
        case 14:
            f->unk_7A9C = 15;
            break;
        case 15:
        case 13:
            f->unk_7A9C = 14;
            break;
        case 22:
        case 21:
            f->unk_7A9C = 22;
            break;
        default:
            f->unk_7A9C = -1;
            break;
        }
        f->motion_flags = motion_get_flags(pack, motion_no);
        if (0) {
            f->skip_cancel_rules = motion_no;
            f->skip_cancel_rules = motion_no;
        } /* SHC regalloc barrier */
        f->motion_base_turn = motion_get_base_turn(pack, motion_no);
        if (f->motion_base_turn == 0.5f)
            f->motion_base_turn = -0.5f;
        if (f->motion_flags & MOTION_FLAG_7AF0)
            f->unk_7AF0 = 1;
        else
            f->unk_7AF0 = 0;
        f->throw_role = SC_THROW_NONE;
        /* A throw: line the opponent up and start its move as well. */
        if (f->throw_data && (f->motion_flags & MOTION_IS_THROW)) {
            float sine;
            float cosine;

            f->throw_role = SC_THROW_ATTACKER;
            fighter_ringout_clear_state(f);
            motion_get_hip_offset(pack, motion_no, &hip, f, 0.0f);
            angle = f->angle;
            angle = math_wrap_half_turn(angle - f->motion_base_turn);
            fsca(angle * SC_ANGLE_UNITS, &sine, &cosine);
            offset_x = hip.x * cosine - hip.z * sine;
            offset_z = -(hip.x * sine) - hip.z * cosine;
            if (f->motion_base_turn == 0.0f || f->motion_base_turn == -0.5f) {
                f->angle = math_wrap_half_turn(f->angle);
                opp->angle = math_wrap_half_turn(f->angle - f->motion_base_turn);
            } else {
                f->angle = math_wrap_half_turn(opp->angle - f->motion_base_turn);
                offset_x = -offset_x;
                offset_z = -offset_z;
            }
            opp->turn_pending = 0;
            opp->last_pos.x = f->pos.x + offset_x;
            opp->last_pos.z = f->pos.z + offset_z;
            opp->last_pos.w = math_fixed12_to_float(THROW_POS_WEIGHT);
            f->pos.x += offset_x;
            f->pos.z += offset_z;
            opp->throw_role = SC_THROW_VICTIM;
            fighter_ringout_clear_state(opp);
            fighter_start_move(opp, ((MoveHead *)f->throw_data)->flags.w.next);
        } else if (f->motion_flags & MOTION_IS_VICTIM) {
            f->throw_role = SC_THROW_VICTIM;
        }
        /* Timing, homing and speed. */
        f->end_frame = (float)motion_get_frame_count(f->motion_pack, f->motion_id);
        f->tick = (int)f->frame;
        f->tick_count = (int)f->end_frame;
        f->base_speed = 1.0f;
        f->speed = f->target_speed = f->base_speed;
        f->speed_loss = 0.0f;
        f->next_move_delay = 0;
        f->outside_active_frames = 1;
        f->lock_guard_height = 0;
        f->landed = 0;
        if (f->whip_extended)
            f->attack_sound_variant = 0;
        else
            f->attack_sound_variant = SOUND_VARIANT_NORMAL;
        weapon_set_visible_parts(f, -1);
        f->hidden = 0;
        pose_clear_limb_goals(f);
        fighter_reset_move_queue(f);
        f->hold_next_move = 0;
        header_value = ((MoveHead *)f->move_header)->turn;
        if (header_value == 1)
            f->move_turn = 1.0f;
        else
            f->move_turn =
                math_wrap_half_turn(math_fixed12_to_float(((MoveHead *)f->move_header)->turn << 4));
        fighter_set_homing_params(f, ((MoveHead *)f->move_header)->homing);
        if (0) {
            register int d = f->skip_cancel_rules;
            f->next_move_delay = d;
        } /* SHC regalloc barrier */
        header_value = ((MoveHead *)f->move_header)->early_end;
        if (header_value < 0)
            header_value += f->tick_count;
        f->early_end_frame = header_value;
        /* Each bit of the header flags sets one piece of state. */
        flags = ((MoveHead *)f->move_header)->flags.bits;
        flags |= f->flags_to_set;
        flags &= f->flags_to_keep;
        f->move_flags = flags;
        if (flags & SC_MOVE_FLAG_CROUCHING) {
            f->crouching = 1;
            if (f->follow_header == -1)
                f->follow_header = 1;
        } else {
            f->crouching = 0;
            if (f->follow_header == -1)
                f->follow_header = 0;
        }
        f->lying = (flags & SC_MOVE_FLAG_LYING) != 0;
        if (flags & SC_MOVE_FLAG_AIRBORNE)
            fighter_set_airborne(f, 1);
        else
            fighter_clear_airborne(f);
        f->unk_7C70 = (flags & 0x40000) != 0;
        f->unk_7C74 = (flags & 8) != 0;
        if (flags & SC_MOVE_FLAG_LOOK)
            f->look_mode = 1;
        else if (f->motion_flags & MOTION_LOOKS_AWAY)
            f->look_mode = -1;
        else
            f->look_mode = 0;
        if (flags & SC_MOVE_FLAG_GUARD) {
            if (f->move_bank == SC_MOVE_BANK_COMMON)
                f->guard = -1;
            else
                f->guard = 1;
        } else {
            f->guard = 0;
        }
        if (flags & SC_MOVE_FLAG_FADE_IN) {
            if (f->unk_7A98 == 0) {
                own_part = FADE_STEP;
                opp_part = own_part;
                if (f->continue_motion)
                    pose_overlay_start_fade(f, opp_part);
                else
                    pose_overlay_start_fade(f, own_part);
            }
        } else {
            if (0) {
                register int d = f->skip_cancel_rules;
                f->next_move_delay = d;
            } /* SHC regalloc barrier */
            pose_overlay_clear(f);
        }
        f->guard_impact_on = (flags & SC_MOVE_FLAG_GUARD_IMPACT) != 0;
        f->is_running = (flags & SC_MOVE_FLAG_RUNNING) != 0;
        if (f->is_running && f->back_turned && f->style == SC_CHAR_VOLDO) {
            switch (f->stick.i_7898) {
            case STICK_DOWN_RIGHT:
            case STICK_RIGHT:
            case STICK_UP_RIGHT:
                f->is_backdashing = 1;
                break;
            default:
                f->is_backdashing = 0;
                break;
            }
        } else {
            f->is_backdashing = (flags & SC_MOVE_FLAG_BACKDASHING) != 0;
        }
        f->lying_side = 0;
        if (flags & SC_MOVE_FLAG_SIDE_PLUS)
            f->lying_side = 1;
        if (flags & SC_MOVE_FLAG_SIDE_MINUS)
            f->lying_side = -1;
        f->air_flags = flags & SC_MOVE_FLAG_AIR_BITS;
        f->unk_7CA0 = (flags & 0x1000000) != 0;
        if (f->unk_7CA4 = (flags & SC_MOVE_FLAG_IMPACT) != 0) {
            f->unk_7CA8 = 0;
            if (flags & 0x8000000)
                f->unk_7CA4 = -1;
        } else {
            if (f->unk_7CA8 = (flags & 0x8000000) != 0)
                fighter_reset_combo_count(f);
        }
        f->unk_7EBC = (flags & 0x4000000) != 0;
        f->move_stance_rule = 0;
        if ((f->reaction = move_get_reaction_type(f, move)) == 0) {
            f->air_combo_count = 0;
            f->combo_count = 0;
        } else {
            f->script_counter = 0;
        }
        if (flags & SC_MOVE_FLAG_TUMBLE)
            f->tumble_matrix = (int)&f->mtx_394;
        else
            f->tumble_matrix = 0;
        if (flags & SC_MOVE_FLAG_HOLD_DISTANCE) {
            f->hold_distance_on = 1;
            if (f->continue_motion == 0) {
                Mtx *own_root = f->last_root_matrix;
                Mtx *opp_root = opp->last_root_matrix;

                offset_x = own_root->x - opp_root->x;
                offset_z = own_root->z - opp_root->z;
                f->hold_distance = sqrt(offset_x * offset_x + offset_z * offset_z);
                f->hold_distance_step = 0.0f;
            }
        } else {
            f->hold_distance_on = 0;
        }
        if (flags & SC_MOVE_FLAG_NO_TRACK)
            f->track_scale = 0.0f;
        else
            f->track_scale = 1.0f;
        if (flags & SC_MOVE_FLAG_NO_HOMING)
            f->trackability = 0.0f;
        else
            f->trackability = 1.0f;
        f->track_bonus = 0.0f;
        f->can_fall_off_ring = ((flags & SC_MOVE_FLAG_CAN_FALL_OFF) != 0) | (f->ringout_state == 1);
        if (g_system_demo_kind == SC_DEMO_ENBU)
            f->can_fall_off_ring = 0;
        fighter_ringout_update_recovery_ramp(f);
        if (f->unk_7C9C = flags & 0x20)
            f->camera_follow_rate = CAMERA_FOLLOW_FAST;
        else
            f->camera_follow_rate = CAMERA_FOLLOW_SLOW;
        f->unk_7C98 = (flags & 0x2000000) != 0;
        if ((flags & 0x40000000) || f->move_bank == SC_MOVE_BANK_COMMON ||
            g_attack_guard_point_enabled == 0)
            goto off;
        if (move >= FIRST_ATTACK_MOVE) {
        off:
            f->guard_point = 0;
        } else {
            f->guard_point = 1;
        }
        if (f->charge_state < SC_CHARGE_AURA_RISE)
            charge_reset(f);
        /* Knockback and expression for the kind of reaction. */
        switch (f->reaction) {
        case SC_REACTION_IMPACT_3:
        case SC_REACTION_IMPACT_4:
        case SC_REACTION_GUARD:
            fighter_reset_run_buildup(f);
            step = &((StepPower *)f->step)[f->knockback_index];
            power = (float)step->power * f->knockback_scale / SC_MILLI;
            if (0) {
                f->hold_distance_step = total_weight;
            } /* SHC regalloc barrier */
            turn = math_fixed12_to_float(step->turn);
            angle = math_fixed12_to_float(step->angle);
            own_part = (float)((MoveHead *)f->profile)->weight;
            opp_part = (float)((MoveHead *)opp->profile)->weight;
            {
                float half = opp_part * 0.5f;
                own_part -= half;
                opp_part += half;
            }
            total_weight = own_part + opp_part;
            math_polar_to_vector(&f->velocity_x, power * opp_part / total_weight, angle, turn);
            if (0)
                f->skip_cancel_rules = index; /* SHC regalloc barrier */
            if (0) {
                f->hold_distance_step = turn;
            } /* SHC regalloc barrier */
            if (0) {
                f->hold_distance_step = angle;
                f->hold_distance_step = total_weight;
                f->hold_distance_step = power;
            } /* SHC regalloc barrier */
            if (opp->airborne)
                power *= AIRBORNE_PUSH_SHARE;
            math_polar_to_vector(&opp->velocity_x, power * own_part / total_weight, angle + 0.5f,
                                 turn);
            opp->velocity_y = 0.0f;
            f->expression = EXPRESSION_GUARD;

            goto stand;
        case SC_REACTION_HIT:
            fighter_reset_run_buildup(f);
            step = &((StepPower *)f->step)[f->knockback_index];
            if (f->reaction_move != -1) {
                power = (float)step->power * f->knockback_scale / SC_MILLI;
                turn = math_fixed12_to_float(step->turn);
                angle = math_fixed12_to_float(step->angle);
                if (power > 0.0f) {
                    math_polar_to_vector(&f->velocity_x, power, angle, turn);
                    f->velocity_y = 0.0f;
                }
            }
            pose_pin_limbs_to_current(f);
            f->expression = EXPRESSION_HIT;
            goto stand;
        case SC_REACTION_NONE:
            f->counter_kind = SC_COUNTER_NONE;
            if (f->expression != EXPRESSION_KEPT) {
                if (f->life > LOW_LIFE)
                    f->expression = 0;
                else
                    f->expression = 1;
            }
        stand:
            if (f->ringout_phase == SC_RINGOUT_NONE)
                f->pos.y = 0.0f;
            f->velocity_y = 0.0f;
            break;
        case SC_REACTION_LAUNCHED:
            fighter_reset_run_buildup(f);
            if (f->unk_7A98 == 0) {
                step = &((StepPower *)f->step)[f->knockback_index];
                if (f->reaction_move != -1 && step->power > 0) {
                    turn = math_fixed12_to_float(step->turn);
                    angle = math_fixed12_to_float(step->angle);
                    {
                        float flight_power;
                        int j;
                        float *unused_ptr;
                        flight_power = (float)step->power * f->knockback_scale / SC_MILLI;
                        own_part = turn > 0.0f ? turn : 0.0f;
                        j = f->air_combo_count;
                        if (j > LAST_AIR_COMBO_ROW)
                            j = LAST_AIR_COMBO_ROW;
                        if (0) {
                            f->skip_cancel_rules = 9;
                            f->skip_cancel_rules = 9;
                            f->skip_cancel_rules = 9;
                        } /* SHC regalloc barrier */
                        index = j;
                        turn += g_air_combo_angle_table[index];
                        if (!(turn > own_part))
                            own_part = turn;
                        flight_power *= g_air_combo_power_table[index];
                        math_polar_to_vector(&f->velocity_x, flight_power, angle, own_part);
                    }
                }
                pose_pin_limbs_to_current(f);
                if ((f->air_flags & AIR_FLAG_NO_LIFT) == 0)
                    f->pos.y = f->last_root_matrix->y;
                else
                    f->velocity_y = 0.0f;
                f->gravity = 0.0f;
            }
            fighter_set_airborne(f, -1);
            f->expression = EXPRESSION_HIT;
            break;
        case 5:
            fighter_reset_run_buildup(f);
            f->expression = 2;
            break;
        case 6:
            f->expression = 0;
            break;
        case SC_REACTION_LYING:
            f->expression = EXPRESSION_HIT;
            break;
        }
        if (f->reaction_move != -1) {
            if (0)
                ; /* SHC regalloc barrier */
            index = 0;
            step = (StepPower *)&opp->next_step[index];
            step[0].power = step[1].power = step[2].power = step[3].power = step[4].power = 0;
            effect_kill_for_fighter(f);
        }
        /* Tell the rest of the game that the move has begun. */
        fighter_update_attack_phase(f);
        if (f->attack)
            opp->counter_flags = 0;
        noop_stub_move_started(f);
        if (f->reaction == SC_REACTION_LAUNCHED)
            f->sector_table = g_airborne_sector_table;
        else if (f->lying)
            f->sector_table = (char *)((StepTable *)f->profile)->alt_steps;
        else
            f->sector_table = (char *)((StepTable *)f->profile)->steps;
        fighter_count_move_use(f, &move, (int)f->pose_updates);
        if (f->continue_motion)
            motion_events_skip_to_frame(f);
        f->continue_motion = 0;
        f->pose_updates = 0.0f;
        return 0;
    } else {
        motion_run_op(f, (unsigned char)move, 0);
        return 1;
    }
}

int fighter_force_move(Fighter *f, int move)
{
    int result;

    fighter_reset_move_queue(f);
    result = fighter_start_move(f, move);
    pose_clear_limb_goals(f);
    return result;
}

/* Cancel rules: held and pressed attack buttons are nibbles that start at bit 0 and bit 4. */
#define STICK_HELD_LONG 20
#define HELD_TO_FORBIDDEN_SHIFT 8
#define NEXT_MOVE_FLAG 0x800
#define WITHOUT_GUARD 0xEE
#define GROUP_ALWAYS 38
#define GROUP_FORM_2 42
#define GROUP_FORM_1 43
#define GROUP_SHARED 39
#define GROUP_ALTERNATE 41
#define GROUP_BANK_BIT 0x80
#define GROUP_NUMBER_MASK 0x7F
#define LAST_STICK_HELD 9
#define LAST_STICK_PUSHED 19
#define STICK_PUSHED_FIRST 10
#define FRESH_FRAMES 3
#define BUTTONS_BIT_15 0x8000
#define NEED_PRESSED_BITS 0xF0
#define NEED_HELD_BITS 0xF
#define NEED_FORBIDDEN_BITS 0xF00
#define MOVE_NONE 0x80A1
#define MOVE_FLAG_31 0x80000000

/* Walks the current move's cancel rules and queues the move of the first one the input satisfies.
   A rule holds between its `from` and `to` frames. `code` tests the stick:
     0 neutral, 1-9 held that way (numpad), 5 anything, 10 no input needed, 11-19 pushed that way (less than 3 frames),
     15 not neutral, 20 any fresh press, 21-29 held through the window, 30/31 up/down held, 32/33 down/up not held,
     36/37 `vertical_button_a`/`_b` held (up or down, whichever leads that way on screen), 38 always,
     39 and 41-43 a shared group of rules (42 only in form 2, 43 only in form 1). 34 and 35 never hold: they
     compare the code itself with a stick direction.
   `buttons` tests the attack buttons: bits 0-3 held, 4-7 pressed, 8-11 not held, or a special test from 0x1000 on:
     0x1000 anything, 0x1001/0x1002 none held/pressed, 0x1003/0x1004 some held/pressed, 0x1007 guard held. */
void fighter_check_cancel_rules(Fighter *f)
{
    Rule *rule = (Rule *)f->cancel_rules;
    unsigned int stick_now = f->stick.i_7898;
    int stick = stick_now;
    int stick_long = stick_now + STICK_HELD_LONG;
    int held_attacks = f->attack_held;
    int pressed_attacks = f->attack_pressed;
    int held_forbidden = held_attacks << HELD_TO_FORBIDDEN_SHIFT;
    int held = f->buttons_held.i_7888;
    int frame = (int)f->frame;
    int move_delay;
    int count;
    int code;
    int need;
    int need_bits;
    int a;
    int b;
    int move;
    float start;
    int held_mask;

    f->queued_move = 0;
    switch (f->next_move & ~NEXT_MOVE_FLAG) {
    case 2:
    case 3:
        if (held_attacks & 1) {
            held_attacks &= ~WITHOUT_GUARD;
            pressed_attacks &= ~WITHOUT_GUARD;
        }
        break;
    }
    /* Nothing to do while a queued move waits. */
    move_delay = f->next_move_delay;
    if (move_delay == 0 && f->hold_next_move == 0 && f->next_move != -1)
        return;
    if (f->skip_cancel_rules)
        return;
    fighter_update_relative_side_flags(f);
    /* Go through the rules until the input satisfies one. */
    for (count = ((unsigned short *)f->move_header)[10]; count > 0; count--, rule++) {
        need = rule->buttons;
        code = rule->code;
        switch (code) {
        case GROUP_ALWAYS:
            goto start;
        case GROUP_FORM_2:
            if (f->form != 2)
                continue;
            if (0)
                f->skip_cancel_rules = 39; /* SHC regalloc barrier */
            goto both;
        case GROUP_FORM_1:
            if (f->form != 1)
                continue;
        both:
            code = GROUP_SHARED;
        case GROUP_SHARED:
        got:
        case GROUP_ALTERNATE: {
            int id = rule->buttons;
            int from = rule->from;
            int to = rule->to;
            int side = (id & GROUP_BANK_BIT) ? 1 : 0;
            int old;
            Rule *list;
            int num;
            int check;
            int got;

            id &= GROUP_NUMBER_MASK;
            old = f->move_bank;
            f->move_bank = side;
            list = &((RuleTables *)f)->list[side][((RuleTables *)f)->book[side]->first[id]];
            num = ((RuleTables *)f)->book[side]->count[id];
            if (0) { /* SHC regalloc barrier */
                f->next_move_delay = to;
                f->next_move_delay = to;
                f->next_move_delay = to;
                f->next_move_delay = old;
                f->next_move_delay = old;
                f->next_move_delay = old;
                f->next_move_delay = (int)list;
                {
                    int t = f->skip_cancel_rules;
                    f->next_move_delay = to;
                }
                {
                    int t = f->skip_cancel_rules;
                    f->next_move_delay = to;
                }
                {
                    int t = f->skip_cancel_rules;
                    f->next_move_delay = to;
                }
            }
            if (code == GROUP_SHARED)
                check = 0;
            else
                check = 1;
            got = fighter_check_cancel_group(f, list, num, from, (float)rule->start, to, check);
            if (got && check == 0) {
                f->move_bank = move_id_get_bank(f->move_id);
                goto end;
            }
            f->move_bank = old;
            continue;
        }
        default:
            break;
        }
        if (0)
            f->skip_cancel_rules = f->next_move_delay; /* SHC regalloc barrier */
        if (frame < rule->from)
            continue;
        if (frame > rule->to)
            continue;
        switch (code) {
        case SC_STICK_NO_INPUT:
            goto start;
        case SC_STICK_ANY:
            break;
        case SC_STICK_FRESH_PRESS:
            if (f->buttons_pressed.i_7890 & (SC_PAD_DIRECTIONS | SC_BTN_ALL))
                goto start;
            continue;
        case SC_STICK_NOT_NEUTRAL:
            if (0)
                ; /* SHC regalloc barrier */
            if (stick)
                break;
            if (0)
                ; /* SHC regalloc barrier */
            continue;
        case SC_STICK_NEUTRAL:
            if (stick == 0)
                break;
            if (0)
                ; /* SHC regalloc barrier */
            continue;
        case SC_STICK_DOWN:
            if (held & SC_PAD_DOWN)
                break;
            continue;
        case SC_STICK_UP:
            if (held & SC_PAD_UP)
                break;
            continue;
        case SC_STICK_NOT_DOWN:
            if ((held & SC_PAD_DOWN) == 0)
                break;
            continue;
        case SC_STICK_NOT_UP:
            if ((held & SC_PAD_UP) == 0)
                break;
            continue;
        case SC_STICK_VERTICAL_A:
            if (code == f->vertical_stick_a)
                break;
            continue;
        case SC_STICK_VERTICAL_B:
            if (0)
                ; /* SHC regalloc barrier */
            if (code == f->vertical_stick_b)
                break;
            continue;
        case SC_STICK_VERTICAL_BUTTON_A:
            if (held & f->vertical_button_a)
                break;
            continue;
        case SC_STICK_VERTICAL_BUTTON_B:
            if (held & f->vertical_button_b)
                break;
            continue;
        default:
            if (code <= LAST_STICK_HELD) {
                if (0)
                    ; /* SHC regalloc barrier */
                if (code == stick)
                    break;
                continue;
            } else if (code <= LAST_STICK_PUSHED) {
                if (code != stick + STICK_PUSHED_FIRST)
                    continue;
                if (f->dir_time[stick] >= FRESH_FRAMES)
                    continue;
            } else {
                if (0)
                    ; /* SHC regalloc barrier */
                if (code != stick_long)
                    continue;
                if (frame != rule->to)
                    continue;
                if (f->dir_time[stick] < rule->to - rule->from)
                    continue;
            }
            break;
        }
        switch (need) {
        case SC_NEED_ANY:
            break;
        case SC_NEED_NONE_HELD:
            if (held_attacks)
                continue;
            break;
        case SC_NEED_NONE_PRESSED:
            if (0)
                g_attack_guard_point_enabled = 0; /* SHC regalloc barrier */
            if (pressed_attacks)
                continue;
            break;
        case SC_NEED_SOME_HELD:
            if (held_attacks == 0)
                continue;
            break;
        case SC_NEED_SOME_PRESSED:
            if (pressed_attacks == 0)
                continue;
            break;
        case SC_NEED_HELD_8000:
            if ((held_attacks & BUTTONS_BIT_15) == 0)
                continue;
            break;
        case SC_NEED_PRESSED_8000:
            if (0)
                ; /* SHC regalloc barrier */
            if ((pressed_attacks & BUTTONS_BIT_15) == 0)
                continue;
            break;
        case SC_NEED_GUARD_HELD:
            if ((held_attacks & 1) == 0)
                continue;
            break;
        default:
            if (0) {
                register int d = f->skip_cancel_rules;
                f->next_move_delay = d;
                f->next_move_delay = stick_long;
                rule = (Rule *)f->cancel_rules;
            } /* SHC regalloc barrier */
            need_bits = need;
            need_bits &= NEED_PRESSED_BITS;
            if (need_bits && pressed_attacks != need_bits)
                continue;
            held_mask = NEED_HELD_BITS;
            need_bits = need;
            need_bits &= held_mask;
            if (need_bits && held_attacks != need_bits)
                continue;
            need_bits = need;
            need_bits &= NEED_FORBIDDEN_BITS;
            if (need_bits) {
                if (need_bits & held_forbidden)
                    continue;
            }
            break;
        }
        if (0)
            ; /* SHC regalloc barrier */
    /* The input fits: test the extra condition, then start the move now or queue it. */
    start:
        f->order_count = 0;
        f->unk_7A70 = 0;
        if (rule->test.s && script_test_conditions(f, rule->arg, rule->test.u) == 0)
            continue;
        start = (float)rule->start;
        move = rule->move;
        if (move == MOVE_NONE)
            return;
        if (0)
            ; /* SHC regalloc barrier */
        charge_set_hold_buttons(f, rule);
        if (f->unk_7A70) {
            f->queued_move = move;
            return;
        }
        if (move_delay == 0) {
            if (start <= f->frame) {
                motion_orders_run_cancel(f);
                if (fighter_start_move(f, move))
                    continue;
                return;
            }
            f->next_move_frame = start;
            f->next_move = move;
            motion_orders_run_cancel(f);
            return;
        }
        if (move & SC_MOVE_IS_OP)
            continue;
        if (move_is_attack(f, f->next_move) && (f->move_flags & MOVE_FLAG_31) == 0 &&
            move_is_attack(f, move) == 0)
            continue;
        f->next_move = move;
        break;
    }
end:;
}

/* Goes through one group of cancel rules and takes the first whose stick, button and script conditions hold. The move
 * is then started at once or kept for later, depending on the delay of the current move and on "start". With "check"
 * set, the move is only remembered as the alternate one. "from" and "to" limit the frames in which the group counts.
 * Returns 1 when a rule was taken. */
int fighter_check_cancel_group(Fighter *f, Rule *rule, int count, int from, float start, int to,
                               int check)
{
    unsigned int stick_now = f->stick.i_7898;
    int stick = stick_now;
    int stick_long = stick_now + STICK_HELD_LONG;
    int held_attacks = f->attack_held;
    int pressed_attacks = f->attack_pressed;
    int held_forbidden = held_attacks << HELD_TO_FORBIDDEN_SHIFT;
    int held = f->buttons_held.i_7888;
    int frame = (int)f->frame;
    int move_delay = f->next_move_delay;
    int held_mask;
    int unused_mask;
    int code;
    int need;
    int need_bits;
    int move;
    int i;

    if (from || to) {
        if (frame < from || frame > to)
            return 0;
    }
    switch (f->next_move & ~NEXT_MOVE_FLAG) {
    case 2:
    case 3:
        if (held_attacks & 1) {
            held_attacks &= ~WITHOUT_GUARD;
            pressed_attacks &= ~WITHOUT_GUARD;
        }
    }
    for (i = count; i > 0; i--, rule++) {
        need = rule->buttons;
        code = rule->code;
        if (code == GROUP_ALWAYS)
            goto start;
        /* The stick: positions 0 to 9, a tap (10 to 19), a position held for some frames (20 and up), or one of the
         * special codes. */
        switch (code) {
        case SC_STICK_NO_INPUT:
            goto start;
        case SC_STICK_ANY:
            break;
        case SC_STICK_FRESH_PRESS:
            if (f->buttons_pressed.i_7890 & (SC_PAD_DIRECTIONS | SC_BTN_ALL))
                goto start;
            continue;
        case SC_STICK_NOT_NEUTRAL:
            if (0)
                ; /* SHC regalloc barrier */
            if (stick)
                break;
            continue;
        case SC_STICK_NEUTRAL:
            if (stick == 0)
                break;
            continue;
        case SC_STICK_DOWN:
            if (held & SC_PAD_DOWN)
                break;
            continue;
        case SC_STICK_UP:
            if (held & SC_PAD_UP)
                break;
            continue;
        case SC_STICK_NOT_DOWN:
            if ((held & SC_PAD_DOWN) == 0)
                break;
            continue;
        case SC_STICK_NOT_UP:
            if ((held & SC_PAD_UP) == 0)
                break;
            continue;
        case SC_STICK_VERTICAL_A:
            if (code == f->vertical_stick_a)
                break;
            continue;
        case SC_STICK_VERTICAL_B:
            if (0)
                ; /* SHC regalloc barrier */
            if (code == f->vertical_stick_b)
                break;
            continue;
        case SC_STICK_VERTICAL_BUTTON_A:
            if (held & f->vertical_button_a)
                break;
            continue;
        case SC_STICK_VERTICAL_BUTTON_B:
            if (held & f->vertical_button_b)
                break;
            continue;
        default:
            if (code <= LAST_STICK_HELD) {
                if (code == stick)
                    break;
                continue;
            } else if (code <= LAST_STICK_PUSHED) {
                if (code != stick + STICK_PUSHED_FIRST)
                    continue;
                if (f->dir_time[stick] >= FRESH_FRAMES)
                    continue;
            } else {
                if (0)
                    ; /* SHC regalloc barrier */
                if (code != stick_long)
                    continue;
                if (frame != rule->to)
                    continue;
                if (f->dir_time[stick] < rule->to - rule->from)
                    continue;
            }
            break;
        }
        /* The buttons: a special code, or bits to press (0xF0), to hold (0x0F) and to leave alone (0xF00). */
        switch (need) {
        case SC_NEED_ANY:
            break;
        case SC_NEED_NONE_HELD:
            if (held_attacks)
                continue;
            break;
        case SC_NEED_NONE_PRESSED:
            if (pressed_attacks)
                continue;
            break;
        case SC_NEED_SOME_HELD:
            if (held_attacks == 0)
                continue;
            break;
        case SC_NEED_SOME_PRESSED:
            if (pressed_attacks == 0)
                continue;
            break;
        case SC_NEED_HELD_8000:
            if ((held_attacks & BUTTONS_BIT_15) == 0)
                continue;
            break;
        case SC_NEED_PRESSED_8000:
            if (0)
                ; /* SHC regalloc barrier */
            if ((pressed_attacks & BUTTONS_BIT_15) == 0)
                continue;
            break;
        case SC_NEED_GUARD_HELD:
            if (0)
                ; /* SHC regalloc barrier */
            if ((held_attacks & 1) == 0)
                continue;
            break;
        default:
            if (0) {
                register int d = f->skip_cancel_rules;
                f->next_move_delay = d;
                f->skip_cancel_rules = stick;
                f->skip_cancel_rules = stick;
                f->skip_cancel_rules = stick;
            } /* SHC regalloc barrier */
            need_bits = need;
            need_bits &= NEED_PRESSED_BITS;
            if (need_bits && pressed_attacks != need_bits)
                continue;
            held_mask = NEED_HELD_BITS;
            need_bits = need;
            need_bits &= held_mask;
            if (need_bits && held_attacks != need_bits)
                continue;
            need_bits = need;
            need_bits &= NEED_FORBIDDEN_BITS;
            if (need_bits) {
                if (need_bits & held_forbidden)
                    continue;
            }
            break;
        }
    /* The input fits: test the script condition, then start or store the move. */
    start:
        f->order_count = 0;
        f->unk_7A70 = 0;
        if (rule->test.s && script_test_conditions(f, rule->arg, rule->test.u) == 0)
            continue;
        if (check == 0) {
            move = rule->move;
            if (move == MOVE_NONE)
                goto done;
            charge_set_hold_buttons(f, rule);
            if (f->unk_7A70) {
                f->queued_move = move;
                goto done;
            }
            if (0)
                ; /* SHC regalloc barrier */
            if (move_delay == 0) {
                if (start <= f->frame) {
                    motion_orders_run_cancel(f);
                    if (fighter_start_move(f, move))
                        continue;
                    goto done;
                }
                f->next_move_frame = start;
                f->next_move = move;
                motion_orders_run_cancel(f);
                goto done;
            }
            if (0)
                ; /* SHC regalloc barrier */
            if (move & SC_MOVE_IS_OP)
                continue;
            if (move_is_attack(f, f->next_move) && (f->move_flags & MOVE_FLAG_31) == 0 &&
                move_is_attack(f, move) == 0)
                continue;
            f->next_move = move;
            goto done;
        }
        f->alternate_next_move = rule->move;
        goto done;
    }
    return 0;
done:
    return 1;
}
