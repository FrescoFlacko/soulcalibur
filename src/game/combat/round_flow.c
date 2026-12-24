/* @unit 8c023ca0-8c024e00 -round=zero -speed */
/* The scenes of a match: round_scene_update() runs the current one; here are the intros, the round call and
   the fight. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

/* Main game loop: the per-scene step functions (GameState.scene). The `if (0)` lines emit no code; they only
 * set the compiler's register order. */

typedef struct {
    char pad_00[0x14];
    short rival, unk_16, rival_start, rival_length, unk_1C, unk_1E, default_start, default_length;
} RivalIntro;
extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
extern Camera g_camera_state;
extern int g_round_previous_scene, g_round_scene_phase, g_round_scene_phase_previous,
    g_round_scene_phase_time, g_round_saved_number, g_round_call_time;
extern int g_system_demo_kind, g_system_freeze_frames, g_system_hud_on, g_skip_round_call,
    g_is_final_round, g_battle_exit_request;
extern int g_camera_previous_mode;
extern float g_camera_blend_rate, g_camera_distance;
extern char k_str_round_practice[], k_str_round_mission_battle[], k_fmt_round_battle_number[],
    k_str_round_final_battle[], k_str_round_sudden_death[];
extern char k_fmt_round_title[], k_fmt_round_fight[];
extern int sprintf(char *out, const char *format, ...);
extern void text_printf_centered(float x, float y, const char *format, ...);
extern void vibration_cancel(Fighter *f);
extern void effect_reset_battle(void);
extern void fighter_start_move(Fighter *f, int move);
extern void fighter_force_move(Fighter *f, int move);
extern void screen_wipe_stop(void);
extern void screen_set_visible(int n);
extern void hud_show_info_panel(void);
extern void hud_hide_info_panel(void);
extern void hud_draw_bgm_name(void);
extern void reward_set_play_points(int n);
extern void subtitle_clear(void);
extern void subtitle_draw(void);
extern void round_init(void);
extern void stage_place_fighters(int n);
extern void round_judge(void);
extern void noop_stub_fighter_reset(int n);
extern int mission_is_enemy_wave_rule(void);
extern void pose_overlay_clear(Fighter *f);
extern void hud_setup_start_prompt(void);
extern void stage_draw_debug_name(void);
extern void bgm_apply_fx_program(int n);
extern void bgm_play(int n);
extern void sound_play_announcer(int n);
extern void sound_play_se(int a, int b, int c, int d);
extern void sound_stop_effects(void);
extern void effect_kill_all(void);
extern void camera_setup_pose_shot(int n, int side);
extern void round_ko_step(void), round_result_step(void), continue_step(void), game_over_step(void);
extern void replay_step(void), round_intro_inferno_step(void), round_reload_fighters_step(void),
    round_inferno_defeat_step(void);
extern void mode_clear_step(void), name_entry_step(void), effect_pool_disable(void),
    challenger_step(void);
extern void enbu_begin(void), profile_update(void), demo_fight_update(void),
    demo_showcase_update(void);
void round_intro_both_step(void);
void round_intro_new_fighter_step(void);
void round_call_draw(void);
void round_ready_step(void);
void round_fight_step(void);
void round_intro_rival_step(void);

void round_set_scene(int scene)
{
    GameState *game = &g_match;

    g_round_previous_scene = game->scene;
    game->scene = scene;
    game->scene_time = -1;
    vibration_cancel(&g_fighters[0]);
    vibration_cancel(&g_fighters[1]);
}

#define LAST_REGULAR_STAGE 6
#define CHALLENGER_MIN_TIME 10 /* a second player cannot join in the first frames of a scene */
#define SKIP_MIN_TIME 4
#define SKIP_END_FRAMES 6

int round_get_first_scene(void)
{
    GameState *game;

    if (g_system_demo_kind)
        return 0;
    game = &g_match;
    if (game->is_versus == 0 && game->rule == SC_RULE_ARCADE &&
        game->stage_number == LAST_REGULAR_STAGE)
        return SC_SCENE_INTRO_RIVAL;
    return SC_SCENE_INTRO_BOTH;
}

/* Runs the step function of the current scene, then the subtitle and the timers that every scene shares. Returns 1
 * when the battle should be left. */
int round_scene_update(void)
{
    GameState *game;
    int time;

    g_round_scene_phase_previous = g_round_scene_phase;
    game = &g_match;
    time = game->scene_time;
    game->scene_time = time < 0 ? 0 : time;
    switch (game->scene) {
    case SC_SCENE_INTRO_BOTH:
    case SC_SCENE_INTRO_RIVAL:
    case SC_SCENE_READY:
        if (game->scene_time > CHALLENGER_MIN_TIME) {
            hud_setup_start_prompt();
        }
        break;
    }
    switch (game->scene) {
    case SC_SCENE_INTRO_BOTH:
        round_intro_both_step();
        break;
    case SC_SCENE_INTRO_NEW_FIGHTER:
        round_intro_new_fighter_step();
        break;
    case SC_SCENE_READY:
        round_ready_step();
        break;
    case SC_SCENE_FIGHT:
        round_fight_step();
        break;
    case SC_SCENE_KO:
        round_ko_step();
        break;
    case SC_SCENE_RESULT:
        round_result_step();
        break;
    case SC_SCENE_CONTINUE:
        continue_step();
        break;
    case SC_SCENE_GAME_OVER:
        game_over_step();
        break;
    case SC_SCENE_INTRO_RIVAL:
        round_intro_rival_step();
        break;
    case SC_SCENE_REPLAY:
        replay_step();
        break;
    case SC_SCENE_INTRO_INFERNO:
        round_intro_inferno_step();
        break;
    case SC_SCENE_RELOAD_FIGHTERS:
        round_reload_fighters_step();
        break;
    case SC_SCENE_INFERNO_DEFEAT:
        round_inferno_defeat_step();
        break;
    case SC_SCENE_MODE_CLEAR:
        mode_clear_step();
        break;
    case SC_SCENE_NAME_ENTRY:
        name_entry_step();
        break;
    case SC_SCENE_CHALLENGER_IN_REPLAY:
        effect_pool_disable();
    case SC_SCENE_CHALLENGER:
    case SC_SCENE_CHALLENGER_AFTER_KO:
        challenger_step();
        break;
    case SC_SCENE_ENBU:
        enbu_begin();
        break;
    case SC_SCENE_PROFILE:
        profile_update();
        break;
    case SC_SCENE_DEMO_FIGHT:
        demo_fight_update();
        break;
    case SC_SCENE_DEMO_SHOWCASE:
        demo_showcase_update();
        break;
    }
    subtitle_draw();
    if (g_system.paused == 0) {
        g_round_scene_phase_time++;
    }
    if (g_round_scene_phase != g_round_scene_phase_previous) {
        g_round_scene_phase_time = 0;
    }
    if (g_system.paused == 0) {
        game->battle_time++;
        game->scene_time++;
    }
    if (g_battle_exit_request) {
        g_battle_exit_request = 0;
        return 1;
    }
    return 0;
}

int round_scene_skip_to(int end_time)
{
    int pressed = 0;
    int cur = g_match.scene_time;

    if (cur < SKIP_MIN_TIME)
        return 0;
    if (cur == end_time)
        return 1;
    if (cur > end_time)
        return 0;
    switch (g_match.rule) {
    case SC_RULE_BATTLE_THEATER:
    case SC_RULE_VERSUS:
    case SC_RULE_TEAM_BATTLE:
        pressed = g_fighters[0].gamepad_pressed.w_787A | g_fighters[1].gamepad_pressed.w_787A;
        break;
    default:
        if (g_match.scene != SC_SCENE_REPLAY || g_match.round_was_versus == 0) {
            if (g_fighters[0].control_type != SC_CONTROL_CPU)
                pressed = g_fighters[0].gamepad_pressed.w_787A;
            if (g_fighters[1].control_type != SC_CONTROL_CPU)
                pressed |= g_fighters[1].gamepad_pressed.w_787A;
        } else
            pressed = g_match.gamepad_pressed.w_0016;
        break;
    }
    if (pressed & SC_PAD_START) {
        g_match.scene_time = end_time;
        return 1;
    }
    return 0;
}

void round_result_skip(int end_time)
{
    System *sys = &g_system;

    if (sys->pause_delay == 0) {
        if (round_scene_skip_to(end_time - SKIP_END_FRAMES))
            sys->pause_delay = SKIP_END_FRAMES;
    } else {
        g_match.scene_time++;
        if (sys->pause_delay == 2)
            screen_set_visible(0);
    }
}

void round_intro_reset(void)
{
    GameState *game;

    g_fighters[1].input_enabled = 0;
    g_fighters[0].input_enabled = 0;
    game = &g_match;
    game->body_push_on = 0;
    stage_place_fighters(game->stage_base_index);
    game->last_is_versus = game->is_versus;
    g_system.pause_delay = 0;
    switch (game->rule) {
    case SC_RULE_BATTLE_THEATER:
        break;
    default:
        g_fighters[1].join_locked = 0;
        g_fighters[0].join_locked = 0;
        break;
    }
    effect_reset_battle();
    sound_stop_effects();
    noop_stub_fighter_reset(0);
    noop_stub_fighter_reset(1);
    g_system.pause_menu_open = g_system.paused = 0;
}

/* The introduction of one fighter: the camera starts to one side and drifts towards the middle. */
#define INTRO_MOVE_STAND 4
#define INTRO_DISTANCE 3.0f
#define INTRO_YAW 0.1875f
#define INTRO_PITCH 0.03125f
#define INTRO_DISTANCE_STEP 0.006f
#define INTRO_YAW_STEP 0.000976562f
#define INTRO_PITCH_STEP 0.000488281f
#define INTRO_LIFT_STEP 0.003f
#define INTRO_LIFT_DELAY 40
#define INTRO_BLEND_DELAY 600

void round_intro_step_fighter(Fighter *f, int time)
{
    int side = f->side;
    Fighter *opp = f->opponent;
    Camera *cam = &g_camera_state;

    switch (time) {
    case 0:
        fighter_start_move(f, INTRO_MOVE_STAND);
        fighter_start_move(opp, INTRO_MOVE_STAND);
        cam->last_mode = -1;
        cam->mode = side + SC_CAM_FOLLOW_1P;
        cam->stay_above_floor = 1;
        cam->distance = INTRO_DISTANCE;
        cam->yaw = f->angle;
        if (side == 0) {
            cam->yaw -= INTRO_YAW;
            cam->pitch = -INTRO_PITCH;
        } else {
            cam->yaw += INTRO_YAW;
            cam->pitch = INTRO_PITCH;
        }
        break;
    }
    cam->distance -= INTRO_DISTANCE_STEP;
    cam->ease_rate = 1.0f;
    if (side == 0) {
        cam->yaw += INTRO_YAW_STEP;
        cam->pitch += INTRO_PITCH_STEP;
        cam->target_offset_y = 0.5f - time * INTRO_LIFT_STEP;
    } else {
        cam->yaw -= INTRO_YAW_STEP;
        cam->pitch -= INTRO_PITCH_STEP;
        cam->target_offset_y = (time + INTRO_LIFT_DELAY) * INTRO_LIFT_STEP + -0.5f;
    }
    opp->speed = opp->target_speed = 0.0f;
    f->pose_blend_delay = opp->pose_blend_delay = INTRO_BLEND_DELAY;
}

/* The two introductions follow each other. */
#define INTRO_FRAMES 160
#define INTRO_BOTH_FRAMES 320

#pragma inline(play_turns)
static void play_turns(Fighter *f, int time)
{
    if (time < INTRO_FRAMES) {
        round_intro_step_fighter(f, time);
    } else {
        time -= INTRO_FRAMES;
        f++;
        round_intro_step_fighter(f, time);
    }
}

/* When the announcer says the names. */
#define INTRO_NAME_TIME_1 15
#define INTRO_VERSUS_TIME 130
#define INTRO_NAME_TIME_2 175
#define NEW_FIGHTER_NAME_TIME 20
#define NEW_FIGHTER_LAST_CALL_TIME 60

void round_intro_both_step(void)
{
    Fighter *f = g_fighters;
    Fighter *p;
    int time;

    switch (g_match.scene_time) {
    case 0:
        hud_hide_info_panel();
        g_system_hud_on = 0;
        round_intro_reset();
        break;
    case INTRO_NAME_TIME_1:
        sound_play_announcer(f[0].announcer_character + SC_ANNOUNCE_CHARACTER);
        break;
    case INTRO_VERSUS_TIME:
        sound_play_announcer(SC_ANNOUNCE_VERSUS);
        break;
    case INTRO_FRAMES:
        break;
    case INTRO_NAME_TIME_2:
        sound_play_announcer(f[1].announcer_character + SC_ANNOUNCE_CHARACTER);
        break;
    }
    time = g_match.scene_time;
    p = f;
    if (time < INTRO_FRAMES) {
        round_intro_step_fighter(&p[0], time);
    } else {
        round_intro_step_fighter(&p[1], time - INTRO_FRAMES);
    }
    if (0) { /* SHC regalloc barrier */
        p++;
        g_match.scene_time = g_match.skip_round_call = p->announcer_character =
            f->announcer_character + time;
    }
    round_scene_skip_to(INTRO_BOTH_FRAMES);
    if (g_match.scene_time >= INTRO_BOTH_FRAMES) {
        if (0)
            p->announcer_character = time; /* SHC regalloc barrier */
        round_set_scene(SC_SCENE_READY);
    }
    if (g_match.skip_round_call) {
        hud_draw_bgm_name();
        stage_draw_debug_name();
    }
}

void round_intro_new_fighter_step(void)
{
    Fighter *f;
    GameState *game;
    int same;

    if (g_fighters[0].rounds_since_entry) {
        f = &g_fighters[1];
    } else {
        f = &g_fighters[0];
    }
    game = &g_match;
    same = game->is_versus || f == game->cpu_fighter;
    switch (game->scene_time) {
    case 0:
        g_round_saved_number = game->round_number;
        game->round_number = 1;
        hud_hide_info_panel();
        g_system_hud_on = 0;
        round_intro_reset();
        screen_set_visible(1);
        break;
    case NEW_FIGHTER_NAME_TIME:
        if (same) {
            sound_play_announcer(SC_ANNOUNCE_VERSUS);
        } else {
            sound_play_announcer(f->announcer_character + SC_ANNOUNCE_CHARACTER);
        }
        break;
    case NEW_FIGHTER_LAST_CALL_TIME:
        if (same) {
            sound_play_announcer(f->announcer_character + SC_ANNOUNCE_CHARACTER);
        }
        break;
    }
    round_intro_step_fighter(f, game->scene_time);
    round_scene_skip_to(INTRO_FRAMES);
    if (game->scene_time >= INTRO_FRAMES) {
        game->round_number = g_round_saved_number;
        round_set_scene(SC_SCENE_READY);
    }
}

void round_call_cancel(void)
{
    g_round_call_time = -1;
}

/* The round call. */
#define ROUND_CALL_DELAY 4
#define ROUND_TITLE_Y 176.363637f
#define TEXT_DEPTH 2000.0002f
#define ROUND_FIGHT_TIME 60
#define ROUND_FIGHT_Y_WITH_TITLE 241.818182f
#define ROUND_FIGHT_Y 263.636364f
#define ROUND_CALL_FRAMES 120

void round_call_draw(void)
{
    char text[256];
    GameState *game;
    float z, x, w;

    if (g_round_call_time < 0) {
        return;
    }
    if (g_round_call_time > ROUND_CALL_DELAY) {
        switch (g_match.rule) {
        case SC_RULE_PRACTICE:
            sprintf(text, k_str_round_practice);
            break;
        case SC_RULE_MISSION:
            sprintf(text, k_str_round_mission_battle);
            break;
        default:
            if (g_match.sudden_death == 0) {
                if (g_is_final_round == 0) {
                    sprintf(text, k_fmt_round_battle_number, g_match.round_number);
                } else {
                    sprintf(text, k_str_round_final_battle);
                }
            } else {
                sprintf(text, k_str_round_sudden_death);
            }
            break;
        }
        text_printf_centered(SC_VIEW_CENTER_X, ROUND_TITLE_Y, k_fmt_round_title, 1.0f,
                             SC_COLOR_WHITE, 9, 0, TEXT_DEPTH, text);
    }
    if (g_round_call_time > ROUND_FIGHT_TIME) {
        float y;

        if (g_match.rule == SC_RULE_MISSION) {
            y = ROUND_FIGHT_Y_WITH_TITLE;
        } else {
            y = ROUND_FIGHT_Y;
        }
        text_printf_centered(SC_VIEW_CENTER_X, y, k_fmt_round_fight, 1.0f, 9, 0, TEXT_DEPTH);
    }
    if (++g_round_call_time >= ROUND_CALL_FRAMES) {
        g_round_call_time = -1;
    }
}

/* A match without end shows at most four wins. */
#define ENDLESS_ROUNDS 9999
#define ENDLESS_MAX_WINS 4

/* Times of the announcer's lines. */
#define READY_ROUND_TIME 8
#define READY_NUMBER_TIME 40
#define READY_LAST_NUMBER 10
#define READY_FIGHT_TIME 70
#define NAMES_CALL_CPU_TIME 26
#define NAMES_CALL_FIGHT_TIME 84
#define READY_LOOK_TIME 20 /* from here the fighters look at each other */
#define READY_FRAMES 100

/* The scene before a round: sets the round up on its first frame, has the announcer call it ("final round", the
 * number, "fight") and lets the fighters move after 100 frames. Practice and missions have a shorter call of their
 * own. */
void round_ready_step(void)
{
    Fighter *f;
    int call_round;
    int time;
    int next_scene;

    if (g_match.scene_time == 0) {
        if (g_match.round_number > 1) {
            screen_set_visible(1);
        }
        g_match.round_was_versus = g_match.is_versus;
        f = g_fighters;
        f->saved_control_type = f->control_type;
        f = &g_fighters[1];
        f->saved_control_type = f->control_type;
        if (g_match.rounds_to_win == ENDLESS_ROUNDS) {
            g_fighters[0].round_wins = g_fighters[0].round_wins > ENDLESS_MAX_WINS
                                           ? ENDLESS_MAX_WINS
                                           : g_fighters[0].round_wins;
            f = &g_fighters[1];
            f->round_wins = f->round_wins > ENDLESS_MAX_WINS ? ENDLESS_MAX_WINS : f->round_wins;
        }

        round_init();
        effect_kill_all();
        effect_reset_battle();
        sound_stop_effects();
        round_init();
        round_intro_reset();
        hud_show_info_panel();
        g_system.screen_visible = 1;
        g_fighters[0].pose_blend_delay = g_fighters[1].pose_blend_delay = 2;
        if (g_system.demo_kind == SC_DEMO_NONE) {
            g_camera_state.mode = SC_CAM_ROUND_INTRO;
        } else {
            g_camera_state.mode = SC_CAM_BATTLE;
        }
        if (g_system.demo_kind == SC_DEMO_NONE && g_skip_round_call) {
            g_round_call_time = 0;
        }
    } else {
        g_match.body_push_on = 1;
    }
    call_round = 1;
    switch (g_match.rule) {
    case SC_RULE_PRACTICE:
    case SC_RULE_MISSION:
        call_round = 0;
        break;
    }
    if (mission_is_enemy_wave_rule()) {
        call_round = 0;
    }
    time = g_match.scene_time;
    if (call_round) {
        switch (time) {
        case 1:
            g_is_final_round = 0;
            if (g_match.sudden_death) {
                sound_play_announcer(SC_ANNOUNCE_SUDDEN_DEATH);
            } else if (g_fighters[0].round_wins >= g_fighters[0].rounds_to_win - 1 &&
                       g_fighters[1].round_wins >= g_fighters[1].rounds_to_win - 1) {
                sound_play_announcer(SC_ANNOUNCE_FINAL_ROUND);
                g_is_final_round = 1;
            }
            break;
        case READY_ROUND_TIME:
            if (g_match.sudden_death == 0 && g_is_final_round == 0) {
                sound_play_announcer(SC_ANNOUNCE_ROUND);
            }
            break;
        case READY_NUMBER_TIME:
            if (g_match.sudden_death == 0 && g_is_final_round == 0) {
                time = g_match.round_number;
                if (time <= READY_LAST_NUMBER) {
                    sound_play_announcer(time);
                }
            }
            break;
        case READY_FIGHT_TIME:
            sound_play_announcer(SC_ANNOUNCE_FIGHT);
            break;
        }
    } else {
        switch (time) {
        case 0:
            sound_play_se(SC_SE_BANK_ANNOUNCER, SC_ANNOUNCE_VERSUS, 0, -1);
            break;
        case NAMES_CALL_CPU_TIME:
            sound_play_se(SC_SE_BANK_ANNOUNCER,
                          g_match.cpu_fighter->character.i_5C30 + SC_ANNOUNCE_CHARACTER, 0, -1);
            break;
        case NAMES_CALL_FIGHT_TIME:
            sound_play_se(SC_SE_BANK_ANNOUNCER, SC_ANNOUNCE_FIGHT, 0, -1);
            break;
        }
    }
    if (g_match.scene_time > READY_LOOK_TIME) {
        g_fighters[0].look_mode = g_fighters[1].look_mode = 1;
    }
    round_call_draw();
    if (g_match.scene_time >= READY_FRAMES) {
        switch (g_system.demo_kind) {
        case SC_DEMO_NONE:
            next_scene = 1;
            break;
        case SC_DEMO_BATTLE:
            next_scene = SC_SCENE_DEMO_FIGHT;
            break;
        case 2:
            next_scene = SC_SCENE_DEMO_KIND_2;
            break;
        }
        round_set_scene(next_scene);
        if (0) {
            g_fighters[0].rounds_since_entry = g_fighters[0].rounds_survived;
        } /* SHC regalloc barrier */
        g_fighters[0].input_enabled = g_fighters[1].input_enabled = 1;
        g_fighters[0].rounds_since_entry++;
        g_fighters[1].rounds_since_entry++;
        g_fighters[0].rounds_survived++;
        g_fighters[1].rounds_survived++;
        g_fighters[0].max_life = g_fighters[1].max_life = SC_MAX_LIFE;
        hud_show_info_panel();
    }
}

void round_fight_step(void)
{
    GameState *game;

    round_call_draw();
    game = &g_match;
    if (game->scene_time == 0) {
        if (g_system.replay_on && g_system.demo_kind == SC_DEMO_NONE) {
            game->replay_recording = 1;
        }
        game->body_push_on = 1;
    }
    game->round_time++;
    round_judge();
}

void round_goto_after_replay(void)
{
    GameState *game = &g_match;

    if (game->battle_outcome == SC_OUTCOME_MODE_CLEARED) {
        if (game->rule == SC_RULE_TIME_ATTACK) {
            round_set_scene(SC_SCENE_MODE_CLEAR);
        } else {
            round_set_scene(SC_SCENE_INFERNO_DEFEAT);
        }
        reward_set_play_points(1);
    } else {
        round_set_scene(SC_SCENE_RESULT);
    }
}

/* The introduction of a rival: both stand further apart. */
#define RIVAL_SPREAD 1.25f
#define RIVAL_MOVE_STAND 4
#define RIVAL_FREEZE_FRAMES 3
#define RIVAL_CAMERA_DISTANCE 1.4f
#define RIVAL_SHOT_PLAYER 16
#define RIVAL_SHOT_PLAYER_MITSURUGI 17
#define RIVAL_SHOT_CPU 18
#define RIVAL_SHOT_CPU_VS_VOLDO 19

/* Shows the player and a rival one after the other before their fight. How long depends on the pair: a special rival
 * has a longer entry in the setup table. Then the first round is made ready. */
void round_intro_rival_step(void)
{
    GameState *game = &g_match;
    Fighter *player = game->player_fighter;
    Fighter *cpu = game->cpu_fighter;
    RivalIntro *rec = (RivalIntro *)player->setup_row;
    int start;
    int end;
    int time_or_shot;
    int shot;

    player->input_enabled = cpu->input_enabled = 0;
    if (cpu->character.i_5C30 == ((RivalIntro *)player->setup_row)->rival) {
        start = rec->rival_start;
        end = rec->rival_length;
    } else {
        start = rec->default_start;
        end = rec->default_length;
    }
    end = end + start;
    switch (game->scene_time) {
    case 0:
        bgm_apply_fx_program(game->stage_base_index);
        hud_hide_info_panel();
        g_system_hud_on = 0;
        g_camera_previous_mode = -1;
        g_camera_blend_rate = 1.0f;
        round_intro_reset();
        stage_place_fighters(game->stage_base_index);
        player->pos.x *= RIVAL_SPREAD;
        player->pos.z *= RIVAL_SPREAD;
        cpu->pos.x *= RIVAL_SPREAD;
        cpu->pos.z *= RIVAL_SPREAD;
        fighter_force_move(player, RIVAL_MOVE_STAND);
        fighter_force_move(cpu, 0);
        g_round_scene_phase = 0;
        g_round_scene_phase_time = 0;
        break;
    }
    /* Phase 0 shows the player, phase 1 the rival. */
    switch (time_or_shot = g_round_scene_phase_time, g_round_scene_phase) {
    case 0:
        switch (time_or_shot) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            time_or_shot = RIVAL_SHOT_PLAYER;
            if (player->character.i_5C30 == SC_CHAR_MITSURUGI) {
                time_or_shot = RIVAL_SHOT_PLAYER_MITSURUGI;
            }
            camera_setup_pose_shot(time_or_shot, player->side);
            break;
        default:
            if (time_or_shot >= start) {
                g_round_scene_phase = 1;
                g_system_freeze_frames = RIVAL_FREEZE_FRAMES;
            }
            break;
        }
        break;
    case 1:
        switch (time_or_shot) {
        case 0:
            screen_set_visible(0);
            fighter_force_move(cpu, RIVAL_MOVE_STAND);
            subtitle_clear();
            break;
        case 2:
            time_or_shot = RIVAL_SHOT_CPU;
            if (player->character.i_5C30 == SC_CHAR_VOLDO) {
                time_or_shot = RIVAL_SHOT_CPU_VS_VOLDO;
            }
            camera_setup_pose_shot(time_or_shot, cpu->side);
            if (player->character.i_5C30 == SC_CHAR_IVY &&
                cpu->character.i_5C30 == SC_CHAR_CERVANTES) {
                *&g_camera_distance *= RIVAL_CAMERA_DISTANCE;
            }
            fighter_force_move(player, 0);
            stage_place_fighters(game->stage_base_index);
            player->pos.x *= RIVAL_SPREAD;
            player->pos.z *= RIVAL_SPREAD;
            pose_overlay_clear(player);
            cpu->pos.x *= RIVAL_SPREAD;
            cpu->pos.z *= RIVAL_SPREAD;
            pose_overlay_clear(cpu);
            break;
        case 3:
            screen_set_visible(1);
            break;
        }
        break;
    }
    if (0)
        screen_set_visible(1); /* SHC regalloc barrier */
    round_scene_skip_to(end);
    g_fighters[0].look_mode = g_fighters[1].look_mode = 0;
    if (game->scene_time >= end) {
        bgm_play(game->stage_base_index);
        screen_set_visible(1);
        screen_wipe_stop();
        round_set_scene(SC_SCENE_READY);
    }
}
