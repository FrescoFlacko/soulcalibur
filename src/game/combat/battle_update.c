/* @unit 8c0211c0-8c0227c0 -round=zero -speed */
#include "game/battle.h"

extern CamRow g_stage_start_position_table[];
extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
extern int g_system_demo_kind;
extern int g_match_scene, g_camera_state, g_screen_side_swap_enabled, g_system_active_fighters, g_system_paused;
extern int g_team_member_used[2][8];
extern unsigned char g_stage_start_row_table[];
extern void kmSetAutoSortMode(int n);
extern float fighter_get_frames_to_landing(Fighter *f);
extern float fighter_calc_voice_tone_base(Fighter *f);
extern float fighter_calc_voice_tone_tension(Fighter *f);
extern float fighter_calc_push_weight(Fighter *f);
extern float math_fixed12_to_float(int n);
extern float math_atan2_turns(float x, float z);
extern int fighter_update_attack_homing(Fighter *f);
extern int motion_advance_frame(Fighter *f);
extern int fighter_is_outside_active_frames(Fighter *f);
extern int battle_update(void);
extern int mission_is_enemy_wave_rule(void);
extern int fighter_resolve_push_out(int n);
extern int camera_get_fighter_line_side(void);
extern void fighter_reset_action_state(Fighter *f);
extern void fighter_clear_velocity(Fighter *f);
extern void fighter_integrate_position(Fighter *f);
extern void fighter_update_approach_delta();
extern void fighter_set_position(Fighter *f, float x, float y, float z, float a);
extern void fighter_ease_to_target_position(Fighter *f);
extern void fighter_update_tumble_rotation(Fighter *f);
extern void fighter_update_lying_orientation();
extern void fighter_track_opponent_position();
extern void fighter_update_opponent_angle();
extern void fighter_apply_distance_hold(Fighter *f);
extern void fighter_apply_damage(Fighter *f);
extern void fighter_reset_run_buildup(Fighter *f);
extern void fighter_update_run_buildup(Fighter *f);
extern void charge_update(Fighter *f);
extern void fighter_clear_hit_shakes(Fighter *f);
extern void input_clear_fighter(Fighter *f);
extern void input_decode_direction(Fighter *f);
extern void input_history_clear(Fighter *f, int n);
extern void input_history_record(Fighter *f);
extern void fighter_check_early_move_end(Fighter *f);
extern void fighter_update_attack_phase(Fighter *f);
extern void fighter_clear_move_stats(Fighter *f);
extern void fighter_add_round_wins(Fighter *f, int n);
extern void effect_reset_battle(void);
extern void motion_events_update(Fighter *f);
extern void fighter_update_screen_dim(Fighter *f);
extern void fighter_start_move(Fighter *f, int n);
extern void fighter_check_cancel_rules(Fighter *f);
extern void fighter_finish_move(Fighter *f);
extern void fighter_start_pending_move(Fighter *f);
extern void fighter_update_eight_way_run(Fighter *f);
extern void fighter_spawn_hit_effect(Fighter *f);
extern void game_time_set(void *p, int a, int n, int b);
extern void game_time_advance(int *p, int n);
extern void fighter_count_active();
extern void stage_light_update();
extern void stage_start_fade_in();
extern void battle_start(void);
extern void match_init(int replay);
extern void round_init(void);
extern void match_assign_sides(void);
extern void inferno_light_detect(void);
extern void stage_place_fighters(int n);
extern void match_update_clock(void);
extern void match_update_distance(void);
extern void match_update_screen_sides(void);
extern void match_resolve_body_push(void);
extern void fighter_apply_guard_impact(Fighter *f);
extern void fighter_apply_hit_reaction(Fighter *f);
extern void match_apply_hit_reactions(void);
extern void fighter_update_hip_motion(Fighter *f);
extern void fighter_update(Fighter *f);
extern void fighter_check_incoming_hit();
extern void replay_reset(void);
extern void replay_begin_frame();
extern void replay_end_frame();
extern void replay_apply_fighter(Fighter *f);
extern void replay_play_events();
extern void round_set_scene(int n);
extern int round_get_first_scene(void);
extern int round_scene_update(void);
extern void ai_set_difficulty(Fighter *f);
extern void match_apply_round_rules();
extern void fighter_init_life_and_power(Fighter *f);
extern void practice_record_update(Fighter *f);
extern void mission_init_round_time(void);
extern void mission_init_round_state(void);
extern void mission_update_slide(Fighter *f);
extern void mission_update_conditions();
extern void mission_update_side_camera();
extern void weapon_reset_form(Fighter *f);
extern void fighter_update_pose(Fighter *f);
extern void pose_overlay_clear(Fighter *f);
extern void pose_overlay_update(Fighter *f);
extern void fighter_ringout_update(Fighter *f);
extern void enbu_update_camera();
extern void stage_update();
extern void stage_update_wind();
extern void battle_exit_clear();
extern int battle_exit_update(void);
extern void cloth_push_links_along_axis(Fighter *f, float x);
extern void mission_notice_update();
extern void ai_update(Fighter *f);
extern void face_reset_all(void);
extern void hud_life_chips_setup();
extern void hud_life_chips_reset_all(void);
extern void camera_reset();

void battle_start(void)
{
    kmSetAutoSortMode(1);
    battle_exit_clear();
    camera_reset();
    fighter_count_active();
    match_init(0);
    stage_start_fade_in();
}

/* Move header: the values at 0x16 and 0x18 */
typedef struct { char pad[22]; unsigned short a, b; } Info2;
typedef struct { int pad[70]; int n; } Tape2;

int battle_update(void)
{
    GameState *gs = &g_match;
    int n;

    switch (gs->rule) {
    case 8:
        mission_notice_update();
        mission_update_conditions();
        break;
    case 12:
        if (gs->scene == 1)
            enbu_update_camera();
        break;
    }

    if (round_scene_update()) {
        g_system.active_stage_draw_flags = 0;
        return 0;
    }
    if (mission_is_enemy_wave_rule())
        mission_update_side_camera();

    if (battle_exit_update()) {
        g_system.active_stage_draw_flags = 0;
        return 0;
    }
    stage_update();
    match_update_distance();
    match_update_screen_sides();

    if (gs->paused == 0) {
        Fighter *a = &g_fighters[0];

        fighter_update_lying_orientation(a);
        fighter_update_lying_orientation(&g_fighters[1]);
        fighter_track_opponent_position(a);
        fighter_track_opponent_position(&g_fighters[1]);
        fighter_update_opponent_angle(a);
        fighter_update_opponent_angle(&g_fighters[1]);
    }
    fighter_update(&g_fighters[0]);
    fighter_update(&g_fighters[1]);

    if (g_system.paused == 0) {
        fighter_update_approach_delta(&g_fighters[0]);
        fighter_update_approach_delta(&g_fighters[1]);
    }

    match_resolve_body_push();
    stage_light_update(&gs->set[0]);
    if (gs->wind_update)
        n = (int)gs->wind_update;
    else
        n = ((Tape2 *)gs->current_stage)->n;
    stage_update_wind(n);
    switch (gs->scene) {
    case 23:
        replay_play_events();
        fighter_update_hip_motion(&g_fighters[0]);
        fighter_update_hip_motion(&g_fighters[1]);
        break;
    case 21:
    case 14:
        break;
    default:
        if (0) { fighter_update_hip_motion(&g_fighters[0]); if (0) ; } /* SHC regalloc barrier */
        fighter_check_incoming_hit(&g_fighters[0]);
        fighter_check_incoming_hit(&g_fighters[1]);

        match_apply_hit_reactions();
        if (gs->replay_recording && g_system_paused == 0) {
            replay_end_frame();
            replay_begin_frame();
        }
        match_update_clock();
        break;
    }
    if (0) fighter_update_hip_motion(&g_fighters[0]); /* SHC regalloc barrier */
    return 0;
}

void match_init(int replay)
{
    GameState *gs = &g_match;
    Fighter *f;

    gs->round_number = 1;
    gs->battle_outcome = 0;
    gs->sudden_death = 0;
    match_assign_sides();
    inferno_light_detect();
    match_apply_round_rules();
    *(Vec3 *)gs->saved_total_time = *(Vec3 *)&gs->total_time;
    hud_life_chips_setup();
    if (replay == 0)
        round_init();
    if (replay) {
        round_set_scene(0);
    } else {
        round_set_scene(round_get_first_scene());
        g_fighters[1].unk_7CC0 = 0;
        g_fighters[0].unk_7CC0 = 0;
    }
    g_fighters[1].round_wins = 0;
    g_fighters[0].round_wins = 0;
    g_camera_state = 23;
    gs->saved_scene = gs->scene;
    gs->battle_time = 0;
}

void round_init(void)
{
    GameState *gs;
    Fighter *f;
    int motion, zero;
    int i, k;

    inferno_light_detect();
    if ((gs = &g_match)->sudden_death == 1) {
        gs->sudden_death = -1;
        fighter_add_round_wins(&g_fighters[0], -1);
        fighter_add_round_wins(&g_fighters[1], -1);
    }

    round_set_scene(0);
    gs->scene_time = 0;
    gs->round_time = 0;
    zero = 0;
    switch (g_system_demo_kind) {
    case -1:
        break;
    }
    motion = zero;
    if (0) /* SHC regalloc barrier */
        motion = 2;
    switch (gs->rule) {
    default: {
        int n = gs->round_seconds;

        if (n != -1) {
            int num;

            if (gs->sudden_death)
                num = 10;
            else
                num = n;
            game_time_set(&gs->clock, 0, num, 0);
            if (num > 30)
                gs->clock -= 0x3000;
            else
                gs->clock -= 0x2000;
        } else {
            game_time_set(&gs->clock, 0, 99, 99);
        }
        break;
    }
    case 8:
        mission_init_round_time();
        mission_init_round_state();
        break;
    }

    while (0) ; /* SHC regalloc barrier */
    face_reset_all();
    if (0) { f->eight_way_run_state = zero; f->form = zero; f->reaction_move = -1; f->guard_impact_move = -1; f->round_wins = -1; } /* SHC regalloc barrier */
    g_fighters[0].defeat_kind = g_fighters[1].defeat_kind = zero;
    gs->round_result = zero;

    stage_place_fighters(gs->stage_base_index);

    i = zero;
    f = &g_fighters[0];
    do {
        float a, b;

        if (f->active == 0)
            break;
        f->gravity_limit = math_fixed12_to_float(((Info2 *)f->profile)->a) / 1000.0f;
        f->ground_friction = math_fixed12_to_float(((Info2 *)f->profile)->b);

        fighter_init_life_and_power(f);
        ai_set_difficulty(f);
        fighter_reset_run_buildup(f);
        f->pending_damage = f->damage = f->down_time = f->pending_down_time = f->down_power = f->stun_time = f->unk_7E44 = f->stun_power
            = f->contact_blend = f->contact_blend_step = f->contact_decay_time = f->last_pos.w = f->continue_motion = f->turn_pending = f->landed = f->hold_distance_on
            = f->script_counter = zero;
        f->reaction_move = -1;
        f->guard_impact_move = -1;
        f->form = zero;
        f->eight_way_run_state = zero;

        fighter_reset_action_state(f);
        a = ((unsigned char *)f->profile)[18];
        b = ((unsigned char *)f->opponent->profile)[18];
        f->mass_ratio = a * 2.0f / (a + b);
        f->voice_tone_base = fighter_calc_voice_tone_base(f);
        fighter_clear_hit_shakes(f);
        f->unk_5D48 = 1;
        if (0) f->unk_5D48 = 1; /* SHC regalloc barrier */
        weapon_reset_form(f);
        fighter_clear_move_stats(f);
        input_history_clear(f, 0);
        fighter_clear_velocity(f);
        f->root_matrix->x = f->last_root_matrix->x = f->pos.x;
        f->root_matrix->z = f->last_root_matrix->z = f->pos.z;
        if (0) { f->eight_way_run_state = zero; f->form = zero; f->form = zero; } /* SHC regalloc barrier */
        fighter_start_move(f, motion);
        pose_overlay_clear(f);
        switch (gs->rule) {
        case 7:
            g_team_member_used[-(-i)][f->opponent->round_wins] = 1;
            break;
        }
        while (0) ; /* SHC regalloc barrier */
        f++;
        i++;
        if (0) i = f->round_wins; /* SHC regalloc barrier */
    } while (i < 2);

    hud_life_chips_reset_all();

    effect_reset_battle();
    replay_reset();
}

void match_assign_sides(void)
{
    int tmp;
    register GameState *gs;

    tmp = 0; if ((gs = &g_match, 0 == g_fighters[tmp].control_type && 0 == g_fighters[1].control_type) || 12 == g_match.rule) {
        gs->is_versus = 1;
        gs->cpu_side = gs->player_side = -1;
        gs->player_fighter = 0;
        gs->cpu_fighter = 0;
        gs->pad[3] = gs->pad[2];
    } else {
        int tmp2;
        gs->is_versus = 0;
        tmp2 = 0;
        if (g_fighters[tmp2].control_type) {
            gs->cpu_side = 0;
            gs->player_side = 1;
            gs->pad[3] = gs->pad[1];
        } else {
            gs->cpu_side = 1;
            gs->player_side = 0;
            gs->pad[3] = gs->pad[0];
        }
        gs->cpu_fighter = &g_fighters[gs->cpu_side];
        gs->player_fighter = &g_fighters[gs->player_side];
    }
}

void inferno_light_detect(void)
{
    GameState *gs = &g_match;

    gs->inferno_side = -1;
    if (!(g_fighters[0].character.i_5C30 == 19 || g_fighters[1].character.i_5C30 == 19)) {
        gs->inferno_side = -1;
    } else {
        if (g_fighters[0].character.i_5C30 == 19 && g_fighters[0].active)
            gs->inferno_side = 0;
        else if (g_fighters[1].character.i_5C30 == 19 && g_fighters[1].active)
            gs->inferno_side = 1;
        gs->inferno_fighter = &g_fighters[gs->inferno_side];
        gs->inferno_level = 1.0f;
    }
}

void stage_place_fighters(int n)
{
    GameState *gs;
    Fighter *f;
    CamRow *row;
    float z;
    float dist;
    float x;
    int angle;
    float c;
    float s;

    gs = &g_match;
    gs->start_positions = row = &g_stage_start_position_table[g_stage_start_row_table[n]];
    dist = row->dist / 2000.0f;
    if (gs->rule == 5)
        dist = 1.1f * dist;
    angle = -(row->angle << 4);
    fsca(angle, &s, &c);
    x = c * dist;
    z = s * dist;
    angle -= 0x4000;
    for (f = g_fighters; f <= &g_fighters[1]; f++) {
        fighter_set_position(f, row->x / 1000.0f - x, 0.0f, row->z / 1000.0f - z, -angle / 65536.0f);
        x = -x;
        z = -z;
        angle += 0x8000;
    }
}

void match_update_clock(void)
{
    GameState *gs = &g_match;

    if (gs->paused == 0 && gs->scene == 1) {
        if (gs->round_seconds != -1)
            game_time_advance(&gs->clock, -1);
        if (gs->is_versus == 0 && gs->total_time_overflow == 0) {
            game_time_advance(&gs->total_time, 1);
            game_time_advance(&gs->stage_time, 1);
        }
    }
}

void match_update_distance(void)
{
    float dx = g_fighters[0].root_matrix->x - g_fighters[1].root_matrix->x;
    Fighter *f;
    GameState *gs = &g_match;
    float dz = g_fighters[0].root_matrix->z - g_fighters[1].root_matrix->z;

    gs->fighter_distance = sqrt(dx * dx + dz * dz);
    gs->fighter_angle = math_atan2_turns(dz, dx);
    gs->screen_side_swap_enabled = 1;
    for (f = &g_fighters[0]; f <= &g_fighters[1]; f++) {
        register float x;
        float z;

        f->scaled_distance = gs->fighter_distance * f->distance_scale;
        x = f->root_matrix->x;
        z = f->root_matrix->z;
        f->center_distance = sqrt(x * x + z * z);
    }
}

void match_update_screen_sides(void)
{
    int n = camera_get_fighter_line_side();

    if (g_system_demo_kind || g_match_scene == 3) {
        g_fighters[0].on_right_side = g_fighters[1].on_right_side = 0;
        return;
    } else {
        switch (g_camera_state) {
        case 0:
            g_fighters[0].on_right_side = 0;
            g_fighters[1].on_right_side = 1;
            return;
        default:
            if (g_screen_side_swap_enabled) {
                g_fighters[0].on_right_side = 1 - n;
                g_fighters[1].on_right_side = n;
            }
            return;
        }
    }
}

void match_resolve_body_push(void)
{
    Fighter *f, *g;
    Mtx *a, *b;

    if (g_system_active_fighters >= 2) {
        f = &g_fighters[0];
        g = &g_fighters[1];
        if (g_match.body_push_on && g_system_paused == 0) {
            g_match.bodies_touch = fighter_resolve_push_out(1);
            fighter_apply_distance_hold(f);
            fighter_apply_distance_hold(g);
        } else {
            switch (g_match.scene) {
            case 0:
                break;
            default:
                fighter_resolve_push_out(0);
                break;
            }
        }
    } else {
        f = g = &g_fighters[0];
        switch (g_match.scene) {
        case 16:
            {
            Fighter *t;
            Mtx *m;

            t = g_match.player_fighter;
            m = t->root_matrix;
            t->pos.x -= m->x;
            t->pos.z -= m->z;
            }
            break;
        case 3:
            fighter_resolve_push_out(0);
            break;
        }
    }
    a = f->root_matrix;
    b = g->root_matrix;
    g_match.middle_x = a->x + (b->x - a->x) / 2.0f;
    g_match.middle_y = a->y + (b->y - a->y) / 2.0f;
    g_match.middle_z = a->z + (b->z - a->z) / 2.0f;
    g_match.heights_overlap = !(f->lowest_y > g->highest_y) && !(f->highest_y < g->lowest_y);
}

void fighter_apply_guard_impact(Fighter *f)
{
    if (f->guard_impact_move != -1) {
        int none;
        f->start_frame = 0.0f;
        f->order_count = 0;
        fighter_start_move(f, f->guard_impact_move);
        fighter_spawn_hit_effect(f);
        none = -1;
        f->guard_impact_move = none;
        f->reaction_move = none;
    }
}

void fighter_apply_hit_reaction(Fighter *f)
{
    if (f->life_recovery < 0.0f) {
        f->pending_damage -= f->life_recovery;
        f->life_recovery = 0.0f;
    }
    if (f->reaction_move != -1) {
        f->start_frame = 0.0f;
        f->order_count = 0;
        f->form = 0;
        fighter_start_move(f, f->reaction_move);
        fighter_spawn_hit_effect(f);
        f->reaction_move = -1;
    }
}

void match_apply_hit_reactions(void)
{
    if (g_system_active_fighters >= 2) {
        fighter_apply_guard_impact(&g_fighters[0]);
        fighter_apply_guard_impact(&g_fighters[1]);
        fighter_apply_hit_reaction(&g_fighters[0]);
        fighter_apply_hit_reaction(&g_fighters[1]);
        if (g_fighters[0].attack_result != -1)
            g_fighters[0].attack_phase = -2;
        if (g_fighters[1].attack_result != -1)
            g_fighters[1].attack_phase = -2;
        if (g_fighters[0].attack_result == -2)
            g_fighters[0].attack_result = 0;
        if (g_fighters[1].attack_result == -2)
            g_fighters[1].attack_result = 0;
    }
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ABS_F(x) ((x) < 0.0f ? -(x) : (x))
#define SIGN(x) ((x) < 0.0f ? -1 : 1)

void fighter_update_hip_motion(Fighter *f)
{
    float *b = &f->last_root_matrix->x;
    float *a = &f->root_matrix->x;
    float *d = &f->last_move_x;
    float *e = &f->smooth_move_x;
    float old = f->last_move_y;
    float s;
    int i;

    for (i = 0; i < 3; i++) {
        *d = *a++ - *b++;
        *e += (*d++ - *e) * 0.25f;
        e++;
    }
    if (((MoveInfo *)f->profile)->unk_0013 != 1)
        return;
    if (SIGN(old) == SIGN(f->last_move_y))
        return;
    s = -SIGN(old) * MAX(0.03f, ABS_F(f->last_move_y) * 8.0f);
    if (ABS_F(f->last_move_y) > 0.002f)
        cloth_push_links_along_axis(f, s);
}

void fighter_update(Fighter *f)
{
    int i;

    if (f->active == 0)
        return;
    if (!g_match.paused) {
        int mode = g_match.scene;

        if (mode != 23 && mode != 21) {
            if (f->control_type == 1) {
                switch (g_match.scene) {
                case 9:
                case 19:
                case 14:
                case 20:
                case 0:
                    break;
                default:
                    switch (g_match.rule) {
                    default:
                        ai_update(f);
                    }
                }
            }
            if (g_match.rule == 6 && f->control_type == 0)
                practice_record_update(f);
            if (f->input_enabled == 0)
                input_clear_fighter(f);
            input_decode_direction(f);
            input_history_record(f);
            f->frames_to_landing = fighter_get_frames_to_landing(f);
            charge_update(f);
            fighter_update_screen_dim(f);
            if (f->guard == -1 && f->hit_locks_guard_height == 0) {
                if (f->buttons_held.i_7888 & 0x1000)
                    f->crouching = 1;
                else
                    f->crouching = 0;
            } else {
                int want;

                switch (f->reaction) {
                case 1:
                    want = f->hit_stance_rule;
                    break;
                default:
                    want = f->move_stance_rule;
                    break;
                }

                if (want && f->back_turned == 0 && (!(want & 0x800) || f->counter_kind == -1)) {
                    int bits = f->buttons_held.i_7888;

                    switch (want & 0x600) {
                    case 0x200:
                        if (!(bits & 0x1000) && (bits & 64)) {
                            f->crouching = 0;
                            f->guard = -2;
                        } else
                            f->guard = 0;
                        break;
                    case 0x400:
                        if ((bits & 0x1000) && (bits & 64)) {
                            f->crouching = 1;
                            f->guard = -2;
                        } else
                            f->guard = 0;
                        break;
                    case 0x600:
                        if (bits & 0x1000)
                            f->crouching = 1;
                        else
                            f->crouching = 0;
                        if (bits & 64)
                            f->guard = -2;
                        else
                            f->guard = 0;
                        break;
                    }
                }
            }
            fighter_start_pending_move(f);
            fighter_ringout_update(f);
            fighter_finish_move(f);
            fighter_check_early_move_end(f);
            fighter_check_cancel_rules(f);
            f->homing_active = fighter_update_attack_homing(f);
            if (g_match.scene == 1)
                f->voice_tone = 1.0f > f->voice_tone_base + fighter_calc_voice_tone_tension(f) ? f->voice_tone_base + fighter_calc_voice_tone_tension(f) : 1.0f;
            else
                f->voice_tone = 0.0f;
        } else {
            if (mode == 23) {
                f->voice_tone = 0.0f;
                replay_apply_fighter(f);
                fighter_update_screen_dim(f);
            }
            return;
        }
    }
    if (!g_match.paused) {
        pose_overlay_update(f);
        fighter_update_tumble_rotation(f);
        fighter_update_pose(f);
        if (mission_is_enemy_wave_rule()) {
            Mtx *m = &f->pose_matrices->cur;
            Mtx *b = f->root_matrix;
            float dz = b->z - f->depth_offset;
            float dx = 0.0f;
            float x = b->x;
            float q = -12.5f;
            float r = 12.5f;

            if (x < q)
                dx = x + r;
            else if (x > r)
                dx = x + q;
            for (i = 0; i < 34; i++, m++) {
                m->z -= dz;
                m->x -= dx;
            }
            m = &f->pose_matrices[48].cur;
            for (i = 0; i < 10; i++, m++) {
                m->z -= dz;
                m->x -= dx;
            }
        }
        {
            unsigned int hi_i, lo_i;
            float lo, hi;
            Mtx *m = &f->pose_matrices->cur + 4;

            hi_i = lo_i = 4;
            lo = m->y;
            hi = m->y;
            m++;
            for (i = 5; i <= 19; i++) {
                float y = m->y;

                if (hi < y) {
                    hi = y;
                    hi_i = (unsigned int)i;
                } else if (y < lo) {
                    lo = y;
                    lo_i = (unsigned int)i;
                }
                m++;
            }
            f->lowest_y = lo + -0.09999999404f;
            f->highest_y = hi + 0.09999999404f;
            *(unsigned int *)&f->lowest_node = lo_i;
            f->highest_node = hi_i;
        }
        fighter_update_hip_motion(f);
        mission_update_slide(f);
        motion_events_update(f);
        if (g_match.scene != 23) {
            fighter_ease_to_target_position(f);
            fighter_update_eight_way_run(f);
            fighter_integrate_position(f);
        }
        f->push_weight = fighter_calc_push_weight(f);
        f->push_share = f->push_weight * f->opponent->mass_ratio;
        f->outside_active_frames = fighter_is_outside_active_frames(f);
        fighter_update_attack_phase(f);
        fighter_apply_damage(f->opponent);
        fighter_update_run_buildup(f);
        f->motion_status = motion_advance_frame(f);
    } else
    g_system.hits[f->side] = g_system.fighter_draw_flags[f->side];
}
