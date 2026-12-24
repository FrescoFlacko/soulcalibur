/* @unit 8c0269a0-8c0284c0 @fill NOP:00 -round=zero -speed */
/* The scenes after a round: result, mode clear, continue, game over and name entry. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern void screen_set_visible(int on);
extern void hud_set_start_prompt(int n);
extern void camera_update_continue_view(int t);
extern int text_printf_centered(float x, float y, char *fmt, ...);
extern void sound_play_announcer(int number);
extern void round_set_scene(int n);
extern void effect_set_pool_active(int n);
extern int fighter_pick_borrowed_style(Fighter *f, int n);
extern System g_system;
extern void fighter_count_active(void);
extern void hud_hide_info_panel(void);
extern void fade_start(int n0, int n1);
extern void inferno_light_detect(void);
extern void bgm_play(int n);
extern void effect_pool_init(void);
extern int g_name_entry_done_with_fighter;
extern Camera g_camera_state;
extern void fighter_reset_action_state(Fighter *f);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float angle);
extern void fighter_force_move(Fighter *f, int n);
extern void fighter_place_opponent_ahead(Fighter *f, float r);
extern int name_entry_init(Fighter *f);
extern int name_entry_update(Fighter *f, int on);
extern int g_system_hud_on;
extern int g_battle_exit_request;
extern void camera_ease_target(float x, float y, float z, float t);
extern void subtitle_clear(void);
extern void hud_draw_game_over(void);
extern void bgm_fade_out(int time);
extern void ranking_set_board(int n);
extern void mode_return_to_scene(int n);
extern void mode_change(int n);
extern void fighter_clear_style_lock(void);
extern void mode_set_return_mode(int n);
extern int stage_load_finish(void);
extern void bgm_stop(void);
extern void sound_stop_effects(void);
extern void file_queue_abort(void);
extern void effect_pool_disable(void);
extern void match_assign_sides(Fighter *p);
extern int g_system_play_kind;
extern int g_system_freeze_frames;
extern char k_fmt_continue_prompt[];
extern char k_fmt_continue_countdown[];
extern void camera_setup_continue_view(void);
extern void hud_draw_now_loading(void);
extern void bgm_toggle_pause(void);
extern void bgm_fade_in(int time);
void continue_start(Fighter *f);

extern void effect_reset_battle(void);
extern void ending_load_start(Fighter *p);
extern void ending_load_poll(void);
extern void ending_play_bgm(Fighter *p);
extern void effect_kill_all(void);
extern char k_str_you_win[];
extern void hud_draw_result_banner(char *p, int a, int b);
typedef struct {
    Fighter one, two;
} Pair;
extern Pair g_fighters;
extern int g_round_result_kind;
extern int g_round_result_keep_music;
extern int mission_can_offer_continue_bet(void), mission_result_update(int n);
extern char *strcpy(char *dst, char *src);
extern int sprintf(char *buf, char *fmt, ...);
extern void bgm_duck_volume(void), noop_stub_fighter_reset(int n), hud_show_info_panel(void);
extern int mission_is_enemy_wave_rule(void);
extern void fighter_ringout_reset(Fighter *f), fighter_snap_pose_to_position(Fighter *f),
    fighter_grant_life_bonus(Fighter *f);
extern int combat_get_finish_kind(Fighter *a, Fighter *b);
extern void camera_setup_pose_shot(int n, int who);
extern void round_scene_skip_to(int n), battle_exit_to_select(int n),
    battle_exit_to_mission_menu(int n), round_result_skip(int n), sound_stop_everything(void);
extern void face_set_expression(Fighter *f, int kind);
extern int mission_check_member_change(void), survival_next_is_regular(void),
    mode_leave_after_match(void), mode_leave_without_continue(void);
extern void fighter_restore_selection(Fighter *f), mission_notice_close(void),
    reward_set_play_points(int n);
extern void bgm_restore_volume(void), vibration_cancel(Fighter *f),
    fighter_commit_life_recovery(Fighter *f), round_init(void);
extern void mode_setup_next_opponent(void), fighter_load(int id, int a, int b, int c);
int round_leave_for_next_stage(void);
extern char k_str_mission_cleared[], k_str_giveup[], k_str_mission_failed[], k_str_draw[],
    k_fmt_character_wins[], k_str_you_lose[];
#define MIN_LT(a, b) ((a) < (b) ? (a) : (b))

/* Length of the result in frames, and when the announcer and the pictures start in a mission. */
#define MISSION_CLEAR_FRAMES 270
#define MISSION_CLEAR_TALK_TIME 150
#define MISSION_LONG_FRAMES 420
#define MISSION_LONG_TALK_TIME 270
#define MISSION_LAST_CLEAR_TIME 60
#define MISSION_CHANGE_FRAMES 120
#define RESULT_FRAMES 360
#define DRAW_FRAMES 240
#define MISSION_CLEAR_MUSIC 48
#define SIDE_GAVE_UP 6
#define MISSION_BANNER_Y (-60)
#define RESULT_DISTANCE 4.0f

/* The camera shot of the winner and the move of the loser depend on the life that the winner has left. */
#define MUCH_LIFE 150.0f
#define SOME_LIFE 50.0f
#define WINNER_SHOT_PERFECT 6
#define WINNER_SHOT_MUCH_LIFE 7
#define WINNER_SHOT_SOME_LIFE 8
#define WINNER_SHOT_LITTLE_LIFE 9
#define CPU_WINNER_SHOTS 10 /* the same shots without the turn to the fighter's side */
#define LOSER_MOVE_BEATEN 4096
#define LOSER_MOVE_SOME_LIFE 4097
#define RESULT_MOVE_STAND 4
#define RESULT_BLEND_DELAY 60

/* The view of the lying player after a loss. */
#define LOSS_PITCH (-0.08333333f) /* 30 degrees */
#define LOSS_YAW (-0.125f)
#define LOSS_TARGET_HEIGHT 0.3f
#define LOSS_YAW_STEP 0.0005f
#define LOSS_MIN_HEIGHT 0.59999999f
#define LOSS_EASE_RATE 0.04f

/* Order of the last frames. */
#define RESULT_SKIP_START 4
#define RESULT_FADE_FRAMES 120
#define RESULT_INPUT_OFF_TIME 8
#define EXPRESSION_BEATEN 8
#define START_PROMPT_OFF_FRAMES 16
#define LAST_STAGE_BEFORE_INFERNO 6
#define BOSS_CHANCE_LAST_STAGE 4
#define BOSS_CHANCE_MAX_LIFE 30.0f
#define SURVIVAL_WINS_PER_POINT 10
#define LOADING_TEXT_FRAMES 8
#define MUSIC_FADE_START 30
#define MUSIC_FADE_OUT_RATE 480
#define BLANK_SCREEN_FRAMES 3
#define MUSIC_FADE_IN_RATE 640
#define INFERNO_STAGE_NUMBER 7

/* The scene after a round: shows the result banner, poses winner and loser, and then decides where the match goes:
 * the next round, the next opponent, the continue screen, the ending or back to a menu. "limit" is the frame on which
 * that happens; a mission sets its own times. "won" is 1 or -1 for a cleared or failed mission and 0 otherwise;
 * "done" means that new fighters have to be loaded first. */
void round_result_step(void)
{
    Pair *pair = &g_fighters;
    GameState *game = &g_match;
    Fighter *f = &pair->one + game->winner_side;
    Fighter *opp = f->opponent;
    int last[2];
    char text[248];
    float sine, cosine;
    int done, won, banner_x;
    int number, time, limit;
    Fighter *volatile player;
    int stage;

    done = 0;
    won = 0;
    banner_x = 0;
    if (game->scene_time == 0) {
        g_round_result_kind = game->battle_outcome;
        g_round_result_keep_music = 0;
    }
    /* The banner and what the announcer says. */
    if (game->rule == SC_RULE_MISSION) {
        int kind = mission_result_update(mission_can_offer_continue_bet());

        limit = MISSION_CLEAR_FRAMES;
        time = MISSION_CLEAR_TALK_TIME;
        switch (kind) {
        case 0:
            limit = MISSION_LONG_FRAMES;
            time = MISSION_LONG_TALK_TIME;
            if (g_round_result_kind == SC_OUTCOME_NONE)
                goto normal;
            break;
        case 1:
            game->scene_time = MIN_LT(game->scene_time, MISSION_LAST_CLEAR_TIME);
            if (0)
                g_round_result_kind = 2; /* SHC regalloc barrier */
            goto cleared;
        case 2:
            g_round_result_kind = SC_OUTCOME_NONE;
            limit = MISSION_CHANGE_FRAMES;
            time = 0;
            bgm_stop();
            goto shown;
            break;
        case 3:
        cleared:
            g_round_result_kind = SC_OUTCOME_PLAYER_WON;
            break;
        }
        if (g_round_result_kind == SC_OUTCOME_PLAYER_WON) {
            strcpy(text, k_str_mission_cleared);
            number = SC_ANNOUNCE_YOU_WIN;
            won = 1;
            switch (game->scene_time) {
            case 0:
                bgm_stop();
                g_round_result_keep_music = 1;
                break;
            case 2:
                bgm_play(MISSION_CLEAR_MUSIC);
                break;
            }
        } else {
            if (game->player_side == SIDE_GAVE_UP)
                strcpy(text, k_str_giveup);
            else
                strcpy(text, k_str_mission_failed);
            number = SC_ANNOUNCE_YOU_LOSE;
            limit = RESULT_FRAMES;
            won = -1;
        }
        if (kind != 1)
            hud_draw_result_banner(text, 0, MISSION_BANNER_Y);
    } else {
    normal:
        if (game->winner_side == -1) {
            strcpy(text, k_str_draw);
            number = SC_ANNOUNCE_DRAW;
            limit = DRAW_FRAMES;
        } else {
            limit = RESULT_FRAMES;
            banner_x = 0;
            if (game->round_was_versus) {
                sprintf(text, k_fmt_character_wins, ((char **)f->profile)[1]);
            } else if (game->winner_side == game->player_side) {
                strcpy(text, k_str_you_win);
                number = SC_ANNOUNCE_YOU_WIN;
            } else {
                strcpy(text, k_str_you_lose);
                number = SC_ANNOUNCE_YOU_LOSE;
            }
        }
        hud_draw_result_banner(text, banner_x, 0);
    }
shown:
    if (game->scene_time == 0) {
        /* First frame: put winner and loser in their places and pick the camera shot. */
        int winner_shot;

        bgm_duck_volume();
        noop_stub_fighter_reset(0);
        noop_stub_fighter_reset(1);
        hud_show_info_panel();
        g_system_hud_on = 1;
        game->body_push_on = 1;
        if (game->winner_side != -1) {
            int loser_move;

            fighter_reset_action_state(f);
            fighter_reset_action_state(opp);
            effect_kill_all();
            effect_reset_battle();
            sound_stop_effects();
            if (game->round_was_versus)
                sound_play_announcer(SC_ANNOUNCE_VERSUS_WON);
            else
                sound_play_announcer(number);
            if (mission_is_enemy_wave_rule()) {
                game->cpu_fighter->active = 0;
            } else {
                float angle = game->fighter_angle;

                fsca((int)(angle * SC_ANGLE_UNITS), &sine, &cosine);
                fighter_ringout_reset(f);
                fighter_set_position(f, 0.0f, 0.0f, 0.0f, angle);
                f->input_enabled = 1;
                fighter_force_move(f, RESULT_MOVE_STAND);
                fighter_ringout_reset(opp);
                fighter_set_position(opp, sine * RESULT_DISTANCE, 0.0f, cosine * RESULT_DISTANCE,
                                     angle + 0.5f);
                fighter_snap_pose_to_position(opp);
            }
            switch (won) {
            case 0:
                if (f->life >= 240.0f) {
                    loser_move = LOSER_MOVE_BEATEN;
                    winner_shot = WINNER_SHOT_PERFECT;
                } else if (f->life >= MUCH_LIFE) {
                    loser_move = LOSER_MOVE_BEATEN;
                    winner_shot = WINNER_SHOT_MUCH_LIFE;
                } else if (f->life >= SOME_LIFE) {
                    loser_move = LOSER_MOVE_SOME_LIFE;
                    winner_shot = WINNER_SHOT_SOME_LIFE;
                } else {
                    loser_move = RESULT_MOVE_STAND;
                    winner_shot = WINNER_SHOT_LITTLE_LIFE;
                }
                switch (opp->defeat_kind) {
                case SC_DEFEAT_RING_OUT:
                    loser_move = LOSER_MOVE_BEATEN;
                    break;
                case SC_DEFEAT_TIME_UP:
                    loser_move = RESULT_MOVE_STAND;
                    break;
                case 2:
                    loser_move = LOSER_MOVE_BEATEN;
                    break;
                }
                break;
            case 1:
                winner_shot = WINNER_SHOT_MUCH_LIFE;
                loser_move = LOSER_MOVE_BEATEN;
                break;
            case -1:
                loser_move = RESULT_MOVE_STAND;
                break;
            }
            fighter_force_move(opp, loser_move);
            fighter_grant_life_bonus(f);
            if (game->is_versus == 0 && f->control_type == SC_CONTROL_CPU && won != 0)
                winner_shot += CPU_WINNER_SHOTS;
            f->pose_blend_delay = opp->pose_blend_delay = RESULT_BLEND_DELAY;
            f->pose_blend = opp->pose_blend = 0.0f;
            if (combat_get_finish_kind(f, opp) != -1)
                goto placed;
        } else {
            winner_shot = -1;
            sound_play_announcer(number);
        }
        if (won != -1) {
            camera_setup_pose_shot(winner_shot, game->winner_side);
        } else {
            Mtx *root = opp->root_matrix;

            f->active = 0;
            g_camera_state.mode = SC_CAM_FREE_LOOK;
            g_camera_state.distance = 2.0f;
            g_camera_state.pitch = LOSS_PITCH;
            g_camera_state.yaw = opp->angle + LOSS_YAW;
            g_camera_state.target_x = root->x;
            g_camera_state.target_y = LOSS_TARGET_HEIGHT;
            g_camera_state.target_z = root->z;
        }
    }
    if (won != -1) {
        if (game->scene_time == 2 && game->winner_side != -1) {
            int stage = combat_get_finish_kind(f, opp);

            if (stage != -1)
                camera_setup_pose_shot(stage, f->side);
        }
    } else {
        Mtx *root = opp->root_matrix;
        float low;

        if (mission_is_enemy_wave_rule() == 0)
            g_camera_state.yaw += LOSS_YAW_STEP;
        low = LOSS_MIN_HEIGHT;
        camera_ease_target(root->x, low > root->y ? low : root->y, root->z, LOSS_EASE_RATE);
    }
/* Let the player skip ahead, or leave a battle that has no next round. */
placed:
    if (game->scene_time > RESULT_SKIP_START) {
        if (0) {
            game->forced_boss_opponent = 1;
            game->forced_boss_opponent = 1;
            game->forced_boss_opponent = 1;
            game->forced_boss_opponent = 1;
        } /* SHC regalloc barrier */
        if (0)
            opp->active = 5; /* SHC regalloc barrier */
        if (0)
            f->active = 0; /* SHC regalloc barrier */
        if (0) {
            game->forced_boss_opponent = 0;
            game->is_versus = 0;
        } /* SHC regalloc barrier */
        if (game->winner_side != -1 && opp->control_type == SC_CONTROL_NONE)
            opp->control_type = SC_CONTROL_CPU;
        if (g_round_result_kind) {
            int stage;

            switch ((stage = limit - RESULT_FADE_FRAMES, game->rule)) {
            case SC_RULE_BATTLE_THEATER:
                round_scene_skip_to(stage);
                if (game->scene_time == stage) {
                    fade_start(SC_FADE_TO_BLACK, RESULT_FADE_FRAMES);
                    battle_exit_to_select(0);
                }
                break;
            case SC_RULE_MISSION:
                if (won != 1)
                    time = 0;
                if (game->scene_time > time)
                    round_scene_skip_to(stage);
                if (game->scene_time == stage) {
                    fade_start(SC_FADE_TO_BLACK, RESULT_FADE_FRAMES);
                    sound_stop_everything();
                    battle_exit_to_mission_menu(0);
                }
                break;
            default:
                round_result_skip(limit);
                break;
            }
        } else {
            round_result_skip(limit);
        }
    }
    if (game->scene_time > RESULT_INPUT_OFF_TIME)
        pair->one.input_enabled = pair->two.input_enabled = 0;
    if (game->winner_side != -1)
        face_set_expression(opp, EXPRESSION_BEATEN);
    if (game->scene_time >= limit - START_PROMPT_OFF_FRAMES)
        hud_set_start_prompt(-1);
    {
        /* What does each rule need before the next round? */
        int state = g_round_result_kind;
        int lost = state == SC_OUTCOME_NONE;
        Fighter *human;

        if (pair->one.borrowed_style_kind || pair->two.borrowed_style_kind)
            done = lost;
        if (0)
            done = lost; /* SHC regalloc barrier */
        human = game->player_fighter;
        switch (game->rule) {
        case SC_RULE_TEAM_BATTLE:
            done = lost;
            if (0)
                fighter_reset_action_state(human); /* SHC regalloc barrier */
            break;
        case SC_RULE_PRACTICE:
            done = 0;
            break;
        case SC_RULE_ARCADE: {
            stage = game->stage_number;

            if (state == SC_OUTCOME_PLAYER_WON && stage == LAST_STAGE_BEFORE_INFERNO)
                done = 1;
            if (game->is_versus == 0 && f == game->player_fighter &&
                game->forced_boss_opponent == 0) {
                int character;

                player = human;
                character = human->character.i_5C30;

                if (character != SC_CHAR_CERVANTES)
                    if (character != SC_CHAR_IVY)
                        if (stage >= 1)
                            if (stage <= BOSS_CHANCE_LAST_STAGE)
                                if (game->ai_difficulty >= 1)
                                    if (!(human->life > BOSS_CHANCE_MAX_LIFE))
                                        game->forced_boss_opponent = 1;
            }
        } break;
        case SC_RULE_MISSION:
            done = mission_check_member_change();
            switch (g_round_result_kind) {
            case SC_OUTCOME_PLAYER_WON:
            case SC_OUTCOME_PLAYER_LOST:
                if (game->scene_time >= limit) {
                    fighter_restore_selection(game->player_fighter);
                    mission_notice_close();
                    hud_hide_info_panel();
                    sound_stop_effects();
                    mode_change(SC_MODE_MISSION_INIT);
                    return;
                }
                done = 0;
                break;
            }
            break;
        case SC_RULE_SURVIVAL:
        case SC_RULE_EXTRA_SURVIVAL:
            game->stage_number = human->win_streak;
            reward_set_play_points(game->stage_number / SURVIVAL_WINS_PER_POINT);
            if (survival_next_is_regular())
                done = 1;
            break;
        }
    }
    /* New files are coming: show the loading text and stop music and effects just before the end. */
    if (done) {
        if (game->scene_time >= limit - LOADING_TEXT_FRAMES) {
            hud_draw_now_loading();

            g_camera_state.mode = SC_CAM_MANUAL;
        }
        if (g_round_result_keep_music == 0) {
            if (0)
                hud_set_start_prompt(stage); /* SHC regalloc barrier */
            if (game->scene_time == limit - MUSIC_FADE_START)
                bgm_fade_out(MUSIC_FADE_OUT_RATE);
            if (game->scene_time == limit - 2)
                bgm_toggle_pause();
        }
        if (game->scene_time == limit - BLANK_SCREEN_FRAMES) {
            screen_set_visible(0);
            effect_set_pool_active(0);
            file_queue_abort();
        }
    }
    /* Time is up: go on. */
    if (game->scene_time >= limit) {
        Fighter *first, *second;

        if (g_round_result_kind != SC_OUTCOME_PLAYER_LOST)
            effect_kill_all();
        bgm_restore_volume();
        vibration_cancel(first = &((Fighter(*)[2])pair)[0][0]);
        vibration_cancel(second = &pair->two);
        fighter_commit_life_recovery(first);
        fighter_commit_life_recovery(second);
        switch (game->rule) {
        case SC_RULE_SURVIVAL:
        case SC_RULE_EXTRA_SURVIVAL:
            if (survival_next_is_regular()) {
                g_round_result_kind = SC_OUTCOME_NONE;
                game->battle_outcome = SC_OUTCOME_NONE;
                pair->one.round_wins = pair->two.round_wins = 0;
                game->round_number = -1;
            }
            break;
        }
        switch (g_round_result_kind) {
        case SC_OUTCOME_NONE:
            game->round_number++;
            round_init();
            screen_set_visible(0);
            round_set_scene(SC_SCENE_READY);
            switch (game->rule) {
            case SC_RULE_MISSION:
                if (done == 0)
                    goto other;
            case SC_RULE_SURVIVAL:
            case SC_RULE_EXTRA_SURVIVAL:
            case SC_RULE_TEAM_BATTLE:
                last[0] = pair->one.character.i_5C30;
                last[1] = pair->two.character.i_5C30;
                mode_setup_next_opponent();
                if (game->rule != SC_RULE_MISSION)
                    fighter_clear_style_lock();
                fighter_pick_borrowed_style(first = &((Fighter(*)[2])pair)[0][0], 0);
                second = &pair->two;
                fighter_pick_borrowed_style(second, 0);
                fighter_load(0, first->character.i_5C30, first->costume, 0);
                fighter_load(1, second->character.i_5C30, second->costume, 0);
                if (first->rounds_since_entry == 0 && second->rounds_since_entry == 0) {
                    round_set_scene(SC_SCENE_INTRO_BOTH);
                    screen_set_visible(1);
                } else if (pair->one.rounds_since_entry == 0 || pair->two.rounds_since_entry == 0) {
                    round_set_scene(SC_SCENE_INTRO_NEW_FIGHTER);
                }
                g_battle_exit_request = 1;
                break;
            default:
            other:
                if (game->rule != SC_RULE_MISSION)
                    fighter_clear_style_lock();
                g_battle_exit_request = fighter_pick_borrowed_style(&pair->one, 1) |
                                        fighter_pick_borrowed_style(&pair->two, 1);
                break;
            }
            if (g_battle_exit_request == 0)
                return;
            effect_set_pool_active(1);
            bgm_play(game->stage_base_index);
            bgm_fade_out(0);
            bgm_fade_in(MUSIC_FADE_IN_RATE);
            if (0)
                ; /* SHC regalloc barrier */
            return;
        case SC_OUTCOME_PLAYER_WON:
            if (mode_leave_after_match())
                return;
            pair->one.unk_5CEC = pair->two.unk_5CEC = 0;
            switch (game->rule) {
            case SC_RULE_SURVIVAL:
            case SC_RULE_EXTRA_SURVIVAL:
                round_leave_for_next_stage();
                break;
            case SC_RULE_TIME_ATTACK:
            default:
                game->stage_number++;
                round_leave_for_next_stage();
                break;
            case SC_RULE_ARCADE:
                game->stage_number++;
                if (game->stage_number != INFERNO_STAGE_NUMBER) {
                    round_leave_for_next_stage();
                    return;
                }
                round_set_scene(SC_SCENE_INTRO_INFERNO);
                return;
            }
            break;
        case SC_OUTCOME_VERSUS_DECIDED:
            if (mode_leave_after_match())
                return;
            if (game->continue_disabled) {
                round_set_scene(SC_SCENE_GAME_OVER);
                break;
            }
            fighter_clear_style_lock();
            mode_change(SC_MODE_DATA_READ_INIT);
            mode_set_return_mode(SC_MODE_GAME_INIT);
            mode_setup_next_opponent();
            effect_pool_disable();
            bgm_stop();
            file_queue_abort();
            screen_set_visible(0);
            g_system_hud_on = 0;
            hud_hide_info_panel();
            return;

            if (0)
                screen_set_visible(0); /* SHC regalloc barrier */
        case SC_OUTCOME_PLAYER_LOST: {
            Fighter *w = game->player_fighter;

            if (mode_leave_without_continue())
                return;
            if (game->rule == SC_RULE_TIME_ATTACK)
                w->opponent->join_locked = 1;
            w->continue_state = 1;
        }
            round_set_scene(SC_SCENE_CONTINUE);
            break;
        }
    }
    if (g_system.mode == SC_MODE_GAME)
        ;
}

/* The defeat of Inferno. */
#define INFERNO_X (-3.0f)
#define INFERNO_Y 2.0f
#define INFERNO_GLOW 0.2f
#define CLEAR_START_PITCH (-0.125f)
#define CLEAR_START_DISTANCE 10.0f
#define CLEAR_TARGET_HEIGHT 1.4f
#define CLEAR_DISTANCE 1.4f
#define CLEAR_EASE_RATE 0.0156f
#define CLEAR_YAW_STEP 0.00048828125f
#define CLEAR_MIN_HEIGHT 0.59999999f
#define CLEAR_FADE_TIME 210
#define CLEAR_FADE_FRAMES 90
#define CLEAR_END_TIME 300

/* The scene after the last fight is won: the winner poses alone while the camera closes in, and the ending is loaded
 * behind it. It leads to the ending, or to the results in time attack. */
void mode_clear_step(void)
{
    GameState *game = &g_match;
    Fighter *f = game->player_fighter;
    Fighter *opp = f->opponent;
    Camera *cam = &g_camera_state;
    Mtx *root;
    int rule;
    float low;
    float y;

    if (game->scene_time == 0) {
        fighter_reset_action_state(&g_fighters.one);
        fighter_reset_action_state(&g_fighters.two);
        game->body_push_on = 0;
        hud_hide_info_panel();
        g_system_hud_on = 0;
        opp->active = 0;
        opp->character.i_5C30 = SC_CHAR_MITSURUGI;
        fighter_set_position(opp, INFERNO_X, INFERNO_Y, 1.0f, 0.0f);
        game->inferno_level = INFERNO_GLOW;
        fighter_count_active();
        fighter_set_position(f, 0.0f, 0.0f, 0.0f, 0.0f);
        fighter_force_move(f, RESULT_MOVE_STAND);
        f->pose_blend_delay = RESULT_BLEND_DELAY;
        f->pose_blend = 0.0f;
        effect_kill_all();
        effect_pool_disable();
        effect_reset_battle();
        sound_stop_effects();
        cam->mode = SC_CAM_FREE_LOOK;
        cam->yaw = 0.0f;
        cam->pitch = CLEAR_START_PITCH;
        cam->distance = CLEAR_START_DISTANCE;
        cam->target_x = 0.0f;
        cam->target_z = 0.0f;
        cam->target_y = CLEAR_TARGET_HEIGHT;
    }
    cam->distance -= (cam->distance - CLEAR_DISTANCE) * CLEAR_EASE_RATE;
    cam->pitch -= (cam->pitch - 0.0f) * CLEAR_EASE_RATE;
    if (f->character.i_5C30 == SC_CHAR_SOPHITIA)
        cam->yaw += CLEAR_YAW_STEP;
    low = CLEAR_MIN_HEIGHT;
    root = f->last_root_matrix;
    camera_ease_target(root->x, low > root->y ? low : root->y, root->z, CLEAR_EASE_RATE);
    hud_draw_result_banner(k_str_you_win, 0, 0);
    rule = game->rule;
    switch (game->scene_time) {
    case 0:
        sound_play_announcer(SC_ANNOUNCE_YOU_WIN);
        if (game->rule == SC_RULE_ARCADE)
            ending_load_start(f);
        break;
    default:
        if (rule == SC_RULE_ARCADE)
            ending_load_poll();
        break;
    case CLEAR_FADE_TIME:
        if (rule == SC_RULE_ARCADE)
            ending_play_bgm(f);
        fade_start(SC_FADE_TO_WHITE, CLEAR_FADE_FRAMES);
        break;
    case CLEAR_END_TIME:
        subtitle_clear();
        if (game->rule == SC_RULE_TIME_ATTACK) {
            file_queue_abort();
            mode_change(SC_MODE_RESULT_INIT);
        } else
            mode_change(SC_MODE_ENDING_INIT);
        break;
    }
}

/* The continue screen. Its timer counts down from ten in hundredths. */
#define CONTINUE_PROMPT_Y 229.09089f
#define CONTINUE_NUMBER_Y 294.54544f
#define TEXT_DEPTH 2000.0002f
#define CONTINUE_COUNT_UNITS 100
#define CONTINUE_CAN_HURRY_BELOW 8 /* the attack buttons skip to the next number */
#define CONTINUE_SKIP_START 4
#define RELOAD_FREEZE_FRAMES 4
#define RELOAD_MUSIC_FADE_IN 0x280

void continue_step(void)
{
    GameState *game = &g_match;
    Fighter *f = &g_fighters.one + game->continue_side;
    int old, number;

    g_system_play_kind = SC_PLAY_MATCH_OVER;
    subtitle_clear();
    if (game->scene_time == 0) {
        hud_hide_info_panel();
        screen_set_visible(1);
        continue_start(f);
        f->opponent->join_locked = 1;
        f->join_locked = 0;
        hud_set_start_prompt(1);
        camera_setup_continue_view();
    }
    camera_update_continue_view(0);
    if (f->continue_state != -1) {
        text_printf_centered(SC_VIEW_CENTER_X, CONTINUE_PROMPT_Y, k_fmt_continue_prompt, 1.0f,
                             SC_COLOR_YELLOW, TEXT_DEPTH);
        old = f->continue_timer / CONTINUE_COUNT_UNITS;
        f->continue_timer--;
        number = f->continue_timer / CONTINUE_COUNT_UNITS;
        if (number < CONTINUE_CAN_HURRY_BELOW && (f->buttons_pressed.i_7890 & SC_BTN_ATTACKS)) {
            f->continue_timer = number * CONTINUE_COUNT_UNITS - 1;
            number--;
        }
        if (number < 0) {
            round_set_scene(SC_SCENE_GAME_OVER);
            return;
        } else if (number != old)
            sound_play_announcer(number);
        text_printf_centered(SC_VIEW_CENTER_X, CONTINUE_NUMBER_Y, k_fmt_continue_countdown,
                             SC_COLOR_YELLOW, number);
        if (game->scene_time > CONTINUE_SKIP_START)
            hud_set_start_prompt(1);
    }
}

void round_reload_fighters_step(void)
{
    GameState *game;

    hud_draw_now_loading();
    game = &g_match;
    switch (game->scene_time) {
    case 0:
        g_system_freeze_frames = RELOAD_FREEZE_FRAMES;
        break;
    case 3:
        screen_set_visible(0);
        break;
    case 5:
        effect_set_pool_active(0);
        file_queue_abort();
        bgm_toggle_pause();
        break;
    case 7:
        fighter_pick_borrowed_style(&g_fighters.one, 1);
        fighter_pick_borrowed_style(&g_fighters.two, 1);
        screen_set_visible(1);
        effect_set_pool_active(1);
        bgm_play(game->stage_base_index);
        bgm_fade_out(0);
        bgm_fade_in(RELOAD_MUSIC_FADE_IN);
        round_set_scene(game->saved_scene);
        break;
    }
}

/* Name entry. */
#define FAR_AWAY 200.0f /* the opponent is moved out of sight */
#define NAME_ENTRY_DISTANCE 3.0f
#define NAME_ENTRY_PITCH (-0.007f)
#define NAME_ENTRY_TARGET_HEIGHT 1.1f
#define NAME_ENTRY_FADE_FRAMES 30
#define NAME_ENTRY_MUSIC 35

/* The name entry after an arcade, survival, or time attack run. The fighter stands alone on the stage and swings its weapon to
 * choose; only the three attack buttons get through to it. */
void name_entry_step(void)
{
    int attacked;
    Fighter *f = g_match.player_fighter;
    Fighter *opp = f->opponent;
    System *sys;
    Camera *cam;
    int key, hit;

    attacked = 0;
    if (g_match.scene_time == 0) {
        opp->active = 0;
        fighter_count_active();
        inferno_light_detect();
        effect_pool_init();
        fighter_reset_action_state(f);
        fighter_set_position(f, 0.0f, 0.0f, 0.0f, 0.0f);
        fighter_force_move(f, 0);
        fighter_place_opponent_ahead(f, FAR_AWAY);
        hud_hide_info_panel();
        sys = &g_system;
        cam = &g_camera_state;
        sys->screen_visible = 1;
        cam->mode = SC_CAM_FREE_LOOK;
        cam->distance = NAME_ENTRY_DISTANCE;
        cam->yaw = 0.0f;
        cam->pitch = NAME_ENTRY_PITCH;
        cam->ease_rate = 1.0f;
        cam->target_x = 0.0f;
        cam->target_z = 0.0f;
        cam->target_y = NAME_ENTRY_TARGET_HEIGHT;
        sys->face_detail = 1;
        sys->unk_0188 = 1;
        fade_start(SC_FADE_FROM_BLACK, NAME_ENTRY_FADE_FRAMES);
        screen_set_visible(1);
        if (name_entry_init(f)) {
            f->input_enabled = 0;
            round_set_scene(SC_SCENE_GAME_OVER);
            g_name_entry_done_with_fighter = 0;
            return;
        }
        f->defeat_kind = SC_DEFEAT_NONE;
        f->life = SC_MAX_LIFE;
        g_name_entry_done_with_fighter = 1;
        bgm_play(NAME_ENTRY_MUSIC);
    }
    key = f->buttons_pressed.i_7890;
    hit = 0;
    f->input_enabled = 1;
    f->buttons_held.i_7888 = hit;
    f->stick.i_7898 = hit;
    f->next_move = -1;
    f->look_mode = 1;
    if (f->move_number == 0) {
        if (key & SC_BTN_HORIZONTAL)
            hit = SC_BTN_HORIZONTAL;
        if (key & SC_BTN_VERTICAL)
            hit = SC_BTN_VERTICAL;
        if (key & SC_BTN_KICK)
            hit = SC_BTN_KICK;
    }
    f->buttons_pressed.i_7890 = hit;
    if (hit)
        attacked = 1;
    f->homing_enabled = 0;
    g_match.body_push_on = 0;
    opp = f->opponent;
    opp->incoming_attack_phase = SC_ATTACK_IDLE;
    opp->ringout_phase = SC_RINGOUT_TEETERING;
    opp->contact_bone = 0;
    opp->ring_edge_mode = 0;
    if (name_entry_update(f, attacked)) {
        f->input_enabled = 0;
        round_set_scene(SC_SCENE_GAME_OVER);
    }
}

#pragma inline(look)
static void look(Fighter *f, float rate, float low)
{
    Mtx *p = f->last_root_matrix;

    camera_ease_target(p->x, low > p->y ? low : p->y, p->z, rate);
}

/* The game over scene. */
#define GAME_OVER_LOOK_DOWN 0.1f
#define GAME_OVER_LOOK_HEIGHT 0.6f
#define GAME_OVER_LONG_FRAMES 360
#define GAME_OVER_FRAMES 240
#define GAME_OVER_LAST_FRAMES 120 /* Start skips to these */
#define GAME_OVER_DIM_FRAMES 90.0f
#define GAME_OVER_FADE_FRAMES 30
#define BOARD_TIME_ATTACK 3
#define CONTINUE_TIMER_START 1000

/* The game over screen: the announcer, the banner and the fade, then on to the ranking board of the rule. After a
 * name entry the fighter stays under the player's control, with the attack buttons moved to the direction bits. */
void game_over_step(void)
{
    GameState *game = &g_match;
    int skip = 0;
    int limit;
    int board;
    float dim_time;
    Camera *cam = &g_camera_state;
    Fighter *f = game->player_fighter;

    switch (game->rule) {
    case SC_RULE_ARCADE:
    case SC_RULE_TIME_ATTACK:
        if (game->battle_outcome == SC_OUTCOME_MODE_CLEARED)
            skip = 1;
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL: {
        skip = g_name_entry_done_with_fighter;
        look(f, GAME_OVER_LOOK_DOWN, GAME_OVER_LOOK_HEIGHT);
    } break;
    case SC_RULE_TEAM_BATTLE:
        g_fighters.two.active = 0;
        g_fighters.one.active = 0;
        cam->mode = SC_CAM_MANUAL;
        break;
    }
    limit = skip ? GAME_OVER_LONG_FRAMES : GAME_OVER_FRAMES;
    if (game->scene_time < limit - GAME_OVER_LAST_FRAMES &&
        (game->gamepad_pressed.w_0016 & SC_PAD_START))
        game->scene_time = limit - GAME_OVER_LAST_FRAMES;
    if (game->scene_time == 0) {
        sound_play_announcer(SC_ANNOUNCE_GAME_OVER);
        g_fighters.two.join_locked = 1;
        g_fighters.one.join_locked = 1;
        hud_set_start_prompt(-1);
        effect_pool_init();
        subtitle_clear();
        hud_hide_info_panel();
        g_system_hud_on = 0;
    }
    hud_draw_game_over();
    dim_time = game->scene_time - limit + GAME_OVER_LAST_FRAMES;
    if (game->stage_id != SC_STAGE_CHAOS) {
        g_fighters.one.dim_level = g_fighters.two.dim_level =
            0.0f > dim_time / GAME_OVER_DIM_FRAMES ? 0.0f : dim_time / GAME_OVER_DIM_FRAMES;
    }
    if (game->scene_time == limit - GAME_OVER_FADE_FRAMES) {
        fade_start(SC_FADE_TO_BLACK, GAME_OVER_FADE_FRAMES);
        bgm_fade_out(MUSIC_FADE_OUT_RATE);
    }
    if (game->scene_time >= limit) {
        switch (game->rule) {
        default:
            board = 2;
            break;
        case SC_RULE_TIME_ATTACK:
            board = BOARD_TIME_ATTACK;
            break;
        case SC_RULE_SURVIVAL:
            board = 0;
            break;
        case SC_RULE_EXTRA_SURVIVAL:
            board = 1;
            break;
        }
        ranking_set_board(board);
        mode_return_to_scene(SC_MODE_RANKING_INIT);
        g_fighters.one.dim_level = g_fighters.two.dim_level = 0.0f;
        mode_change(SC_MODE_RELEASE_INIT);
        g_battle_exit_request = 1;
    }
    if (skip == 0)
        camera_update_continue_view(game->scene_time);
    else {
        Fighter *opp;
        register Mtx *root;
        float x, z;
        unsigned int held;

        f = game->player_fighter;
        opp = f->opponent;
        f->input_enabled = 1;
        f->pose_blend_delay = 0;
        opp->ring_edge_mode = 0;
        fighter_place_opponent_ahead(f, FAR_AWAY);
        held = f->buttons_held.u_7888;
        f->buttons_held.u_7888 &= ~SC_PAD_DIRECTIONS;
        f->buttons_held.u_7888 |= held >> 2 & SC_PAD_LEFT_RIGHT;
        f->buttons_held.u_7888 |= held << 1 & SC_PAD_DOWN;
        f->buttons_held.u_7888 |= held << 3 & SC_PAD_UP;
        root = f->last_root_matrix;
        x = root->x;
        z = root->z;
        cam->distance += (2.0f - cam->distance) * 128 / 4096;
        camera_ease_target(x, cam->target_y, z, 0.125f);
    }
}

int round_leave_for_next_stage(void)
{
    fighter_clear_style_lock();
    mode_change(SC_MODE_DATA_READ_INIT);
    mode_set_return_mode(SC_MODE_GAME_INIT);
    screen_set_visible(0);
    g_system_hud_on = 0;
    hud_hide_info_panel();
    sound_stop_effects();
    bgm_stop();
    file_queue_abort();
    effect_pool_disable();
    return g_battle_exit_request = 1;
}

void name_entry_start(void)
{
    if (stage_load_finish()) {
        mode_change(SC_MODE_GAME);
        round_set_scene(SC_SCENE_NAME_ENTRY);
        fade_start(SC_FADE_FROM_BLACK, NAME_ENTRY_FADE_FRAMES);
    }
}

void continue_start(Fighter *f)
{
    Fighter *opp;

    f->continue_state = 1;
    f->continue_timer = CONTINUE_TIMER_START;
    g_match.continue_side = f->side;
    opp = f->opponent;
    switch (opp->continue_state) {
    case -1:
    case 1:
        opp->continue_state = 0;
        break;
    }
    if (g_match.scene == SC_SCENE_CONTINUE)
        f->control_type = SC_CONTROL_CPU;
    else
        f->control_type = SC_CONTROL_NONE;
    match_assign_sides(f);
}

void noop_stub_continue(void)
{
}
