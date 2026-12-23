/* @unit 8c033b00-8c034e00 @fill 00 -round=zero -speed */
#include "game/game_state.h"

extern Copy *g_current_stage;
extern Fighter *g_main_player;
extern Fighter g_fighters[2];
extern GameState g_match;
extern KeySet g_stage_light_sets[];
extern Model g_fighter_models[2];
extern System g_system;
extern char *g_hud_start_prompt_texts[];
extern char k_fmt_start_prompt[];
extern float g_start_prompt_text;
extern int g_system_return_mode;
extern int g_system_prev_mode;
extern int g_system_play_kind;
extern int g_system_demo_kind;
extern int g_system_paused;
extern int g_system_pause_allowed;
extern int g_match_rule;
extern int g_match_scene;
extern struct { char unk_00000[0x7AFE0]; int effect_pool[1]; } *g_work_ram;
extern int *g_effect_pool;
extern unsigned char g_start_prompt_texts[];
extern float mode_time_get_ramp(int time, int len);
extern int effect_set_pool_active(int n);
extern int ending_load_poll(void);
extern int input_check_soft_reset(int n);
extern int mode_gameover_run(void);
extern int demo_battle_run(void);
extern int enbu_load(void);
extern int enbu_update(void);
extern int stage_get_character_home(int n);
extern int mode_dataread_run(void);
extern int ending_update(void);
extern int input_get_player_port(int n);
extern int archive_read_file(int a, int b, int c, int size, int d, int *done);
extern int option_menu_update(void);
extern int ranking_update(void);
extern int select_update(void);
extern int results_update(void);
extern int name_entry_init(Fighter *f);
extern void *archive_get_entry(int size, int type);
extern void *save_count_cleared_characters(void);
extern void fighter_clear_win_streak(Fighter *f);
extern void fighter_save_selection(Fighter *f);
extern void fighter_clear_character_history(Fighter *f);
extern void game_time_set(void *p, int a, int b, int c);
extern void screen_wipe_stop(void);
extern void screen_set_visible(int n);
extern void sound_stop_everything(void);
extern void hud_hide_info_panel(void);
extern void ending_load_start(Fighter *f);
extern void ending_play_bgm(Fighter *f);
extern void input_set_active_pad(Fighter *f);
extern void mode_return_to_scene(int n);
extern void stage_light_update(void *p);
extern void color_clamp_reset(void);
extern void fade_start(int n0, int n1);
extern void fade_set_level(int kind, float x);
extern void battle_start(void);
extern void battle_update(void);
extern void match_init(int n);
extern void match_assign_sides(void);
extern void round_set_scene(int n);
extern void name_entry_start(void);
extern void fighter_clear_skin_overrides(void);
extern void fighter_invalidate_loaded_files(Fighter *p);
extern void fighter_reset_file_sources(int n);
extern void mode_change(int n);
extern void mode_set_return_mode(int n);
extern void pause_menu_close(void);
extern void pause_setup_battle_menu(void);
extern void pause_setup_select_menu(void);
extern void game_reset_session(void);
extern void mode_change_to_attract(void);
extern void menu_prepare_title(void);
extern void mode_gameover_start(void);
extern void demo_battle_start(void);
extern void enbu_reset_view(void);
extern void enbu_watch_update(void);
extern void enbu_set_costume(int n);
extern void enbu_set_character(int who);
extern void profile_play_stage_music(void);
extern void stage_load_start(int n);
extern void stage_load_finish(void);
extern void stage_update_wind(int n);
extern void mode_dataread_start(void);
extern void select_load_data_start(void *at);
extern void render_clear_scene(void);
extern void ending_load_script(int n);
extern void input_poll_peripherals(void);
extern void input_update_players(void);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void scroll_draw(void);
extern void scroll_load_image(int a, int b, int adr, void *p);
extern void opponent_select_next(Fighter *f, int n);
extern void bgm_stop(void);
extern void sound_play_se(int a, int b, int c, int d);
extern void file_queue_abort(void);
extern void option_menu_open(void);
extern void vibration_stop_motor(Fighter *f);
extern void effect_pool_disable(void);
extern void camera_reset(void);
extern void ranking_init(void);
extern void select_init(int n);
extern void results_init(void);
extern void pdExecPeripheralServer(void);
extern void kmSetAutoSortMode(int n);
#define SET_SYS_MODE(n) { int mode = (n); sys->start_prompt = mode; g_start_prompt_text = g_start_prompt_texts[mode]; }
#define SET_MODE(n) { int mode = (n); g_system.start_prompt = mode; g_start_prompt_text = g_start_prompt_texts[mode]; }
#define ALIGN32(n) (((n) + 31) & ~31)

void hud_set_start_prompt(int n);
int input_check_start_join(void);
void hud_setup_start_prompt(void);
void mode_challenger_join_battle(Fighter *f);
void mode_player_join(Fighter *f);
void mode_chrsele_init(void);

void mode_chrsele_update(void);

void mode_dataread_init(void);

void mode_chrsele_init(void)
{
    bgm_stop();
    vibration_stop_motor(&g_fighters[0]);
    vibration_stop_motor(&g_fighters[1]);
    color_clamp_reset();
    screen_set_visible(1);
    hud_hide_info_panel();
    if (g_system.mode_time < 4) return; {
        camera_reset();
        hud_setup_start_prompt();
        select_init(g_system.select_load_buffer);
        if (g_match.stage_number == -1) {
            fighter_invalidate_loaded_files(&g_fighters[0]);
            fighter_reset_file_sources(0);
            fighter_invalidate_loaded_files(&g_fighters[1]);
            fighter_reset_file_sources(1);
            g_match.stage_number = 0;
            fighter_clear_skin_overrides();
        }
        if (g_match.is_versus)
            g_fighters[0].locked_style = g_fighters[1].locked_style = 0;
        pause_setup_select_menu();
        g_system.pause_allowed = 0;
        mode_change(15);
    }
}

void mode_chrsele_update(void)
{
    if (select_update()) {
        match_assign_sides();
        fighter_save_selection(&g_fighters[0]);
        fighter_save_selection(&g_fighters[1]);
        switch (g_match_rule) {
        case 2:
            hud_set_start_prompt(-1);
            mode_change(16);
            mode_set_return_mode(0);
            break;
        case 11:
            if (g_fighters[0].character == 19)
                g_fighters[0].character = 21;
            enbu_set_character(g_fighters[0].character);
            enbu_set_costume(g_fighters[0].costume);
            g_fighters[0].control_type = 0;
            g_fighters[1].control_type = 1;
            g_fighters[0].join_locked = g_fighters[1].join_locked = 1;
            enbu_reset_view();
            mode_change(44);
            break;
        case 12:
            g_fighters[0].control_type = g_fighters[1].control_type = 1;
            hud_set_start_prompt(-1);
            g_fighters[0].join_locked = g_fighters[1].join_locked = 0;
        default:
            mode_change(16);
            mode_set_return_mode(0);
            break;
        case 13:
            g_fighters[0].control_type = 0;
            g_fighters[1].control_type = 1;
            g_fighters[0].join_locked = g_fighters[1].join_locked = 0;
            mode_change(44);
            break;
        case 15:
            mode_change(46);
            break;
        case 14:
            ending_load_start(g_main_player);
            if (0) g_fighters[0].character = 1; /* SHC regalloc barrier */
            if (0) mode_change(0);
            mode_change(42);
            break;
        case 8:
            fighter_clear_skin_overrides();
            if (g_fighters[0].costume & 0x80000000)
                g_system.skin_override[0] = 1;
            g_fighters[0].costume &= 0x7fffffff;
            if (g_fighters[1].costume & 0x80000000)
                g_system.skin_override[1] = 1;
            g_fighters[1].costume &= 0x7fffffff;
            mode_change(62);
            break;
        }
    }
}

void mode_dataread_init(void)
{
    hud_set_start_prompt(-1);
    mode_dataread_start();
    mode_change(17);
}

void mode_dataread_update(void)
{
    if (mode_dataread_run())
        mode_change(g_system_return_mode);
}

void mode_game_init(void)
{
    g_system_play_kind = 1;
    hud_setup_start_prompt();
    g_system_demo_kind = 0;
    battle_start();
    pause_setup_battle_menu();
    mode_change(1);
}

void mode_game_update(void)
{
    battle_update();
}

void mode_result_init(void)
{

    hud_hide_info_panel();
    effect_set_pool_active(0);
    sound_stop_everything();
    hud_set_start_prompt(-1);
    screen_set_visible(1);
    fade_start(1, 30);
    mode_change(39);
    results_init();
    if (!name_entry_init(g_match.player_fighter)) {
        if (g_match.rule == 7) stage_load_start(g_match.stage_id);
        else stage_load_start(stage_get_character_home(g_match.player_fighter->character));
    } else
        stage_load_start(g_match.stage_id);
}

void mode_result_update(void)
{
    int r = results_update();
    float t = mode_time_get_ramp(18000, 60);

    if (t == 0.0f && r == 1)
        g_system.mode_time = 17940;
    fade_set_level(6, t);
    if (!(1.0f > t)) {
        switch (g_match.rule) {
        default:
            name_entry_start();
            break;
        case 7:
            name_entry_start();
            round_set_scene(3);
            break;
        }
    }
}

void mode_gameover_init(void)
{
    mode_gameover_start();
    mode_change(13);
}

void mode_gameover_update(void)
{
    if (mode_gameover_run())
        mode_return_to_scene(8);
}

void mode_demo_init(void)
{
    g_system.demo_kind = 1;
    SET_MODE(1);
    demo_battle_start();
    mode_change(21);
}

void mode_demo_update(void)
{
    if (demo_battle_run()) {
        sound_stop_everything();
        mode_change(24);
    }
}

void mode_enbu_init(void)
{
    SET_MODE(2);
    fighter_invalidate_loaded_files(&g_fighters[0]);
    fighter_invalidate_loaded_files(&g_fighters[1]);
    if (enbu_load())
        mode_change(23);
}

void mode_enbu_update(void)
{
    if (enbu_update()) {
        menu_prepare_title();
        mode_change(8);
    }
}

void mode_enbuwatch_init(void)
{
    System *sys = &g_system;

    SET_SYS_MODE(-1);
    fighter_invalidate_loaded_files(&g_fighters[0]);
    fighter_invalidate_loaded_files(&g_fighters[1]);
    pause_setup_battle_menu();
    sys->pause_allowed = 0;
    if (enbu_load()) {
        sys->settings_changed = 1;
        if (g_match.rule == 13)
            mode_change(1);
        else
            mode_change(45);
    }
}

void mode_enbuwatch_update(void)
{
    enbu_update();
    enbu_watch_update();
}

void mode_ranking_init(void)
{
    game_reset_session();
    SET_MODE(2);
    ranking_init();
    mode_change(25);
}

void mode_ranking_update(void)
{
    stage_light_update(g_stage_light_sets);
    stage_update_wind(g_current_stage->wind_setup);
    if (ranking_update())
        mode_change_to_attract();
}

void mode_comingsoon_init(void)
{
    System *sys;
    game_reset_session();
    screen_set_visible(1);
    sys = &g_system;
    sys->load_done = 0;
    sys->load_end = archive_read_file(6, 6, 0, ((int) g_work_ram + 31) & (~31), 0, &sys->load_done);
    while (sys->load_done == 0)
        ;
    scroll_load_image(0, 0, (((int) g_work_ram + 31) & (~31)) + 0x100000, archive_get_entry(((int) g_work_ram + 31) & (~31), 3));
    {
        int mode = -1;
        sys->start_prompt = mode;
        g_start_prompt_text = g_start_prompt_texts[mode];
    }
    ;
    fade_start(5, 60);
    mode_change(51);
}

void mode_comingsoon_update(void)
{
    float t = mode_time_get_ramp(300, 60);

    scroll_draw();
    if (!(t < 1.0f)) {
        menu_prepare_title();
        mode_change(8);
        game_reset_session();
        fade_start(5, 40);
    } else
        fade_set_level(6, t);
}

void mode_cmdemo_init(void)
{
    SET_MODE(2);
}

void mode_cmdemo_update_stub(void)
{
}

void mode_ending_init(void)
{
    SET_MODE(-1);
    ending_load_script(g_match.player_fighter->character);
    mode_change(37);
}

void mode_ending_update(void)
{
    if (ending_update())
        name_entry_start();
}

void mode_endingwatch_init(void)
{
    System *sys = &g_system;

    sys->play_kind = 1;
    SET_SYS_MODE(-1);
    if (ending_load_poll()) {
        ending_play_bgm(g_match.player_fighter);
        ending_load_script(g_match.player_fighter->character);
        mode_change(43);
        sys->pause_allowed = 0;
    }
}

void mode_endingwatch_update(void)
{
    if (ending_update()) {
        if (g_system_prev_mode == 15)
            mode_change(14);
        else {
            stage_load_finish();
            profile_play_stage_music();
            mode_change(1);
            round_set_scene(15);
            fade_start(5, 30);
            screen_set_visible(1);
        }
    }
}

void mode_select_init_stub(void)
{
}

void mode_select_update_stub(void)
{
}

void mode_vtest_init_stub(void)
{
}

void mode_vtest_update_stub(void)
{
}

void mode_information_init_stub(void)
{
}

void mode_information_update_stub(void)
{
}

void mode_stgmonitor_init_stub(void)
{
}

void mode_stgmonitor_update_stub(void)
{
}

void mode_ftest_init_stub(void)
{
}

void mode_ftest_update_stub(void)
{
}

void mode_option_init(void)
{
    option_menu_open();
    mode_change(49);
}

void mode_option_update(void)
{
    if (option_menu_update() == -1) {
        System *sys = &g_system;

        if (sys->settings_changed) {
            mode_return_to_scene(10);
        } else {
            sys->play_kind = 5;
            mode_change(10);
        }
    }
}

void hud_set_start_prompt(int n)
{
    g_system.start_prompt = n;
    g_start_prompt_text = g_start_prompt_texts[n];
}

int input_check_start_join(void)
{
    Fighter *f = g_fighters;
    int hit = 0;
    int i;

    if (g_system_paused)
        return 0;
    for (i = 0; i < 2; i++, f++) {
        if (f->control_type == 1 && f->join_locked == 0) {
            if (f->gamepad_held[1] & 0x8000) {
                if (!((f->gamepad_held[0] & 0x360) == 0x360))
                    mode_player_join(f);
                hit = 1;
            }
        }
    }
    return hit;
}

void hud_setup_start_prompt(void)
{
    if (g_system.demo_kind == 0) {
        switch (g_match_rule) {
        case 9:
        default:
            hud_set_start_prompt(0);
            break;
        case 3:
            hud_set_start_prompt(-1);
            g_fighters[0].control_type = g_fighters[1].control_type = 0;
            break;
        case 2:
        case 6:
        case 4:
        case 5:
        case 8:
        case 13:
        case 12:
            hud_set_start_prompt(-1);
            break;
        }
    }
}

void hud_draw_start_prompt(void)
{
    System *sys = &g_system;

    if (sys->start_prompt != -1) {
        int bits = 0;
        char *text;

        if (input_get_player_port(0) >= 0 && g_fighters[0].join_locked == 0)
            bits = 1;
        if (input_get_player_port(1) >= 0 && g_fighters[1].join_locked == 0)
            bits |= 2;
        text = g_hud_start_prompt_texts[bits];
        input_check_start_join();
        if (sys->unk_00F8 != -1 && (sys->frame & 32)) {
            switch (sys->play_kind) {
            case 0:
            case 2:
                text_printf_centered(320.0f, g_start_prompt_text * 16.0f, k_fmt_start_prompt, 2000.00013f, 1.0f, 0xffe8e8e8, text);
                break;
            }
        }
    }
}

void mode_challenger_join_battle(Fighter *f)
{
    int n = g_match_scene;

    g_system_pause_allowed = 0;
    pause_menu_close();
    if (n == 23) {
        n = 21; effect_pool_disable();
    } else if (n >= 22)
        n = 25;
    else
        n = 6;
    round_set_scene(n);
    mode_change(1);
}

void mode_player_join(Fighter *f) {
    System *sys = &g_system;
    Fighter *other = f->opponent;
    GameState *gs;
    if (!sys->play_kind) {
        mode_change(10);
        sound_stop_everything();
        g_effect_pool = g_work_ram->effect_pool;
        screen_wipe_stop();
        screen_set_visible(1);
        sys->play_kind = 5;
        sys->unk_0188 = (sys->face_detail = 0);
        sound_play_se(3, 3, 0, 3);
        input_set_active_pad(f);
        g_fighter_models[0].mood = 0;
        (*(g_fighter_models + 0)).blink = 0;
        g_fighter_models[1].mood = 0;
        g_fighter_models[1].blink = 0;
        render_clear_scene();
        kmSetAutoSortMode(1);
        return;
    }
    f->control_type = 0;
    fighter_clear_win_streak(f);
    f->rounds_since_entry = (f->rounds_survived = 0);
    gs = &g_match;
    if (f->continue_state) {
        if (gs->scene == 2)
            f->unk_5CEC++;
        f->continue_count++;
    }
    else
    {
        f->unk_5CEC = 0;
        f->continue_count = 0;
    }
    sys->demo_kind = (f->continue_state = 0);
    switch (sys->play_kind) {
        case 5:
            gs->stage_number = -1;
            g_fighters[0].selected_character = 12;
            g_fighters[1].selected_character = 13;
            opponent_select_next(&g_fighters[0], -1);
            opponent_select_next(&g_fighters[1], -1);
            game_time_set(gs->total_time, 0, 0, 0);
            game_time_set(gs->saved_total_time, 0, 0, 0);
            game_time_set(gs->stage_time, 0, 0, 0);
            g_fighters[0].rounds_since_entry = (g_fighters[1].rounds_since_entry = 0);
            g_fighters[0].rounds_survived = (g_fighters[1].rounds_survived = 0);
            fighter_clear_character_history(&g_fighters[0]);
            fighter_clear_character_history(&g_fighters[1]);
            gs->streak_side = f->side;
            screen_set_visible(1);
            switch (gs->rule) {
            case 3:
                other->control_type = 0;
                break;
            case 11:
            case 13:
            case 12:
            case 15:
                other->control_type = 2;
                break;
            case 1:
                gs->cleared_characters = save_count_cleared_characters();
                break;
        }
            break;
        case 3:
            break;
        case 1:
            mode_challenger_join_battle(f);
            break;
        case 2:
            if (gs->unk_015C && (gs->rule == 1)) {
            select_load_data_start(g_work_ram);
            fighter_clear_skin_overrides();
            mode_change(14);
            g_fighters[0].join_locked = (g_fighters[1].join_locked = 0);
        }
            match_init(1);
            gs->round_number = 1;
            g_fighters[0].locked_style = (g_fighters[1].locked_style = 0);
            if (!gs->unk_015C) {
            sys->pause_delay = 6;
            round_set_scene(8);
        }
            sys->play_kind = 1;
            break;
    }
    match_assign_sides();
}

int game_poll_load_interrupt(void)
{
    pdExecPeripheralServer();
    input_poll_peripherals();
    input_update_players();
    if (input_check_soft_reset(1)) goto on; if (g_system_play_kind == 0 && input_check_start_join()) { file_queue_abort(); on:
        screen_set_visible(0);
        return 1;
    }
    return 0;
}
