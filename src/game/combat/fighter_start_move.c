/* @unit 8c0166e0-8c018420 @fill NOP -round=zero -speed */
#include "game/battle.h"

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
    union { signed char s; unsigned char u; } test;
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

/* The head of a move: its flags, the pose it plays and how the player turns while it runs. */
typedef struct {
    union { int bits; struct { unsigned short unk_0000; unsigned short next; } w; } flags;
    int unk_0004;
    unsigned short pose;
    char pad_000A[0x8];
    unsigned char weight;
    char pad_0013[0x5];
    signed char start;
    signed char turn;
    unsigned short sound;
} MoveHead;

extern void charge_set_hold_buttons(Fighter *f, Rule *r);
int fighter_start_move(Fighter *f, int move);
int fighter_check_cancel_group(Fighter *f, Rule *r, int count, int from, float start, int to, int check);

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
static void clear_step(StepPower *st)
{
    st->power = 0;
}

#pragma inline(clear_steps)
static void clear_steps(StepPower *st)
{
    st[0].power = st[1].power = st[2].power = st[3].power = st[4].power = 0;
}

#pragma inline(fill_steps)
static void fill_steps(StepPower *st, unsigned int v)
{
    st[0].power = st[1].power = st[2].power = st[3].power = st[4].power = v;
}

#pragma inline(clear_hits)
static void clear_hits(Fighter *f)
{
    f->eight_way_run_state = 0;
    f->eight_way_run_time = 0;
}

int fighter_start_move(Fighter *f, int arg)
{
    int move = arg;
    Fighter *g = f->opponent;
    int no; int pack; int flags;
    int id; int last;
    float t;
    Vec4 v;
    float s; float c;
    int hits; int n; int k;
    float x; float z;
    StepPower *st;
    float power; float angle; float turn; float a; float b; float sum;

    if (f->active == 0)
        return 0;
    if (move == -1)
        move = 0;
    for (;;) { break; }
    if (g_match_rule != 8)
        f->motion_rate = 1.0f;
    f->flags_to_set = 0;
    f->flags_to_keep = -1;
    f->move_variation = 0;
    motion_orders_run_entry(f);
    f->skip_cancel_rules = 0;
    if ((move & 0x8000) == 0) {
        move += f->move_variation;
        fighter_apply_move_turn(f);
        clear_hits(f);
        if (f->last_move_id != move)
            f->unk_7A98 = 0;
        f->last_move_id = f->move_id = move;
        if (f->unk_7A98 == 0) {
            if (f->is_running == 0) f->frames_played = f->frame = f->start_frame;
            else { t = njFraction(f->frame); f->frames_played = f->frame = f->start_frame + t; }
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
        if (f->throw_role != -1) {
            no = ((MoveHead *)f->move_header)->pose;
            id = f->motion_pack_id = motion_id_get_pack(no);
            no = motion_id_get_number(no);
            pack = f->motion_packs[id];
            f->motion_pack = pack;
            last = motion_get_pack_count(pack) - 1;
            no = no > 0 ? no : 0;
            no = no < last ? no : last;
            f->motion_id = no;
            f->contact_blend_motion = no + 1 < last ? no + 1 : last;
            if (f->throw_role == 1)
                f->turn_pending = 1;
        } else {
            no = ((MoveHead *)f->move_header)->pose;
            id = f->motion_pack_id = motion_id_get_pack(no);
            no = motion_id_get_number(no);
            pack = g->motion_packs[id];
            f->motion_pack = pack;
            f->motion_id = no;
            f->damage = g->attack_damage * g->attack_scale * f->defense_scale;
            if (g_match_rule == 8 && mission_filter_hit(f)) {
                f->damage = 0.0f;
                g->attack_damage = 0.0f;
            }
            f->down_power = (float)((unsigned char *)g->attack)[10];
        }
        if (f->continue_motion == 0) {
            fighter_sync_position_from_pose(f);
            f->move_velocity_z = 0.0f;
            f->move_velocity_y = 0.0f;
            f->move_velocity_x = 0.0f;
        } else if (f->pose_updates > 0.0f) {
            float end = f->last_frame;

            t = end < (float)motion_get_frame_count(pack, no) - 1.0f ? end : (float)motion_get_frame_count(pack, no) - 1.0f;
            t = t > 0.0f ? t : 0.0f;
            if (0) { f->hold_distance_step = v.x; f->hold_distance_step = v.x; } /* SHC regalloc barrier */
            motion_get_hip_offset(pack, no, &v, f, t);
            angle = -f->angle;
            fsca(angle * 65536.0f, &s, &c);
            {
                x = f->pos.x + v.x * c - v.z * s;
                z = f->pos.z + v.x * s + v.z * c;
                f->pos.x -= x - f->last_root_matrix->x;
                f->pos.z -= z - f->last_root_matrix->z;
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
        f->motion_flags = motion_get_flags(pack, no);
        if (0) { f->skip_cancel_rules = no; f->skip_cancel_rules = no; } /* SHC regalloc barrier */
        f->motion_base_turn = motion_get_base_turn(pack, no);
        if (f->motion_base_turn == 0.5f)
            f->motion_base_turn = -0.5f;
        if (f->motion_flags & 4)
            f->unk_7AF0 = 1;
        else
            f->unk_7AF0 = 0;
        f->throw_role = 0;
        if (f->throw_data && (f->motion_flags & 1)) {
            float s; float c;

            f->throw_role = 1;
            fighter_ringout_clear_state(f);
            motion_get_hip_offset(pack, no, &v, f, 0.0f);
            angle = f->angle;
            angle = math_wrap_half_turn(angle - f->motion_base_turn);
            fsca(angle * 65536.0f, &s, &c);
            x = v.x * c - v.z * s;
            z = -(v.x * s) - v.z * c;
            if (f->motion_base_turn == 0.0f || f->motion_base_turn == -0.5f) {
                f->angle = math_wrap_half_turn(f->angle);
                g->angle = math_wrap_half_turn(f->angle - f->motion_base_turn);
            } else {
                f->angle = math_wrap_half_turn(g->angle - f->motion_base_turn);
                x = -x;
                z = -z;
            }
            g->turn_pending = 0;
            g->last_pos.x = f->pos.x + x;
            g->last_pos.z = f->pos.z + z;
            g->last_pos.w = math_fixed12_to_float(0x200);
            f->pos.x += x;
            f->pos.z += z;
            g->throw_role = -1;
            fighter_ringout_clear_state(g);
            fighter_start_move(g, ((MoveHead *)f->throw_data)->flags.w.next);
        } else if (f->motion_flags & 2) {
            f->throw_role = -1;
        }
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
            f->attack_sound_variant = 3;
        weapon_set_visible_parts(f, -1);
        f->hidden = 0;
        pose_clear_limb_goals(f);
        fighter_reset_move_queue(f);
        f->hold_next_move = 0;
        n = ((MoveHead *)f->move_header)->turn;
        if (n == 1)
            f->move_turn = 1.0f;
        else
            f->move_turn = math_wrap_half_turn(math_fixed12_to_float(((MoveHead *)f->move_header)->turn << 4));
        fighter_set_homing_params(f, ((MoveHead *)f->move_header)->sound);
        if (0) { register int d = f->skip_cancel_rules; f->next_move_delay = d; } /* SHC regalloc barrier */
        n = ((MoveHead *)f->move_header)->start;
        if (n < 0)
            n += f->tick_count;
        f->early_end_frame = n;
        flags = ((MoveHead *)f->move_header)->flags.bits;
        flags |= f->flags_to_set;
        flags &= f->flags_to_keep;
        f->move_flags = flags;
        if (flags & 1) {
            f->crouching = 1;
            if (f->follow_header == -1)
                f->follow_header = 1;
        } else {
            f->crouching = 0;
            if (f->follow_header == -1)
                f->follow_header = 0;
        }
        f->lying = (flags & 4) != 0;
        if (flags & 2)
            fighter_set_airborne(f, 1);
        else
            fighter_clear_airborne(f);
        f->unk_7C70 = (flags & 0x40000) != 0;
        f->unk_7C74 = (flags & 8) != 0;
        if (flags & 0x10)
            f->look_mode = 1;
        else if (f->motion_flags & 8)
            f->look_mode = -1;
        else
            f->look_mode = 0;
        if (flags & 0x40) {
            if (f->move_bank == 1)
                f->guard = -1;
            else
                f->guard = 1;
        } else {
            f->guard = 0;
        }
        if (flags & 0x80) {
            if (f->unk_7A98 == 0) {
                a = -0.125f;
                b = a;
                if (f->continue_motion)
                    pose_overlay_start_fade(f, b);
                else
                    pose_overlay_start_fade(f, a);
            }
        } else {
            if (0) { register int d = f->skip_cancel_rules; f->next_move_delay = d; } /* SHC regalloc barrier */
            pose_overlay_clear(f);
        }
        f->guard_impact_on = (flags & 0x200000) != 0;
        f->is_running = (flags & 0x400000) != 0;
        if (f->is_running && f->back_turned && f->style == 5) {
            switch (f->stick.i_7898) {
            case 3:
            case 6:
            case 9:
                f->is_backdashing = 1;
                break;
            default:
                f->is_backdashing = 0;
                break;
            }
        } else {
            f->is_backdashing = (flags & 0x800000) != 0;
        }
        f->lying_side = 0;
        if (flags & 0x400)
            f->lying_side = 1;
        if (flags & 0x800)
            f->lying_side = -1;
        f->air_flags = flags & 0x100200;
        f->unk_7CA0 = (flags & 0x1000000) != 0;
        if (f->unk_7CA4 = (flags & 0x2000) != 0) {
            f->unk_7CA8 = 0;
            if (flags & 0x8000000)
                f->unk_7CA4 = -1;
        } else {
            if (f->unk_7CA8 = (flags & 0x8000000) != 0)
                fighter_reset_combo_count(f);
        }
        f->unk_7EBC = (flags & 0x4000000) != 0;
        f->move_stance_rule = 0;
        if ((f->reaction = move_get_reaction_type(f, move)) == 0)
        {
            f->air_combo_count = 0;
            f->combo_count = 0;
        } else {
            f->script_counter = 0;
        }
        if (flags & 0x10000)
            f->tumble_matrix = (int)&f->mtx_394;
        else
            f->tumble_matrix = 0;
        if (flags & 0x4000) {
            f->hold_distance_on = 1;
            if (f->continue_motion == 0) {
                Mtx *ma = f->last_root_matrix;
                Mtx *mb = g->last_root_matrix;

                x = ma->x - mb->x;
                z = ma->z - mb->z;
                f->hold_distance = sqrt(x * x + z * z);
                f->hold_distance_step = 0.0f;
            }
        } else {
            f->hold_distance_on = 0;
        }
        if (flags & 0x8000)
            f->track_scale = 0.0f;
        else
            f->track_scale = 1.0f;
        if (flags & 0x80000)
            f->trackability = 0.0f;
        else
            f->trackability = 1.0f;
        f->track_bonus = 0.0f;
        f->can_fall_off_ring = ((flags & 0x20000) != 0) | (f->ringout_state == 1);
        if (g_system_demo_kind == -1)
            f->can_fall_off_ring = 0;
        fighter_ringout_update_recovery_ramp(f);
        if (f->unk_7C9C = flags & 0x20)
            f->camera_follow_rate = 0.6875f;
        else
            f->camera_follow_rate = 0.1875f;
        f->unk_7C98 = (flags & 0x2000000) != 0;
        if ((flags & 0x40000000) || f->move_bank == 1 || g_attack_guard_point_enabled == 0)
            goto off;
        if (move >= 114) {
        off:
            f->guard_point = 0;
        } else {
            f->guard_point = 1;
        }
        if (f->charge_state < 6)
            charge_reset(f);
        switch (f->reaction) {
        case 3:
        case 4:
        case 2:
            fighter_reset_run_buildup(f);
            st = &((StepPower *)f->step)[f->knockback_index];
            power = (float)st->power * f->knockback_scale / 1000.0f;
            if (0) { f->hold_distance_step = sum; } /* SHC regalloc barrier */
            turn = math_fixed12_to_float(st->turn);
            angle = math_fixed12_to_float(st->angle);
            a = (float)((MoveHead *)f->profile)->weight;
            b = (float)((MoveHead *)g->profile)->weight;
            {
                float half = b * 0.5f;
                a -= half;
                b += half;
            }
            sum = a + b;
            math_polar_to_vector(&f->velocity_x, power * b / sum, angle, turn);
            if (0) f->skip_cancel_rules = k; /* SHC regalloc barrier */
            if (0) { f->hold_distance_step = turn; }
            if (0) { f->hold_distance_step = angle; f->hold_distance_step = sum; f->hold_distance_step = power; }
            if (g->airborne)
                power *= 0.125f;
            math_polar_to_vector(&g->velocity_x, power * a / sum, angle + 0.5f, turn);
            g->velocity_y = 0.0f;
            f->expression = 5;

            goto stand;
        case 1:
            fighter_reset_run_buildup(f);
            st = &((StepPower *)f->step)[f->knockback_index];
            if (f->reaction_move != -1) {
                power = (float)st->power * f->knockback_scale / 1000.0f;
                turn = math_fixed12_to_float(st->turn);
                angle = math_fixed12_to_float(st->angle);
                if (power > 0.0f) {
                    math_polar_to_vector(&f->velocity_x, power, angle, turn);
                    f->velocity_y = 0.0f;
                }
            }
            pose_pin_limbs_to_current(f);
            f->expression = 8;
            goto stand;
        case 0:
            f->counter_kind = -1;
            if (f->expression != 9) {
                if (f->life > 50.0f)
                    f->expression = 0;
                else
                    f->expression = 1;
            }
        stand:
            if (f->ringout_phase == 0)
                f->pos.y = 0.0f;
            f->velocity_y = 0.0f;
            break;
        case -1:
            fighter_reset_run_buildup(f);
            if (f->unk_7A98 == 0) {
                st = &((StepPower *)f->step)[f->knockback_index];
                if (f->reaction_move != -1 && st->power > 0) {
                    turn = math_fixed12_to_float(st->turn);
                    angle = math_fixed12_to_float(st->angle);
                    {
                    float p;
                    int j; float *q;
                    p = (float)st->power * f->knockback_scale / 1000.0f;
                    a = turn > 0.0f ? turn : 0.0f;
                    j = f->air_combo_count;
                    if (j > 9)
                        j = 9;
                    if (0) { f->skip_cancel_rules = 9; f->skip_cancel_rules = 9; f->skip_cancel_rules = 9; } /* SHC regalloc barrier */
                    k = j;
                    turn += g_air_combo_angle_table[k];
                    if (!(turn > a))
                        a = turn;
                    p *= g_air_combo_power_table[k]; math_polar_to_vector(&f->velocity_x, p, angle, a);
                    }
                }
                pose_pin_limbs_to_current(f);
                if ((f->air_flags & 0x100000) == 0)
                    f->pos.y = f->last_root_matrix->y;
                else
                    f->velocity_y = 0.0f;
                f->gravity = 0.0f;
            }
            fighter_set_airborne(f, -1);
            f->expression = 8;
            break;
        case 5:
            fighter_reset_run_buildup(f);
            f->expression = 2;
            break;
        case 6:
            f->expression = 0;
            break;
        case 7:
            f->expression = 8;
            break;
        }
        if (f->reaction_move != -1) {
            if (0) ; /* SHC regalloc barrier */
            k = 0; st = (StepPower *)&g->next_step[k];
            st[0].power = st[1].power = st[2].power = st[3].power = st[4].power = 0;
            effect_kill_for_fighter(f);
        }
        fighter_update_attack_phase(f);
        if (f->attack)
            g->counter_flags = 0;
        noop_stub_move_started(f);
        if (f->reaction == -1)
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

int fighter_force_move(Fighter *f, int n)
{
    int r;

    fighter_reset_move_queue(f);
    r = fighter_start_move(f, n);
    pose_clear_limb_goals(f);
    return r;
}

void fighter_check_cancel_rules(Fighter *f)
{
    Rule *r = (Rule *)f->cancel_rules;
    unsigned int key = f->stick.i_7898;
    int stick = key;
    int stick20 = key + 20;
    int pressed = f->attack_held;
    int released = f->attack_pressed;
    int high = pressed << 8;
    int held = f->buttons_held.i_7888;
    int frame = (int)f->frame;
    int busy;
    int count;
    int code; int w; int n; int a; int b;
    int move;
    float start;
    int m1;

    f->queued_move = 0;
    switch (f->next_move & ~0x800) {
    case 2:
    case 3:
        if (pressed & 1) {
            pressed &= ~0xEE;
            released &= ~0xEE;
        }
        break;
    }
    busy = f->next_move_delay;
    if (busy == 0 && f->hold_next_move == 0 && f->next_move != -1)
        return;
    if (f->skip_cancel_rules)
        return;
    fighter_update_relative_side_flags(f);
    for (count = ((unsigned short *)f->move_header)[10]; count > 0; count--, r++) {
        w = r->buttons;
        code = r->code;
        switch (code) {
        case 38:
            goto start;
        case 42:
            if (f->form != 2)
                continue;
            if (0) f->skip_cancel_rules = 39; /* SHC regalloc barrier */
            goto both;
        case 43:
            if (f->form != 1)
                continue;
        both:
            code = 39;
        case 39:
        got:
        case 41:
        {
            int id = r->buttons;
            int from = r->from;
            int to = r->to;
            int side = (id & 0x80) ? 1 : 0;
            int old;
            Rule *list;
            int num;
            int check;
            int got;

            id &= 0x7F;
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
                { int t = f->skip_cancel_rules; f->next_move_delay = to; }
                { int t = f->skip_cancel_rules; f->next_move_delay = to; }
                { int t = f->skip_cancel_rules; f->next_move_delay = to; }
            }
            if (code == 39)
                check = 0;
            else
                check = 1;
            got = fighter_check_cancel_group(f, list, num, from, (float)r->start, to, check);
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
        if (0) f->skip_cancel_rules = f->next_move_delay; /* SHC regalloc barrier */
        if (frame < r->from)
            continue;
        if (frame > r->to)
            continue;
        switch (code) {
        case 10:
            goto start;
        case 5:
            break;
        case 20:
            if (f->buttons_pressed.i_7890 & 0x3FC0)
                goto start;
            continue;
        case 15:
            if (0) ; /* SHC regalloc barrier */
            if (stick)
                break;
            if (0) ; /* SHC regalloc barrier */
            continue;
        case 0:
            if (stick == 0)
                break;
            if (0) ; /* SHC regalloc barrier */
            continue;
        case 31:
            if (held & 0x1000)
                break;
            continue;
        case 30:
            if (held & 0x2000)
                break;
            continue;
        case 32:
            if ((held & 0x1000) == 0)
                break;
            continue;
        case 33:
            if ((held & 0x2000) == 0)
                break;
            continue;
        case 34:
            if (code == f->vertical_stick_a)
                break;
            continue;
        case 35:
            if (0) ; /* SHC regalloc barrier */
            if (code == f->vertical_stick_b)
                break;
            continue;
        case 36:
            if (held & f->vertical_button_a)
                break;
            continue;
        case 37:
            if (held & f->vertical_button_b)
                break;
            continue;
        default:
            if (code <= 9) {
                if (0) ; /* SHC regalloc barrier */
                if (code == stick)
                    break;
                continue;
            } else if (code <= 19) {
                if (code != stick + 10)
                    continue;
                if (f->dir_time[stick] >= 3)
                    continue;
            } else {
                if (0) ; /* SHC regalloc barrier */
                if (code != stick20)
                    continue;
                if (frame != r->to)
                    continue;
                if (f->dir_time[stick] < r->to - r->from)
                    continue;
            }
            break;
        }
        switch (w) {
        case 0x1000:
            break;
        case 0x1001:
            if (pressed)
                continue;
            break;
        case 0x1002:
            if (0) g_attack_guard_point_enabled = 0; /* SHC regalloc barrier */
            if (released)
                continue;
            break;
        case 0x1003:
            if (pressed == 0)
                continue;
            break;
        case 0x1004:
            if (released == 0)
                continue;
            break;
        case 0x1005:
            if ((pressed & 0x8000) == 0)
                continue;
            break;
        case 0x1006:
            if (0) ; /* SHC regalloc barrier */
            if ((released & 0x8000) == 0)
                continue;
            break;
        case 0x1007:
            if ((pressed & 1) == 0)
                continue;
            break;
        default:
            if (0) { register int d = f->skip_cancel_rules; f->next_move_delay = d; f->next_move_delay = stick20; r = (Rule *)f->cancel_rules; } /* SHC regalloc barrier */
            n = w;
            n &= 0xF0;
            if (n && released != n)
                continue;
            m1 = 0xF;
            n = w;
            n &= m1;
            if (n && pressed != n)
                continue;
            n = w;
            n &= 0xF00;
            if (n) {
                if (n & high)
                    continue;
            }
            break;
        }
    if (0) ; /* SHC regalloc barrier */
    start:
        f->order_count = 0;
        f->unk_7A70 = 0;
        if (r->test.s && script_test_conditions(f, r->arg, r->test.u) == 0)
            continue;
        start = (float)r->start;
        move = r->move;
        if (move == 0x80A1)
            return;
        if (0) ; /* SHC regalloc barrier */
        charge_set_hold_buttons(f, r);
        if (f->unk_7A70) {
            f->queued_move = move;
            return;
        }
        if (busy == 0) {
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
        if (move & 0x8000)
            continue;
        if (move_is_attack(f, f->next_move) && (f->move_flags & 0x80000000) == 0 && move_is_attack(f, move) == 0)
            continue;
        f->next_move = move;
        break;
    }
end: ;
}

int fighter_check_cancel_group(Fighter *f, Rule *r, int count, int from, float start, int to, int check)
{
    unsigned int key = f->stick.i_7898;
    int stick = key;
    int stick20 = key + 20;
    int pressed = f->attack_held;
    int released = f->attack_pressed;
    int high = pressed << 8;
    int held = f->buttons_held.i_7888;
    int frame = (int)f->frame;
    int busy = f->next_move_delay;
    int m1; int m2;
    int code; int w; int n;
    int move;
    int i;

    if (from || to) {
        if (frame < from || frame > to)
            return 0;
    }
    switch (f->next_move & ~0x800) {
    case 2:
    case 3:
        if (pressed & 1) {
            pressed &= ~0xEE;
            released &= ~0xEE;
        }
    }
    for (i = count; i > 0; i--, r++) {
        w = r->buttons;
        code = r->code;
        if (code == 38)
            goto start;
        switch (code) {
        case 10:
            goto start;
        case 5:
            break;
        case 20:
            if (f->buttons_pressed.i_7890 & 0x3FC0)
                goto start;
            continue;
        case 15:
            if (0) ; /* SHC regalloc barrier */
            if (stick)
                break;
            continue;
        case 0:
            if (stick == 0)
                break;
            continue;
        case 31:
            if (held & 0x1000)
                break;
            continue;
        case 30:
            if (held & 0x2000)
                break;
            continue;
        case 32:
            if ((held & 0x1000) == 0)
                break;
            continue;
        case 33:
            if ((held & 0x2000) == 0)
                break;
            continue;
        case 34:
            if (code == f->vertical_stick_a)
                break;
            continue;
        case 35:
            if (0) ; /* SHC regalloc barrier */
            if (code == f->vertical_stick_b)
                break;
            continue;
        case 36:
            if (held & f->vertical_button_a)
                break;
            continue;
        case 37:
            if (held & f->vertical_button_b)
                break;
            continue;
        default:
            if (code <= 9) {
                if (code == stick)
                    break;
                continue;
            } else if (code <= 19) {
                if (code != stick + 10)
                    continue;
                if (f->dir_time[stick] >= 3)
                    continue;
            } else {
                if (0) ; /* SHC regalloc barrier */
                if (code != stick20)
                    continue;
                if (frame != r->to)
                    continue;
                if (f->dir_time[stick] < r->to - r->from)
                    continue;
            }
            break;
        }
        switch (w) {
        case 0x1000:
            break;
        case 0x1001:
            if (pressed)
                continue;
            break;
        case 0x1002:
            if (released)
                continue;
            break;
        case 0x1003:
            if (pressed == 0)
                continue;
            break;
        case 0x1004:
            if (released == 0)
                continue;
            break;
        case 0x1005:
            if ((pressed & 0x8000) == 0)
                continue;
            break;
        case 0x1006:
            if (0) ; /* SHC regalloc barrier */
            if ((released & 0x8000) == 0)
                continue;
            break;
        case 0x1007:
            if (0) ; /* SHC regalloc barrier */
            if ((pressed & 1) == 0)
                continue;
            break;
        default:
            if (0) { register int d = f->skip_cancel_rules; f->next_move_delay = d; f->skip_cancel_rules = stick; f->skip_cancel_rules = stick; f->skip_cancel_rules = stick; } /* SHC regalloc barrier */
            n = w;
            n &= 0xF0;
            if (n && released != n)
                continue;
            m1 = 0xF;
            n = w;
            n &= m1;
            if (n && pressed != n)
                continue;
            n = w;
            n &= 0xF00;
            if (n) {
                if (n & high)
                    continue;
            }
            break;
        }
    start:
        f->order_count = 0;
        f->unk_7A70 = 0;
        if (r->test.s && script_test_conditions(f, r->arg, r->test.u) == 0)
            continue;
        if (check == 0) {
            move = r->move;
            if (move == 0x80A1)
                goto done;
            charge_set_hold_buttons(f, r);
            if (f->unk_7A70) {
                f->queued_move = move;
                goto done;
            }
            if (0) ; /* SHC regalloc barrier */
            if (busy == 0) {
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
            if (0) ; /* SHC regalloc barrier */
            if (move & 0x8000)
                continue;
            if (move_is_attack(f, f->next_move) && (f->move_flags & 0x80000000) == 0 && move_is_attack(f, move) == 0)
                continue;
            f->next_move = move;
            goto done;
        }
        f->alternate_next_move = r->move;
        goto done;
    }
    return 0;
done:
    return 1;
}
