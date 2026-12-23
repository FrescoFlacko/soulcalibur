/* @unit 8c0269a0-8c0284c0 @fill NOP:00 -round=zero -speed */
#include "game/battle.h"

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
typedef struct { Fighter one, two; } Pair;
extern Pair g_fighters;
extern int g_round_result_kind; extern int g_round_result_keep_music;
extern int mission_can_offer_continue_bet(void), mission_result_update(int n);
extern char *strcpy(char *dst, char *src);
extern int sprintf(char *buf, char *fmt, ...);
extern void bgm_duck_volume(void), noop_stub_fighter_reset(int n), hud_show_info_panel(void);
extern int mission_is_enemy_wave_rule(void);
extern void fighter_ringout_reset(Fighter *f), fighter_snap_pose_to_position(Fighter *f), fighter_grant_life_bonus(Fighter *f);
extern int combat_get_finish_kind(Fighter *a, Fighter *b);
extern void camera_setup_pose_shot(int n, int who);
extern void round_scene_skip_to(int n), battle_exit_to_select(int n), battle_exit_to_mission_menu(int n), round_result_skip(int n), sound_stop_everything(void);
extern void face_set_expression(Fighter *f, int kind);
extern int mission_check_member_change(void), survival_next_is_regular(void), mode_leave_after_match(void), mode_leave_without_continue(void);
extern void fighter_restore_selection(Fighter *f), mission_notice_close(void), reward_set_play_points(int n);
extern void bgm_restore_volume(void), vibration_cancel(Fighter *f), fighter_commit_life_recovery(Fighter *f), round_init(void);
extern void mode_setup_next_opponent(void), fighter_load(int id, int a, int b, int c);
int round_leave_for_next_stage(void);
extern char k_str_mission_cleared[], k_str_giveup[], k_str_mission_failed[], k_str_draw[], k_fmt_character_wins[], k_str_you_lose[];
#define MIN_LT(a, b) ((a) < (b) ? (a) : (b))

void round_result_step(void)
{
    Pair *pair = &g_fighters;
    GameState *gs = &g_match;
    Fighter *f = &pair->one + gs->winner_side;
    Fighter *opp = f->opponent;
    int last[2];
    char text[248];
    float s, c;
    int done, won, x;
    int number, time, limit;
    Fighter *volatile q;
    int n;

    done = 0;
    won = 0;
    x = 0;
    if (gs->scene_time == 0) {
        g_round_result_kind = gs->battle_outcome;
        g_round_result_keep_music = 0;
    }
    if (gs->rule == 8) {
        int kind = mission_result_update(mission_can_offer_continue_bet());

        limit = 270;
        time = 150;
        switch (kind) {
        case 0:
            limit = 420;
            time = 270;
            if (g_round_result_kind == 0)
                goto normal;
            break;
        case 1:
            gs->scene_time = MIN_LT(gs->scene_time, 60);
            if (0) g_round_result_kind = 2; /* SHC regalloc barrier */
            goto cleared;
        case 2:
            g_round_result_kind = 0;
            limit = 120;
            time = 0;
            bgm_stop();
            goto shown;
            break;
        case 3:
        cleared:
            g_round_result_kind = 2;
            break;
        }
        if (g_round_result_kind == 2) {
            strcpy(text, k_str_mission_cleared);
            number = 23;
            won = 1;
            switch (gs->scene_time) {
            case 0:
                bgm_stop();
                g_round_result_keep_music = 1;
                break;
            case 2:
                bgm_play(48);
                break;
            }
        } else {
            if (gs->player_side == 6)
                strcpy(text, k_str_giveup);
            else
                strcpy(text, k_str_mission_failed);
            number = 24;
            limit = 360;
            won = -1;
        }
        if (kind != 1)
            hud_draw_result_banner(text, 0, -60);
    } else {
normal:
        if (gs->winner_side == -1) {
            strcpy(text, k_str_draw);
            number = 22;
            limit = 240;
        } else {
            limit = 360;
            x = 0;
            if (gs->round_was_versus) {
                sprintf(text, k_fmt_character_wins, ((char **)f->profile)[1]);
            } else if (gs->winner_side == gs->player_side) {
                strcpy(text, k_str_you_win);
                number = 23;
            } else {
                strcpy(text, k_str_you_lose);
                number = 24;
            }
        }
        hud_draw_result_banner(text, x, 0);
    }
shown:
    if (gs->scene_time == 0) {
        int move;

        bgm_duck_volume();
        noop_stub_fighter_reset(0);
        noop_stub_fighter_reset(1);
        hud_show_info_panel();
        g_system_hud_on = 1;
        gs->body_push_on = 1;
        if (gs->winner_side != -1) {
            int act;

            fighter_reset_action_state(f);
            fighter_reset_action_state(opp);
            effect_kill_all();
            effect_reset_battle();
            sound_stop_effects();
            if (gs->round_was_versus)
                sound_play_announcer(25);
            else
                sound_play_announcer(number);
            if (mission_is_enemy_wave_rule()) {
                gs->cpu_fighter->active = 0;
            } else {
                float angle = gs->fighter_angle;

                fsca((int)(angle * 65536.0f), &s, &c);
                fighter_ringout_reset(f);
                fighter_set_position(f, 0.0f, 0.0f, 0.0f, angle);
                f->input_enabled = 1;
                fighter_force_move(f, 4);
                fighter_ringout_reset(opp);
                fighter_set_position(opp, s * 4.0f, 0.0f, c * 4.0f, angle + 0.5f);
                fighter_snap_pose_to_position(opp);
            }
            switch (won) {
            case 0:
                if (f->life >= 240.0f) {
                    act = 4096;
                    move = 6;
                } else if (f->life >= 150.0f) {
                    act = 4096;
                    move = 7;
                } else if (f->life >= 50.0f) {
                    act = 4097;
                    move = 8;
                } else {
                    act = 4;
                    move = 9;
                }
                switch (opp->defeat_kind) {
                case 3:
                    act = 4096;
                    break;
                case 4:
                    act = 4;
                    break;
                case 2:
                    act = 4096;
                    break;
                }
                break;
            case 1:
                move = 7;
                act = 4096;
                break;
            case -1:
                act = 4;
                break;
            }
            fighter_force_move(opp, act);
            fighter_grant_life_bonus(f);
            if (gs->is_versus == 0 && f->control_type == 1 && won != 0)
                move += 10;
            f->pose_blend_delay = opp->pose_blend_delay = 60;
            f->pose_blend = opp->pose_blend = 0.0f;
            if (combat_get_finish_kind(f, opp) != -1)
                goto placed;
        } else {
            move = -1;
            sound_play_announcer(number);
        }
        if (won != -1) {
            camera_setup_pose_shot(move, gs->winner_side);
        } else {
            Mtx *m = opp->root_matrix;

            f->active = 0;
            g_camera_state.mode = 16;
            g_camera_state.distance = 2.0f;
            g_camera_state.pitch = -0.08333333f;
            g_camera_state.yaw = opp->angle + -0.125f;
            g_camera_state.target_x = m->x;
            g_camera_state.target_y = 0.3f;
            g_camera_state.target_z = m->z;
        }
    }
    if (won != -1) {
        if (gs->scene_time == 2 && gs->winner_side != -1) {
            int n = combat_get_finish_kind(f, opp);

            if (n != -1)
                camera_setup_pose_shot(n, f->side);
        }
    } else {
        Mtx *m = opp->root_matrix;
        float low;

        if (mission_is_enemy_wave_rule() == 0)
            g_camera_state.yaw += 0.0005f;
        low = 0.59999999f;
        camera_ease_target(m->x, low > m->y ? low : m->y, m->z, 0.04f);
    }
placed:
    if (gs->scene_time > 4) {
    if (0) { gs->forced_boss_opponent = 1; gs->forced_boss_opponent = 1; gs->forced_boss_opponent = 1; gs->forced_boss_opponent = 1; } /* SHC regalloc barrier */
    if (0) opp->active = 5;
    if (0) f->active = 0;
    if (0) { gs->forced_boss_opponent = 0; gs->is_versus = 0; }
        if (gs->winner_side != -1 && opp->control_type == 2)
            opp->control_type = 1;
        if (g_round_result_kind) {
            int n;

            switch ((n = limit - 120, gs->rule)) {
            case 12:
                round_scene_skip_to(n);
                if (gs->scene_time == n) {
                    fade_start(6, 120);
                    battle_exit_to_select(0);
                }
                break;
            case 8:
                if (won != 1)
                    time = 0;
                if (gs->scene_time > time)
                    round_scene_skip_to(n);
                if (gs->scene_time == n) {
                    fade_start(6, 120);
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
    if (gs->scene_time > 8)
        pair->one.input_enabled = pair->two.input_enabled = 0;
    if (gs->winner_side != -1)
        face_set_expression(opp, 8);
    if (gs->scene_time >= limit - 16)
        hud_set_start_prompt(-1);
    {
        int state = g_round_result_kind;
        int lost = state == 0;
        Fighter *p;

        if (pair->one.borrowed_style_kind || pair->two.borrowed_style_kind)
            done = lost;
        if (0) done = lost; /* SHC regalloc barrier */
        p = gs->player_fighter;
        switch (gs->rule) {
        case 7:
            done = lost;
            if (0) fighter_reset_action_state(p); /* SHC regalloc barrier */
            break;
        case 6:
            done = 0;
            break;
        case 1:
            {
                n = gs->stage_number;

                if (state == 2 && n == 6)
                    done = 1;
                if (gs->is_versus == 0 && f == gs->player_fighter && gs->forced_boss_opponent == 0) {
                    int k;

                    q = p;
                    k = p->character.i_5C30;

                    if (k != 20)
                    if (k != 11)
                    if (n >= 1)
                    if (n <= 4)
                    if (gs->ai_difficulty >= 1)
                    if (!(p->life > 30.0f))
                        gs->forced_boss_opponent = 1;
                }
            }
            break;
        case 8:
            done = mission_check_member_change();
            switch (g_round_result_kind) {
            case 2:
            case 3:
                if (gs->scene_time >= limit) {
                    fighter_restore_selection(gs->player_fighter);
                    mission_notice_close();
                    hud_hide_info_panel();
                    sound_stop_effects();
                    mode_change(62);
                    return;
                }
                done = 0;
                break;
            }
            break;
        case 4:
        case 5:
            gs->stage_number = p->win_streak;
            reward_set_play_points(gs->stage_number / 10);
            if (survival_next_is_regular())
                done = 1;
            break;
        }
    }
    if (done) {
        if (gs->scene_time >= limit - 8) {
            hud_draw_now_loading();
            
            g_camera_state.mode = 23;
        }
        if (g_round_result_keep_music == 0) {
    if (0) hud_set_start_prompt(n); /* SHC regalloc barrier */
            if (gs->scene_time == limit - 30)
                bgm_fade_out(480);
            if (gs->scene_time == limit - 2)
                bgm_toggle_pause();
        }
        if (gs->scene_time == limit - 3) {
            screen_set_visible(0);
            effect_set_pool_active(0);
            file_queue_abort();
        }
    }
    if (gs->scene_time >= limit) {
        Fighter *a, *b;

        if (g_round_result_kind != 3)
            effect_kill_all();
        bgm_restore_volume();
        vibration_cancel(a = &((Fighter (*)[2])pair)[0][0]);
        vibration_cancel(b = &pair->two);
        fighter_commit_life_recovery(a);
        fighter_commit_life_recovery(b);
        switch (gs->rule) {
        case 4:
        case 5:
            if (survival_next_is_regular()) {
                g_round_result_kind = 0;
                gs->battle_outcome = 0;
                pair->one.round_wins = pair->two.round_wins = 0;
                gs->round_number = -1;
            }
            break;
        }
        switch (g_round_result_kind) {
        case 0:
            gs->round_number++;
            round_init();
            screen_set_visible(0);
            round_set_scene(0);
            switch (gs->rule) {
            case 8:
                if (done == 0)
                    goto other;
            case 4:
            case 5:
            case 7:
                last[0] = pair->one.character.i_5C30;
                last[1] = pair->two.character.i_5C30;
                mode_setup_next_opponent();
                if (gs->rule != 8)
                    fighter_clear_style_lock();
                fighter_pick_borrowed_style(a = &((Fighter (*)[2])pair)[0][0], 0);
                b = &pair->two;
                fighter_pick_borrowed_style(b, 0);
                fighter_load(0, a->character.i_5C30, a->costume, 0);
                fighter_load(1, b->character.i_5C30, b->costume, 0);
                if (a->rounds_since_entry == 0 && b->rounds_since_entry == 0) {
                    round_set_scene(4);
                    screen_set_visible(1);
                } else if (pair->one.rounds_since_entry == 0 || pair->two.rounds_since_entry == 0) {
                    round_set_scene(5);
                }
                g_battle_exit_request = 1;
                break;
            default:
other:
                if (gs->rule != 8)
                    fighter_clear_style_lock();
                g_battle_exit_request = fighter_pick_borrowed_style(&pair->one, 1) | fighter_pick_borrowed_style(&pair->two, 1);
                break;
            }
            if (g_battle_exit_request == 0)
                return;
            effect_set_pool_active(1);
            bgm_play(gs->stage_base_index);
            bgm_fade_out(0);
            bgm_fade_in(640);
    if (0) ; /* SHC regalloc barrier */
            return;
        case 2:
            if (mode_leave_after_match())
                return;
            pair->one.unk_5CEC = pair->two.unk_5CEC = 0;
            switch (gs->rule) {
            case 4:
            case 5:
                round_leave_for_next_stage();
                break;
            case 2:
            default:
                gs->stage_number++;
                round_leave_for_next_stage();
                break;
            case 1:
                gs->stage_number++;
                if (gs->stage_number != 7) {
                    round_leave_for_next_stage();
                    return;
                }
                round_set_scene(10);
                return;
            }
            break;
        case 1:
            if (mode_leave_after_match())
                return;
            if (gs->continue_disabled) {
                round_set_scene(3);
                break;
            }
                fighter_clear_style_lock();
                mode_change(16);
                mode_set_return_mode(0);
                mode_setup_next_opponent();
                effect_pool_disable();
                bgm_stop();
                file_queue_abort();
                screen_set_visible(0);
                g_system_hud_on = 0;
                hud_hide_info_panel();
                return;

            if (0) screen_set_visible(0); /* SHC regalloc barrier */
        case 3:
            {
                Fighter *w = gs->player_fighter;

                if (mode_leave_without_continue())
                    return;
                if (gs->rule == 2)
                    w->opponent->join_locked = 1;
                w->continue_state = 1;
            }
            round_set_scene(2);
            break;
        }
    }
    if (g_system.mode == 1)
        ;
}

void mode_clear_step(void)
{
    GameState *gs = &g_match;
    Fighter *f = gs->player_fighter;
    Fighter *opp = f->opponent;
    Camera *cam = &g_camera_state;
    Mtx *m;
    int n;
    float low;
    float y;

    if (gs->scene_time == 0) {
        fighter_reset_action_state(&g_fighters.one);
        fighter_reset_action_state(&g_fighters.two);
        gs->body_push_on = 0;
        hud_hide_info_panel();
        g_system_hud_on = 0;
        opp->active = 0;
        opp->character.i_5C30 = 1;
        fighter_set_position(opp, -3.0f, 2.0f, 1.0f, 0.0f);
        gs->inferno_level = 0.2f;
        fighter_count_active();
        fighter_set_position(f, 0.0f, 0.0f, 0.0f, 0.0f);
        fighter_force_move(f, 4);
        f->pose_blend_delay = 60;
        f->pose_blend = 0.0f;
        effect_kill_all();
        effect_pool_disable();
        effect_reset_battle();
        sound_stop_effects();
        cam->mode = 16;
        cam->yaw = 0.0f;
        cam->pitch = -0.125f;
        cam->distance = 10.0f;
        cam->target_x = 0.0f;
        cam->target_z = 0.0f;
        cam->target_y = 1.4f;
    }
    cam->distance -= (cam->distance - 1.4f) * 0.0156f;
    cam->pitch -= (cam->pitch - 0.0f) * 0.0156f;
    if (f->character.i_5C30 == 6)
        cam->yaw += 0.00048828125f;
    low = 0.59999999f;
    m = f->last_root_matrix;
    camera_ease_target(m->x, low > m->y ? low : m->y, m->z, 0.0156f);
    hud_draw_result_banner(k_str_you_win, 0, 0);
    n = gs->rule;
    switch (gs->scene_time) {
    case 0:
        sound_play_announcer(23);
        if (gs->rule == 1)
            ending_load_start(f);
        break;
    default:
        if (n == 1)
            ending_load_poll();
        break;
    case 210:
        if (n == 1)
            ending_play_bgm(f);
        fade_start(8, 90);
        break;
    case 300:
        subtitle_clear();
        if (gs->rule == 2) {
            file_queue_abort();
            mode_change(38);
        } else
            mode_change(36);
        break;
    }
}

void continue_step(void)
{
    GameState *gs = &g_match;
    Fighter *f = &g_fighters.one + gs->continue_side;
    int old, n;

    g_system_play_kind = 2;
    subtitle_clear();
    if (gs->scene_time == 0) {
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
        text_printf_centered(320.0f, 229.09089f, k_fmt_continue_prompt, 1.0f, 0xffe8e800, 2000.0002f);
        old = f->continue_timer / 100;
        f->continue_timer--;
        n = f->continue_timer / 100;
        if (n < 8 && (f->buttons_pressed.i_7890 & 0x380)) {
            f->continue_timer = n * 100 - 1;
            n--;
        }
        if (n < 0) {
            round_set_scene(3);
            return;
        } else if (n != old)
            sound_play_announcer(n);
        text_printf_centered(320.0f, 294.54544f, k_fmt_continue_countdown, 0xffe8e800, n);
        if (gs->scene_time > 4)
            hud_set_start_prompt(1);
    }
}

void round_reload_fighters_step(void)
{
    GameState *gs;

    hud_draw_now_loading();
    gs = &g_match;
    switch (gs->scene_time) {
    case 0:
        g_system_freeze_frames = 4;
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
        bgm_play(gs->stage_base_index);
        bgm_fade_out(0);
        bgm_fade_in(0x280);
        round_set_scene(gs->saved_scene);
        break;
    }
}

void name_entry_step(void)
{
    int on;
    Fighter *f = g_match.player_fighter;
    Fighter *opp = f->opponent;
    System *sys;
    Camera *cam;
    int key, hit;

    on = 0;
    if (g_match.scene_time == 0) {
        opp->active = 0;
        fighter_count_active();
        inferno_light_detect();
        effect_pool_init();
        fighter_reset_action_state(f);
        fighter_set_position(f, 0.0f, 0.0f, 0.0f, 0.0f);
        fighter_force_move(f, 0);
        fighter_place_opponent_ahead(f, 200.0f);
        hud_hide_info_panel();
        sys = &g_system;
        cam = &g_camera_state;
        sys->screen_visible = 1;
        cam->mode = 16;
        cam->distance = 3.0f;
        cam->yaw = 0.0f;
        cam->pitch = -0.007f;
        cam->ease_rate = 1.0f;
        cam->target_x = 0.0f;
        cam->target_z = 0.0f;
        cam->target_y = 1.1f;
        sys->face_detail = 1;
        sys->unk_0188 = 1;
        fade_start(5, 30);
        screen_set_visible(1);
        if (name_entry_init(f)) {
            f->input_enabled = 0;
            round_set_scene(3);
            g_name_entry_done_with_fighter = 0;
            return;
        }
        f->defeat_kind = 0;
        f->life = 240.0f;
        g_name_entry_done_with_fighter = 1;
        bgm_play(35);
    }
    key = f->buttons_pressed.i_7890;
    hit = 0;
    f->input_enabled = 1;
    f->buttons_held.i_7888 = hit;
    f->stick.i_7898 = hit;
    f->next_move = -1;
    f->look_mode = 1;
    if (f->move_number == 0) {
        if (key & 0x200)
            hit = 0x200;
        if (key & 0x100)
            hit = 0x100;
        if (key & 0x80)
            hit = 0x80;
    }
    f->buttons_pressed.i_7890 = hit;
    if (hit)
        on = 1;
    f->homing_enabled = 0;
    g_match.body_push_on = 0;
    opp = f->opponent;
    opp->incoming_attack_phase = 0;
    opp->ringout_phase = 1;
    opp->contact_bone = 0;
    opp->ring_edge_mode = 0;
    if (name_entry_update(f, on)) {
        f->input_enabled = 0;
        round_set_scene(3);
    }
}

#pragma inline(look)
static void look(Fighter *f, float rate, float low)
{
    Mtx *p = f->last_root_matrix;

    camera_ease_target(p->x, low > p->y ? low : p->y, p->z, rate);
}

void game_over_step(void)
{
    GameState *gs = &g_match;
    int skip = 0;
    int limit;
    int n;
    float t;
    Camera *cam = &g_camera_state;
    Fighter *f = gs->player_fighter;

    switch (gs->rule) {
    case 1:
    case 2:
        if (gs->battle_outcome == 4)
            skip = 1;
        break;
    case 4:
    case 5:
        {
            skip = g_name_entry_done_with_fighter;
            look(f, 0.1f, 0.6f);
        }
        break;
    case 7:
        g_fighters.two.active = 0;
        g_fighters.one.active = 0;
        cam->mode = 23;
        break;
    }
    limit = skip ? 360 : 240;
    if (gs->scene_time < limit - 120 && (gs->gamepad_pressed.w_0016 & 0x8000))
        gs->scene_time = limit - 120;
    if (gs->scene_time == 0) {
        sound_play_announcer(29);
        g_fighters.two.join_locked = 1;
        g_fighters.one.join_locked = 1;
        hud_set_start_prompt(-1);
        effect_pool_init();
        subtitle_clear();
        hud_hide_info_panel();
        g_system_hud_on = 0;
    }
    hud_draw_game_over();
    t = gs->scene_time - limit + 120;
    if (gs->stage_id != 14) {
        g_fighters.one.dim_level = g_fighters.two.dim_level = 0.0f > t / 90.0f ? 0.0f : t / 90.0f;
    }
    if (gs->scene_time == limit - 30) {
        fade_start(6, 30);
        bgm_fade_out(480);
    }
    if (gs->scene_time >= limit) {
        switch (gs->rule) {
        default:
            n = 2;
            break;
        case 2:
            n = 3;
            break;
        case 4:
            n = 0;
            break;
        case 5:
            n = 1;
            break;
        }
        ranking_set_board(n);
        mode_return_to_scene(24);
        g_fighters.one.dim_level = g_fighters.two.dim_level = 0.0f;
        mode_change(52);
        g_battle_exit_request = 1;
    }
    if (skip == 0)
        camera_update_continue_view(gs->scene_time);
    else {
        Fighter *opp;
        register Mtx *p;
        float x, z;
        unsigned int k;

        f = gs->player_fighter;
        opp = f->opponent;
        f->input_enabled = 1;
        f->pose_blend_delay = 0;
        opp->ring_edge_mode = 0;
        fighter_place_opponent_ahead(f, 200.0f);
        k = f->buttons_held.u_7888;
        f->buttons_held.u_7888 &= ~0x3c00;
        f->buttons_held.u_7888 |= k >> 2 & 0xc00;
        f->buttons_held.u_7888 |= k << 1 & 0x1000;
        f->buttons_held.u_7888 |= k << 3 & 0x2000;
        p = f->last_root_matrix;
        x = p->x;
        z = p->z;
        cam->distance += (2.0f - cam->distance) * 128 / 4096;
        camera_ease_target(x, cam->target_y, z, 0.125f);
    }
}

int round_leave_for_next_stage(void)
{
    fighter_clear_style_lock();
    mode_change(16);
    mode_set_return_mode(0);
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
        mode_change(1);
        round_set_scene(16);
        fade_start(5, 30);
    }
}

void continue_start(Fighter *f)
{
    Fighter *opp;

    f->continue_state = 1;
    f->continue_timer = 1000;
    g_match.continue_side = f->side;
    opp = f->opponent;
    switch (opp->continue_state) {
    case -1:
    case 1:
        opp->continue_state = 0;
        break;
    }
    if (g_match.scene == 2)
        f->control_type = 1;
    else
        f->control_type = 2;
    match_assign_sides(f);
}

void noop_stub_continue(void)
{
}
