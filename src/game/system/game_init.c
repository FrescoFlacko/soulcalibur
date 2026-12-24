/* @unit 8c032d60-8c0332a0 @fill NOP:00 -round=zero -speed */
/* Start values of the options, the game state and the pads, at power-on and for a new session. */
#include "game/game_state.h"
#include "game/sc_ui_defs.h"

extern Fighter g_fighters[2];
extern System g_system;
extern GameState g_match;
extern Camera g_camera_state;
extern Model g_fighter_models[2];
extern int g_system_pads_swapped;
extern int g_mission_save;
extern int g_sound_test_active;
extern void sound_load_console_mode(void);
extern void option_reset_all(void);
extern void save_reset_records(void);
extern void mission_save_init(int *p);
extern void input_set_soft_reset_enabled(int n);
extern void syCfgGetLanguage(int *p);
extern int stage_count_data(void);
extern void *stage_get_data(int id);
extern void model_flip_pose_buffers(int n0, int n1);
extern void fighter_invalidate_loaded_files(Fighter *f);
extern void vibration_cancel(Fighter *f);
extern void match_init(int n);
extern void message_clear_all(void);
extern void caption_clear_all(void);
extern void kmSetAutoSortMode(int mode);
extern void sound_stop_everything(void);
extern void battle_exit_clear(void);
extern void screen_wipe_stop(void);
extern void fighter_clear_draw_flags(void);
extern void pause_reset(void);
extern void effect_reset_battle(void);
extern void camera_reset(void);
extern void mission_clear_effects(void);
extern int save_count_cleared_characters(void);
extern void fighter_clear_win_streak(Fighter *f);
extern void opponent_select_next(Fighter *f, int n);
extern void hud_hide_info_panel(void);
extern void game_time_set(void *p, int a, int b, int c);
extern void round_call_cancel(void);
extern void option_apply_all(void);
void game_reset_session(void);
void game_common_data_noop_stub(void);

void game_init_persistent_data(void)
{
    option_reset_all();
    sound_load_console_mode();
    save_reset_records();
    mission_save_init(&g_mission_save);
}

void game_set_default_options(void)
{
    Camera *cam;
    System *sys = &g_system;

    sys->build_type = 12;
    sys->unk_00F8 = 0;
    sys->background_color = 0xe4e1c0;
    sys->stage_on = 1;
    cam = &g_camera_state;
    cam->unk_0158 = 0;
    cam->unk_0154 = 0;
    cam->unk_014C = 0;
    sys->region = 1;
}

void game_init_state(void)
{
    register int i;
    int lang;
    register Fighter *fighter;

    g_system.attract_count = 0;
    g_system.sound_ready = (g_system.frame = 0);
    input_set_soft_reset_enabled(0);
    g_system.load_error = 0;
    g_system.exit_requested = 0;
    g_system.region = 1;
    syCfgGetLanguage(&lang);
    g_system.language = 1;
    g_system.unk_00F0 = 1;
    g_system.unk_01EC = 0;
    g_system.unk_0208 = 0;
    g_system.unk_01F8 = 0;
    g_match.stage_count = stage_count_data();
    g_match.stage_id = SC_STAGE_TAKAMATSU_CASTLE;
    g_match.current_stage = stage_get_data(1);
    fighter = g_fighters;
    for (i = 0; i < 2; i++, fighter++) {
        fighter->side = i;
        fighter->player_number = 1 + i;
        fighter->character = SC_CHAR_MITSURUGI;
        fighter->costume = 0;
        fighter->model = &g_fighter_models[i];
        model_flip_pose_buffers(i, 0);
        fighter->root_matrix = (fighter->last_root_matrix = &fighter->model->cur->root[1]);
        fighter->pose_matrices = (fighter->last_pose_matrices = (MtxPair *)fighter->model->cur);
        fighter->opponent_side = 1 - i;
        fighter->opponent = &g_fighters[fighter->opponent_side];
        if (i == 0)
            fighter->hud_text_x = 140.0f;
        else
            fighter->hud_text_x = 500.0f;
        fighter_invalidate_loaded_files(fighter);
        vibration_cancel(fighter);
    }
    game_reset_session();
    match_init(0);
    message_clear_all();
    caption_clear_all();
    g_match.skip_round_call = 1;
    g_system.build_type = 12;
    game_init_persistent_data();
}

void input_assign_pads(int swap)
{
    if (swap == 0) {
        g_match.pad[0] = g_fighters[0].gamepad_held;
        g_match.pad[1] = g_fighters[1].gamepad_held;
        g_system_pads_swapped = 0;
    } else {
        g_match.pad[0] = g_fighters[1].gamepad_held;
        g_match.pad[1] = g_fighters[0].gamepad_held;
        g_system_pads_swapped = 1;
    }
    g_match.pad[2] = (unsigned short *)&g_match.gamepad_held;
}

/* Puts the game back to the state in which no match is being played: stops all sound and effects, and clears the
 * match, both fighters, the drawing settings and the clocks. */
void game_reset_session(void)
{
    Fighter *fighter;
    GameState *match;
    Fighter *first_fighter;
    int i;

    kmSetAutoSortMode(1);
    sound_stop_everything();
    battle_exit_clear();
    screen_wipe_stop();
    fighter_clear_draw_flags();
    pause_reset();
    effect_reset_battle();
    camera_reset();
    input_assign_pads(0);
    mission_clear_effects();
    match = &g_match;
    match->pad[3] = (first_fighter = g_fighters)->gamepad_held;
    g_camera_state.unk_00AC = 0;
    match->rule = SC_RULE_NONE;
    match->scene = SC_SCENE_FIGHT;
    match->cleared_characters = (void *)save_count_cleared_characters();
    fighter = first_fighter;
    for (i = 0; i < 2; i++, fighter++) {
        fighter_invalidate_loaded_files(fighter);
        fighter->control_type = SC_CONTROL_CPU;
        fighter->continue_state = 0;
        fighter->join_locked = 0;
        fighter->style = -1;
        fighter->active = 0;
        fighter->unk_86B0 = 0;
        fighter->locked_style = (fighter->unk_86B4 = 0);
        fighter->mission_glow = 0;
        fighter->round_wins = 0;
        fighter->rounds_survived = (fighter->rounds_since_entry = 0);
        fighter_clear_win_streak(fighter);
        g_system.skin_override[i] = 0;
        g_system.fighter_alpha[i] = 0xff;
        g_system.fighter_shade[i] = 0;
        vibration_cancel(fighter);
        opponent_select_next(fighter, -1);
    }
    g_system.demo_kind = SC_DEMO_NONE;
    g_system.play_kind = SC_PLAY_ATTRACT;
    g_system.scene_brightness = (g_system.brightness = 1.0f);
    g_system.dim_level = 0.0f;
    g_system.pause_allowed = 0;
    g_system.active_fighters = 0;
    g_system.face_detail = 0;
    g_system.unk_0188 = 0;
    g_system.stage_draw_flags = 3;
    match->replay_recording = 0;
    match->stage_number = 0;
    match->inferno_side = -1;
    match->inferno_forced = 0;
    match->inferno_level = 0.0f;
    match->forced_boss_opponent = 0;
    hud_hide_info_panel();
    game_time_set(match->total_time, 0, 0, 0);
    game_time_set(match->saved_total_time, 0, 0, 0);
    round_call_cancel();
    g_sound_test_active = 0;
    if (g_system.settings_changed == 0)
        g_system.play_points = 0;
    option_apply_all();
}

void game_common_data_noop_stub(void)
{
}
