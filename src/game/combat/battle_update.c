/* @unit 8c0211c0-8c0227c0 -round=zero -speed */
/* battle_update() runs one frame of the match for both fighters; also match and round set-up, clock and body push. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern CamRow g_stage_start_position_table[];
extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
extern int g_system_demo_kind;
extern int g_match_scene, g_camera_state, g_screen_side_swap_enabled, g_system_active_fighters,
    g_system_paused;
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
typedef struct {
    char pad[22];
    unsigned short a, b;
} Info2;
typedef struct {
    int pad[70];
    int n;
} Tape2;

/* Runs one frame of a match: the rule and the scene first, then the stage, the measurements between the fighters,
 * both fighters, the push between their bodies, light and wind, and last the hits. A replay plays its recorded events
 * in place of the hits. Always returns 0. */
int battle_update(void)
{
    GameState *game = &g_match;
    int wind;

    switch (game->rule) {
    case SC_RULE_MISSION:
        mission_notice_update();
        mission_update_conditions();
        break;
    case SC_RULE_BATTLE_THEATER:
        if (game->scene == SC_SCENE_FIGHT)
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

    if (game->paused == 0) {
        Fighter *first = &g_fighters[0];

        fighter_update_lying_orientation(first);
        fighter_update_lying_orientation(&g_fighters[1]);
        fighter_track_opponent_position(first);
        fighter_track_opponent_position(&g_fighters[1]);
        fighter_update_opponent_angle(first);
        fighter_update_opponent_angle(&g_fighters[1]);
    }
    fighter_update(&g_fighters[0]);
    fighter_update(&g_fighters[1]);

    if (g_system.paused == 0) {
        fighter_update_approach_delta(&g_fighters[0]);
        fighter_update_approach_delta(&g_fighters[1]);
    }

    match_resolve_body_push();
    stage_light_update(&game->set[0]);
    if (game->wind_update)
        wind = (int)game->wind_update;
    else
        wind = ((Tape2 *)game->current_stage)->n;
    stage_update_wind(wind);
    switch (game->scene) {
    case SC_SCENE_REPLAY:
        replay_play_events();
        fighter_update_hip_motion(&g_fighters[0]);
        fighter_update_hip_motion(&g_fighters[1]);
        break;
    case SC_SCENE_CHALLENGER_IN_REPLAY:
    case SC_SCENE_ENBU:
        break;
    default:
        if (0) {
            fighter_update_hip_motion(&g_fighters[0]);
            if (0)
                ;
        } /* SHC regalloc barrier */
        fighter_check_incoming_hit(&g_fighters[0]);
        fighter_check_incoming_hit(&g_fighters[1]);

        match_apply_hit_reactions();
        if (game->replay_recording && g_system_paused == 0) {
            replay_end_frame();
            replay_begin_frame();
        }
        match_update_clock();
        break;
    }
    if (0)
        fighter_update_hip_motion(&g_fighters[0]); /* SHC regalloc barrier */
    return 0;
}

void match_init(int replay)
{
    GameState *game = &g_match;
    Fighter *f;

    game->round_number = 1;
    game->battle_outcome = SC_OUTCOME_NONE;
    game->sudden_death = 0;
    match_assign_sides();
    inferno_light_detect();
    match_apply_round_rules();
    *(Vec3 *)game->saved_total_time = *(Vec3 *)&game->total_time;
    hud_life_chips_setup();
    if (replay == 0)
        round_init();
    if (replay) {
        round_set_scene(SC_SCENE_READY);
    } else {
        round_set_scene(round_get_first_scene());
        g_fighters[1].unk_7CC0 = 0;
        g_fighters[0].unk_7CC0 = 0;
    }
    g_fighters[1].round_wins = 0;
    g_fighters[0].round_wins = 0;
    g_camera_state = SC_CAM_MANUAL;
    game->saved_scene = game->scene;
    game->battle_time = 0;
}

/* Round clock. */
#define CLOCK_MAX_SECONDS 99
#define START_DISTANCE_SCALE 2000.0f /* half the distance between the two, in thousandths */
#define EXTRA_SURVIVAL_DISTANCE 1.1f
#define ANGLE_QUARTER_TURN 0x4000
#define ANGLE_HALF_TURN 0x8000
#define HIP_SPEED_RATE 0.25f
#define HIP_LEAST_SWING 0.03f
#define HIP_SWING_SCALE 8.0f
#define HIP_STILL_SPEED 0.002f

/* Gets everything ready for a round: the clock, the faces, the places to stand, and for each fighter its life, stats,
 * move state and starting pose. A sudden death round first takes back the round that ended in a draw. */
void round_init(void)
{
    GameState *game;
    Fighter *f;
    int motion, zero;
    int i, k;

    inferno_light_detect();
    if ((game = &g_match)->sudden_death == 1) {
        game->sudden_death = -1;
        fighter_add_round_wins(&g_fighters[0], -1);
        fighter_add_round_wins(&g_fighters[1], -1);
    }

    round_set_scene(SC_SCENE_READY);
    game->scene_time = 0;
    game->round_time = 0;
    zero = 0;
    switch (g_system_demo_kind) {
    case SC_DEMO_ENBU:
        break;
    }
    motion = zero;
    if (0) /* SHC regalloc barrier */
        motion = 2;
    switch (game->rule) {
    default: {
        int seconds = game->round_seconds;

        if (seconds != -1) {
            int num;

            if (game->sudden_death)
                num = 10;
            else
                num = seconds;
            game_time_set(&game->clock, 0, num, 0);
            if (num > 30)
                game->clock -= 0x3000;
            else
                game->clock -= 0x2000;
        } else {
            game_time_set(&game->clock, 0, CLOCK_MAX_SECONDS, CLOCK_MAX_SECONDS);
        }
        break;
    }
    case SC_RULE_MISSION:
        mission_init_round_time();
        mission_init_round_state();
        break;
    }

    while (0)
        ; /* SHC regalloc barrier */
    face_reset_all();
    if (0) {
        f->eight_way_run_state = zero;
        f->form = zero;
        f->reaction_move = -1;
        f->guard_impact_move = -1;
        f->round_wins = -1;
    } /* SHC regalloc barrier */
    g_fighters[0].defeat_kind = g_fighters[1].defeat_kind = zero;
    game->round_result = zero;

    stage_place_fighters(game->stage_base_index);

    /* Reset both fighters. */
    i = zero;
    f = &g_fighters[0];
    do {
        float own_weight, opp_weight;

        if (f->active == 0)
            break;
        f->gravity_limit = math_fixed12_to_float(((Info2 *)f->profile)->a) / SC_MILLI;
        f->ground_friction = math_fixed12_to_float(((Info2 *)f->profile)->b);

        fighter_init_life_and_power(f);
        ai_set_difficulty(f);
        fighter_reset_run_buildup(f);
        f->pending_damage = f->damage = f->down_time = f->pending_down_time = f->down_power =
            f->stun_time = f->unk_7E44 = f->stun_power = f->contact_blend = f->contact_blend_step =
                f->contact_decay_time = f->last_pos.w = f->continue_motion = f->turn_pending =
                    f->landed = f->hold_distance_on = f->script_counter = zero;
        f->reaction_move = -1;
        f->guard_impact_move = -1;
        f->form = zero;
        f->eight_way_run_state = zero;

        fighter_reset_action_state(f);
        own_weight = ((unsigned char *)f->profile)[18];
        opp_weight = ((unsigned char *)f->opponent->profile)[18];
        f->mass_ratio = own_weight * 2.0f / (own_weight + opp_weight);
        f->voice_tone_base = fighter_calc_voice_tone_base(f);
        fighter_clear_hit_shakes(f);
        f->unk_5D48 = 1;
        if (0)
            f->unk_5D48 = 1; /* SHC regalloc barrier */
        weapon_reset_form(f);
        fighter_clear_move_stats(f);
        input_history_clear(f, 0);
        fighter_clear_velocity(f);
        f->root_matrix->x = f->last_root_matrix->x = f->pos.x;
        f->root_matrix->z = f->last_root_matrix->z = f->pos.z;
        if (0) {
            f->eight_way_run_state = zero;
            f->form = zero;
            f->form = zero;
        } /* SHC regalloc barrier */
        fighter_start_move(f, motion);
        pose_overlay_clear(f);
        switch (game->rule) {
        case SC_RULE_TEAM_BATTLE:
            g_team_member_used[-(-i)][f->opponent->round_wins] = 1;
            break;
        }
        while (0)
            ; /* SHC regalloc barrier */
        f++;
        i++;
        if (0)
            i = f->round_wins; /* SHC regalloc barrier */
    } while (i < 2);

    hud_life_chips_reset_all();

    effect_reset_battle();
    replay_reset();
}

void match_assign_sides(void)
{
    int human;
    register GameState *game;

    human = 0;
    if ((game = &g_match, 0 == g_fighters[human].control_type && 0 == g_fighters[1].control_type) ||
        12 == g_match.rule) {
        game->is_versus = 1;
        game->cpu_side = game->player_side = -1;
        game->player_fighter = 0;
        game->cpu_fighter = 0;
        game->pad[3] = game->pad[2];
    } else {
        int other_human;
        game->is_versus = 0;
        other_human = 0;
        if (g_fighters[other_human].control_type) {
            game->cpu_side = 0;
            game->player_side = 1;
            game->pad[3] = game->pad[1];
        } else {
            game->cpu_side = 1;
            game->player_side = 0;
            game->pad[3] = game->pad[0];
        }
        game->cpu_fighter = &g_fighters[game->cpu_side];
        game->player_fighter = &g_fighters[game->player_side];
    }
}

void inferno_light_detect(void)
{
    GameState *game = &g_match;

    game->inferno_side = -1;
    if (!(g_fighters[0].character.i_5C30 == SC_CHAR_INFERNO ||
          g_fighters[1].character.i_5C30 == SC_CHAR_INFERNO)) {
        game->inferno_side = -1;
    } else {
        if (g_fighters[0].character.i_5C30 == SC_CHAR_INFERNO && g_fighters[0].active)
            game->inferno_side = 0;
        else if (g_fighters[1].character.i_5C30 == SC_CHAR_INFERNO && g_fighters[1].active)
            game->inferno_side = 1;
        game->inferno_fighter = &g_fighters[game->inferno_side];
        game->inferno_level = 1.0f;
    }
}

void stage_place_fighters(int stage_row)
{
    GameState *game;
    Fighter *f;
    CamRow *row;
    float offset_z;
    float dist;
    float offset_x;
    int angle;
    float cosine;
    float sine;

    game = &g_match;
    game->start_positions = row = &g_stage_start_position_table[g_stage_start_row_table[stage_row]];
    dist = row->dist / START_DISTANCE_SCALE;
    if (game->rule == SC_RULE_EXTRA_SURVIVAL)
        dist = EXTRA_SURVIVAL_DISTANCE * dist;
    angle = -(row->angle << 4);
    fsca(angle, &sine, &cosine);
    offset_x = cosine * dist;
    offset_z = sine * dist;
    angle -= ANGLE_QUARTER_TURN;
    for (f = g_fighters; f <= &g_fighters[1]; f++) {
        fighter_set_position(f, row->x / SC_MILLI - offset_x, 0.0f, row->z / SC_MILLI - offset_z,
                             -angle / SC_ANGLE_UNITS);
        offset_x = -offset_x;
        offset_z = -offset_z;
        angle += ANGLE_HALF_TURN;
    }
}

void match_update_clock(void)
{
    GameState *game = &g_match;

    if (game->paused == 0 && game->scene == SC_SCENE_FIGHT) {
        if (game->round_seconds != -1)
            game_time_advance(&game->clock, -1);
        if (game->is_versus == 0 && game->total_time_overflow == 0) {
            game_time_advance(&game->total_time, 1);
            game_time_advance(&game->stage_time, 1);
        }
    }
}

void match_update_distance(void)
{
    float delta_x = g_fighters[0].root_matrix->x - g_fighters[1].root_matrix->x;
    Fighter *f;
    GameState *game = &g_match;
    float delta_z = g_fighters[0].root_matrix->z - g_fighters[1].root_matrix->z;

    game->fighter_distance = sqrt(delta_x * delta_x + delta_z * delta_z);
    game->fighter_angle = math_atan2_turns(delta_z, delta_x);
    game->screen_side_swap_enabled = 1;
    for (f = &g_fighters[0]; f <= &g_fighters[1]; f++) {
        register float x;
        float z;

        f->scaled_distance = game->fighter_distance * f->distance_scale;
        x = f->root_matrix->x;
        z = f->root_matrix->z;
        f->center_distance = sqrt(x * x + z * z);
    }
}

void match_update_screen_sides(void)
{
    int line_side = camera_get_fighter_line_side();

    if (g_system_demo_kind || g_match_scene == SC_SCENE_GAME_OVER) {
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
                g_fighters[0].on_right_side = 1 - line_side;
                g_fighters[1].on_right_side = line_side;
            }
            return;
        }
    }
}

void match_resolve_body_push(void)
{
    Fighter *f, *opp;
    Mtx *root_1, *root_2;

    if (g_system_active_fighters >= 2) {
        f = &g_fighters[0];
        opp = &g_fighters[1];
        if (g_match.body_push_on && g_system_paused == 0) {
            g_match.bodies_touch = fighter_resolve_push_out(1);
            fighter_apply_distance_hold(f);
            fighter_apply_distance_hold(opp);
        } else {
            switch (g_match.scene) {
            case SC_SCENE_READY:
                break;
            default:
                fighter_resolve_push_out(0);
                break;
            }
        }
    } else {
        f = opp = &g_fighters[0];
        switch (g_match.scene) {
        case SC_SCENE_NAME_ENTRY: {
            Fighter *player;
            Mtx *root;

            player = g_match.player_fighter;
            root = player->root_matrix;
            player->pos.x -= root->x;
            player->pos.z -= root->z;
        } break;
        case SC_SCENE_GAME_OVER:
            fighter_resolve_push_out(0);
            break;
        }
    }
    root_1 = f->root_matrix;
    root_2 = opp->root_matrix;
    g_match.middle_x = root_1->x + (root_2->x - root_1->x) / 2.0f;
    g_match.middle_y = root_1->y + (root_2->y - root_1->y) / 2.0f;
    g_match.middle_z = root_1->z + (root_2->z - root_1->z) / 2.0f;
    g_match.heights_overlap = !(f->lowest_y > opp->highest_y) && !(f->highest_y < opp->lowest_y);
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
    float *last_pos = &f->last_root_matrix->x;
    float *pos = &f->root_matrix->x;
    float *move = &f->last_move_x;
    float *smooth_move = &f->smooth_move_x;
    float old = f->last_move_y;
    float swing;
    int i;

    for (i = 0; i < 3; i++) {
        *move = *pos++ - *last_pos++;
        *smooth_move += (*move++ - *smooth_move) * HIP_SPEED_RATE;
        smooth_move++;
    }
    if (((MoveInfo *)f->profile)->unk_0013 != 1)
        return;
    if (SIGN(old) == SIGN(f->last_move_y))
        return;
    swing = -SIGN(old) * MAX(HIP_LEAST_SWING, ABS_F(f->last_move_y) * HIP_SWING_SCALE);
    if (ABS_F(f->last_move_y) > HIP_STILL_SPEED)
        cloth_push_links_along_axis(f, swing);
}

/* Bits of a stance rule: what the stick may do to a fighter that is hit or in the middle of a move. */
#define STANCE_NOT_ON_COUNTER 0x800
#define STANCE_RULE_MASK 0x600
#define STANCE_GUARD_STANDING 0x200
#define STANCE_GUARD_CROUCHING 0x400
#define STANCE_GUARD_BOTH 0x600

/* In an enemy wave the fight stays inside a square; whoever leaves it comes back on the other side. */
#define WAVE_FIELD_HALF 12.5f
#define BODY_BONES 34
#define FIRST_EXTRA_BONE 48
#define EXTRA_BONES 10

/* The bones that say how high and low a fighter reaches. */
#define FIRST_HEIGHT_BONE 4
#define LAST_HEIGHT_BONE 19
#define HEIGHT_MARGIN_LOW (-0.09999999404f)
#define HEIGHT_MARGIN_HIGH 0.09999999404f

/* Runs one fighter for one frame. Input comes first (computer player, practice recording, stick and history), then
 * guard and stance, the move logic (falls, next moves, cancels, homing), the pose, and last what follows from the
 * pose: script commands, movement, damage and the step to the next frame of the motion. During a replay the recorded
 * frame replaces the first half. */
void fighter_update(Fighter *f)
{
    int i;

    if (f->active == 0)
        return;
    if (!g_match.paused) {
        int scene = g_match.scene;

        if (scene != SC_SCENE_REPLAY && scene != SC_SCENE_CHALLENGER_IN_REPLAY) {
            if (f->control_type == SC_CONTROL_CPU) {
                switch (g_match.scene) {
                case SC_SCENE_INTRO_RIVAL:
                case SC_SCENE_DEMO_KIND_2:
                case SC_SCENE_ENBU:
                case SC_SCENE_HELD_POSE:
                case SC_SCENE_READY:
                    break;
                default:
                    switch (g_match.rule) {
                    default:
                        ai_update(f);
                    }
                }
            }
            if (g_match.rule == SC_RULE_PRACTICE && f->control_type == SC_CONTROL_HUMAN)
                practice_record_update(f);
            if (f->input_enabled == 0)
                input_clear_fighter(f);
            input_decode_direction(f);
            input_history_record(f);
            f->frames_to_landing = fighter_get_frames_to_landing(f);
            charge_update(f);
            fighter_update_screen_dim(f);
            /* Guard and stance: a guarding fighter follows the stick, a locked one only as far as its stance rule
             * allows. */
            if (f->guard == -1 && f->hit_locks_guard_height == 0) {
                if (f->buttons_held.i_7888 & SC_PAD_DOWN)
                    f->crouching = 1;
                else
                    f->crouching = 0;
            } else {
                int stance_rule;

                switch (f->reaction) {
                case SC_REACTION_HIT:
                    stance_rule = f->hit_stance_rule;
                    break;
                default:
                    stance_rule = f->move_stance_rule;
                    break;
                }

                if (stance_rule && f->back_turned == 0 &&
                    (!(stance_rule & STANCE_NOT_ON_COUNTER) ||
                     f->counter_kind == SC_COUNTER_NONE)) {
                    int buttons = f->buttons_held.i_7888;

                    switch (stance_rule & STANCE_RULE_MASK) {
                    case STANCE_GUARD_STANDING:
                        if (!(buttons & SC_PAD_DOWN) && (buttons & SC_BTN_GUARD)) {
                            f->crouching = 0;
                            f->guard = -2;
                        } else
                            f->guard = 0;
                        break;
                    case STANCE_GUARD_CROUCHING:
                        if ((buttons & SC_PAD_DOWN) && (buttons & SC_BTN_GUARD)) {
                            f->crouching = 1;
                            f->guard = -2;
                        } else
                            f->guard = 0;
                        break;
                    case STANCE_GUARD_BOTH:
                        if (buttons & SC_PAD_DOWN)
                            f->crouching = 1;
                        else
                            f->crouching = 0;
                        if (buttons & SC_BTN_GUARD)
                            f->guard = -2;
                        else
                            f->guard = 0;
                        break;
                    }
                }
            }
            /* Move logic. */
            fighter_start_pending_move(f);
            fighter_ringout_update(f);
            fighter_finish_move(f);
            fighter_check_early_move_end(f);
            fighter_check_cancel_rules(f);
            f->homing_active = fighter_update_attack_homing(f);
            if (g_match.scene == SC_SCENE_FIGHT)
                f->voice_tone = 1.0f > f->voice_tone_base + fighter_calc_voice_tone_tension(f)
                                    ? f->voice_tone_base + fighter_calc_voice_tone_tension(f)
                                    : 1.0f;
            else
                f->voice_tone = 0.0f;
        } else {
            if (scene == SC_SCENE_REPLAY) {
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
            Mtx *bone = &f->pose_matrices->cur;
            Mtx *root = f->root_matrix;
            float shift_z = root->z - f->depth_offset;
            float shift_x = 0.0f;
            float x = root->x;
            float left_limit = -WAVE_FIELD_HALF;
            float right_limit = WAVE_FIELD_HALF;

            if (x < left_limit)
                shift_x = x + right_limit;
            else if (x > right_limit)
                shift_x = x + left_limit;
            for (i = 0; i < BODY_BONES; i++, bone++) {
                bone->z -= shift_z;
                bone->x -= shift_x;
            }
            bone = &f->pose_matrices[FIRST_EXTRA_BONE].cur;
            for (i = 0; i < EXTRA_BONES; i++, bone++) {
                bone->z -= shift_z;
                bone->x -= shift_x;
            }
        }
        {
            /* Find the highest and lowest joint, for ground contact and the camera. */
            unsigned int highest_bone, lowest_bone;
            float lowest, highest;
            Mtx *bone = &f->pose_matrices->cur + FIRST_HEIGHT_BONE;

            highest_bone = lowest_bone = FIRST_HEIGHT_BONE;
            lowest = bone->y;
            highest = bone->y;
            bone++;
            for (i = 5; i <= LAST_HEIGHT_BONE; i++) {
                float y = bone->y;

                if (highest < y) {
                    highest = y;
                    highest_bone = (unsigned int)i;
                } else if (y < lowest) {
                    lowest = y;
                    lowest_bone = (unsigned int)i;
                }
                bone++;
            }
            f->lowest_y = lowest + HEIGHT_MARGIN_LOW;
            f->highest_y = highest + HEIGHT_MARGIN_HIGH;
            *(unsigned int *)&f->lowest_node = lowest_bone;
            f->highest_node = highest_bone;
        }
        /* Movement, damage and the next frame of the motion. */
        fighter_update_hip_motion(f);
        mission_update_slide(f);
        motion_events_update(f);
        if (g_match.scene != SC_SCENE_REPLAY) {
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
