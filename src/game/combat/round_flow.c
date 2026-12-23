/* @unit 8c023ca0-8c024e00 -round=zero -speed */
#include "game/battle.h"

/* Main game loop: the per-scene step functions (GameState.scene). The `if (0)` lines emit no code; they only
 * set the compiler's register order. */

typedef struct { char pad_00[0x14]; short rival, unk_16, rival_start, rival_length, unk_1C, unk_1E, default_start, default_length; } RivalIntro;
extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
extern Camera g_camera_state;
extern int g_round_previous_scene, g_round_scene_phase, g_round_scene_phase_previous, g_round_scene_phase_time, g_round_saved_number, g_round_call_time;
extern int g_system_demo_kind, g_system_freeze_frames, g_system_hud_on, g_skip_round_call, g_is_final_round, g_battle_exit_request;
extern int g_camera_previous_mode;
extern float g_camera_blend_rate, g_camera_distance;
extern char k_str_round_practice[], k_str_round_mission_battle[], k_fmt_round_battle_number[], k_str_round_final_battle[], k_str_round_sudden_death[];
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
extern void replay_step(void), round_intro_inferno_step(void), round_reload_fighters_step(void), round_inferno_defeat_step(void);
extern void mode_clear_step(void), name_entry_step(void), effect_pool_disable(void), challenger_step(void);
extern void enbu_begin(void), profile_update(void), demo_fight_update(void), demo_showcase_update(void);
void round_intro_both_step(void);
void round_intro_new_fighter_step(void);
void round_call_draw(void);
void round_ready_step(void);
void round_fight_step(void);
void round_intro_rival_step(void);

void round_set_scene(int n)
{
    GameState *gs = &g_match;

    g_round_previous_scene = gs->scene;
    gs->scene = n;
    gs->scene_time = -1;
    vibration_cancel(&g_fighters[0]);
    vibration_cancel(&g_fighters[1]);
}

int round_get_first_scene(void)
{
    GameState *gs;

    if (g_system_demo_kind)
        return 0;
    gs = &g_match;
    if (gs->is_versus == 0 && gs->rule == 1 && gs->stage_number == 6)
        return 9;
    return 4;
}

int round_scene_update(void)
{
    GameState *gs;
    int n;

    g_round_scene_phase_previous = g_round_scene_phase;
    gs = &g_match;
    n = gs->scene_time;
    gs->scene_time = n < 0 ? 0 : n;
    switch (gs->scene) {
        case 4:
        case 9:
        case 0:
            if (gs->scene_time > 10) {
                hud_setup_start_prompt();
            }
            break;
    }
    switch (gs->scene) {
        case 4:
            round_intro_both_step();
            break;
        case 5:
            round_intro_new_fighter_step();
            break;
        case 0:
            round_ready_step();
            break;
        case 1:
            round_fight_step();
            break;
        case 22:
            round_ko_step();
            break;
        case 24:
            round_result_step();
            break;
        case 2:
            continue_step();
            break;
        case 3:
            game_over_step();
            break;
        case 9:
            round_intro_rival_step();
            break;
        case 23:
            replay_step();
            break;
        case 10:
            round_intro_inferno_step();
            break;
        case 8:
            round_reload_fighters_step();
            break;
        case 12:
            round_inferno_defeat_step();
            break;
        case 13:
            mode_clear_step();
            break;
        case 16:
            name_entry_step();
            break;
        case 21:
            effect_pool_disable();
        case 6:
        case 25:
            challenger_step();
            break;
        case 14:
            enbu_begin();
            break;
        case 15:
            profile_update();
            break;
        case 17:
            demo_fight_update();
            break;
        case 18:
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
        gs->battle_time++;
        gs->scene_time++;
    }
    if (g_battle_exit_request) {
        g_battle_exit_request = 0;
        return 1;
    }
    return 0;
}

int round_scene_skip_to(int n)
{
    int v = 0;
    int cur = g_match.scene_time;

    if (cur < 4)
        return 0;
    if (cur == n)
        return 1;
    if (cur > n)
        return 0;
    switch (g_match.rule) {
    case 12:
    case 3:
    case 7:
        v = g_fighters[0].gamepad_pressed.w_787A | g_fighters[1].gamepad_pressed.w_787A;
        break;
    default:
        if (g_match.scene != 23 || g_match.round_was_versus == 0) {
            if (g_fighters[0].control_type != 1)
                v = g_fighters[0].gamepad_pressed.w_787A;
            if (g_fighters[1].control_type != 1)
                v |= g_fighters[1].gamepad_pressed.w_787A;
        } else
            v = g_match.gamepad_pressed.w_0016;
        break;
    }
    if (v & 0x8000) {
        g_match.scene_time = n;
        return 1;
    }
    return 0;
}

void round_result_skip(int n)
{
    System *sys = &g_system;

    if (sys->pause_delay == 0) {
        if (round_scene_skip_to(n - 6))
            sys->pause_delay = 6;
    } else {
        g_match.scene_time++;
        if (sys->pause_delay == 2)
            screen_set_visible(0);
    }
}

void round_intro_reset(void)
{
    GameState *gs;

    g_fighters[1].input_enabled = 0;
    g_fighters[0].input_enabled = 0;
    gs = &g_match;
    gs->body_push_on = 0;
    stage_place_fighters(gs->stage_base_index);
    gs->last_is_versus = gs->is_versus;
    g_system.pause_delay = 0;
    switch (gs->rule) {
    case 12:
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

void round_intro_step_fighter(Fighter *f, int n)
{
    int side = f->side;
    Fighter *opp = f->opponent;
    Camera *cam = &g_camera_state;

    switch (n) {
        case 0:
            fighter_start_move(f, 4);
            fighter_start_move(opp, 4);
            cam->last_mode = -1;
            cam->mode = side + 6;
            cam->stay_above_floor = 1;
            cam->distance = 3.0f;
            cam->yaw = f->angle;
            if (side == 0) {
                cam->yaw -= 0.1875f;
                cam->pitch = -0.03125f;
            } else {
                cam->yaw += 0.1875f;
                cam->pitch = 0.03125f;
            }
            break;
    }
    cam->distance -= 0.006f;
    cam->ease_rate = 1.0f;
    if (side == 0) {
        cam->yaw += 0.000976562f;
        cam->pitch += 0.000488281f;
        cam->target_offset_y = 0.5f - n * 0.003f;
    } else {
        cam->yaw -= 0.000976562f;
        cam->pitch -= 0.000488281f;
        cam->target_offset_y = (n + 40) * 0.003f + -0.5f;
    }
    opp->speed = opp->target_speed = 0.0f;
    f->pose_blend_delay = opp->pose_blend_delay = 600;
}

#pragma inline(play_turns)
static void play_turns(Fighter *f, int n)
{
    if (n < 160) {
        round_intro_step_fighter(f, n);
    } else {
        n -= 160;
        f++;
        round_intro_step_fighter(f, n);
    }
}

void round_intro_both_step(void)
{
    Fighter *f = g_fighters;
    Fighter *p;
    int n;

    switch (g_match.scene_time) {
        case 0:
            hud_hide_info_panel();
            g_system_hud_on = 0;
            round_intro_reset();
            break;
        case 15:
            sound_play_announcer(f[0].announcer_character + 31);
            break;
        case 130:
            sound_play_announcer(11);
            break;
        case 160:
            break;
        case 175:
            sound_play_announcer(f[1].announcer_character + 31);
            break;
    }
    n = g_match.scene_time;
    p = f;
    if (n < 160) {
        round_intro_step_fighter(&p[0], n);
    } else {
        round_intro_step_fighter(&p[1], n - 160);
    }
    if (0) { /* SHC regalloc barrier */
        p++;
        g_match.scene_time = g_match.skip_round_call = p->announcer_character = f->announcer_character + n;
    }
    round_scene_skip_to(320);
    if (g_match.scene_time >= 320) {
        if (0) p->announcer_character = n; /* SHC regalloc barrier */
        round_set_scene(0);
    }
    if (g_match.skip_round_call) {
        hud_draw_bgm_name();
        stage_draw_debug_name();
    }
}

void round_intro_new_fighter_step(void)
{
    Fighter *f;
    GameState *gs;
    int same;

    if (g_fighters[0].rounds_since_entry) {
        f = &g_fighters[1];
    } else {
        f = &g_fighters[0];
    }
    gs = &g_match;
    same = gs->is_versus || f == gs->cpu_fighter;
    switch (gs->scene_time) {
        case 0:
            g_round_saved_number = gs->round_number;
            gs->round_number = 1;
            hud_hide_info_panel();
            g_system_hud_on = 0;
            round_intro_reset();
            screen_set_visible(1);
            break;
        case 20:
            if (same) {
                sound_play_announcer(11);
            } else {
                sound_play_announcer(f->announcer_character + 31);
            }
            break;
        case 60:
            if (same) {
                sound_play_announcer(f->announcer_character + 31);
            }
            break;
    }
    round_intro_step_fighter(f, gs->scene_time);
    round_scene_skip_to(160);
    if (gs->scene_time >= 160) {
        gs->round_number = g_round_saved_number;
        round_set_scene(0);
    }
}

void round_call_cancel(void)
{
    g_round_call_time = -1;
}

void round_call_draw(void)
{
    char text[256];
    GameState *gs;
    float z, x, w;

    if (g_round_call_time < 0) {
        return;
    }
    if (g_round_call_time > 4) {
        switch (g_match.rule) {
            case 6:
                sprintf(text, k_str_round_practice);
                break;
            case 8:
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
        text_printf_centered(320.0f, 176.363637f, k_fmt_round_title, 1.0f, 0xffe8e8e8, 9, 0, 2000.0002f, text);
    }
    if (g_round_call_time > 60) {
        float y;

        if (g_match.rule == 8) {
            y = 241.818182f;
        } else {
            y = 263.636364f;
        }
        text_printf_centered(320.0f, y, k_fmt_round_fight, 1.0f, 9, 0, 2000.0002f);
    }
    if (++g_round_call_time >= 120) {
        g_round_call_time = -1;
    }
}

void round_ready_step(void)
{
    Fighter *f;
    int on;
    int n;
    int m;

    if (g_match.scene_time == 0) {
        if (g_match.round_number > 1) {
            screen_set_visible(1);
        }
        g_match.round_was_versus = g_match.is_versus;
        f = g_fighters;
        f->saved_control_type = f->control_type;
        f = &g_fighters[1];
        f->saved_control_type = f->control_type;
        if (g_match.rounds_to_win == 9999) {
            g_fighters[0].round_wins = g_fighters[0].round_wins > 4 ? 4 : g_fighters[0].round_wins;
            f = &g_fighters[1];
            f->round_wins = f->round_wins > 4 ? 4 : f->round_wins;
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
        if (g_system.demo_kind == 0) {
            g_camera_state.mode = 0;
        } else {
            g_camera_state.mode = 2;
        }
        if (g_system.demo_kind == 0 && g_skip_round_call) {
            g_round_call_time = 0;
        }
    } else {
        g_match.body_push_on = 1;
    }
    on = 1;
    switch (g_match.rule) {
        case 6:
        case 8:
            on = 0;
            break;
    }
    if (mission_is_enemy_wave_rule()) {
        on = 0;
    }
    n = g_match.scene_time;
    if (on) {
        switch (n) {
            case 1:
                g_is_final_round = 0;
                if (g_match.sudden_death) {
                    sound_play_announcer(14);
                } else if (g_fighters[0].round_wins >= g_fighters[0].rounds_to_win - 1 && g_fighters[1].round_wins >= g_fighters[1].rounds_to_win - 1) {
                    sound_play_announcer(13);
                    g_is_final_round = 1;
                }
                break;
            case 8:
                if (g_match.sudden_death == 0 && g_is_final_round == 0) {
                    sound_play_announcer(12);
                }
                break;
            case 40:
                if (g_match.sudden_death == 0 && g_is_final_round == 0) {
                    n = g_match.round_number;
                    if (n <= 10) {
                        sound_play_announcer(n);
                    }
                }
                break;
            case 70:
                sound_play_announcer(15);
                break;
        }
    } else {
        switch (n) {
            case 0:
                sound_play_se(2, 11, 0, -1);
                break;
            case 26:
                sound_play_se(2, g_match.cpu_fighter->character.i_5C30 + 31, 0, -1);
                break;
            case 84:
                sound_play_se(2, 15, 0, -1);
                break;
        }
    }
    if (g_match.scene_time > 20) {
        g_fighters[0].look_mode = g_fighters[1].look_mode = 1;
    }
    round_call_draw();
    if (g_match.scene_time >= 100) {
        switch (g_system.demo_kind) {
            case 0:
                m = 1;
                break;
            case 1:
                m = 17;
                break;
            case 2:
                m = 19;
                break;
        }
        round_set_scene(m);
        if (0) { g_fighters[0].rounds_since_entry = g_fighters[0].rounds_survived; } /* SHC regalloc barrier */
        g_fighters[0].input_enabled = g_fighters[1].input_enabled = 1;
        g_fighters[0].rounds_since_entry++;
        g_fighters[1].rounds_since_entry++;
        g_fighters[0].rounds_survived++;
        g_fighters[1].rounds_survived++;
        g_fighters[0].max_life = g_fighters[1].max_life = 240.0f;
        hud_show_info_panel();
    }
}

void round_fight_step(void)
{
    GameState *gs;

    round_call_draw();
    gs = &g_match;
    if (gs->scene_time == 0) {
        if (g_system.replay_on && g_system.demo_kind == 0) {
            gs->replay_recording = 1;
        }
        gs->body_push_on = 1;
    }
    gs->round_time++;
    round_judge();
}

void round_goto_after_replay(void)
{
    GameState *gs = &g_match;

    if (gs->battle_outcome == 4) {
        if (gs->rule == 2) {
            round_set_scene(13);
        } else {
            round_set_scene(12);
        }
        reward_set_play_points(1);
    } else {
        round_set_scene(24);
    }
}

void round_intro_rival_step(void)
{
    GameState *gs = &g_match;
    Fighter *a = gs->player_fighter;
    Fighter *b = gs->cpu_fighter;
    RivalIntro *rec = (RivalIntro *)a->setup_row;
    int start;
    int end;
    int n;
    int m;

    a->input_enabled = b->input_enabled = 0;
    if (b->character.i_5C30 == ((RivalIntro *)a->setup_row)->rival) {
        start = rec->rival_start;
        end = rec->rival_length;
    } else {
        start = rec->default_start;
        end = rec->default_length;
    }
    end = end + start;
    switch (gs->scene_time) {
        case 0:
            bgm_apply_fx_program(gs->stage_base_index);
            hud_hide_info_panel();
            g_system_hud_on = 0;
            g_camera_previous_mode = -1;
            g_camera_blend_rate = 1.0f;
            round_intro_reset();
            stage_place_fighters(gs->stage_base_index);
            a->pos.x *= 1.25f;
            a->pos.z *= 1.25f;
            b->pos.x *= 1.25f;
            b->pos.z *= 1.25f;
            fighter_force_move(a, 4);
            fighter_force_move(b, 0);
            g_round_scene_phase = 0;
            g_round_scene_phase_time = 0;
            break;
    }
    switch (n = g_round_scene_phase_time, g_round_scene_phase) {
        case 0:
            switch (n) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                    n = 16;
                    if (a->character.i_5C30 == 1) {
                        n = 17;
                    }
                    camera_setup_pose_shot(n, a->side);
                    break;
                default:
                    if (n >= start) {
                        g_round_scene_phase = 1;
                        g_system_freeze_frames = 3;
                    }
                    break;
            }
            break;
        case 1:
            switch (n) {
                case 0:
                    screen_set_visible(0);
                    fighter_force_move(b, 4);
                    subtitle_clear();
                    break;
                case 2:
                    n = 18;
                    if (a->character.i_5C30 == 5) {
                        n = 19;
                    }
                    camera_setup_pose_shot(n, b->side);
                    if (a->character.i_5C30 == 11 && b->character.i_5C30 == 20) {
                        *&g_camera_distance *= 1.4f;
                    }
                    fighter_force_move(a, 0);
                    stage_place_fighters(gs->stage_base_index);
                    a->pos.x *= 1.25f;
                    a->pos.z *= 1.25f;
                    pose_overlay_clear(a);
                    b->pos.x *= 1.25f;
                    b->pos.z *= 1.25f;
                    pose_overlay_clear(b);
                    break;
                case 3:
                    screen_set_visible(1);
                    break;
            }
            break;
    }
    if (0) screen_set_visible(1); /* SHC regalloc barrier */
    round_scene_skip_to(end);
    g_fighters[0].look_mode = g_fighters[1].look_mode = 0;
    if (gs->scene_time >= end) {
        bgm_play(gs->stage_base_index);
        screen_set_visible(1);
        screen_wipe_stop();
        round_set_scene(0);
    }
}
