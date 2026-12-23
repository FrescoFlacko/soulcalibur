/* @unit 8c01cd20-8c01d400 -round=zero -speed */
#include "game/battle.h"

extern System g_system;
extern Fighter g_fighters[2];
extern GameState g_match;
extern int g_hud_info_panel_kind;
extern char k_fmt_press_player_start[], k_str_challenge_me[], k_str_insert_coin[], k_str_time_attack[], k_str_survival[], k_str_extra_survival[], k_str_battle_theater[], k_str_hud_mission_battle[];
extern char k_str_challenger[], k_str_champion_one_win[], k_fmt_champion_wins_1digit[], k_fmt_champion_wins_2digit[], k_fmt_hud_stage_number[], k_fmt_hud_clear_time[], k_fmt_hud_win_count[], k_str_team_battle[];
extern char k_fmt_pause_menu_open_centered[], k_fmt_pause_menu_press_start_centered[], k_str_pause_menu_open[], k_str_pause_menu[], k_str_press_start_button[], k_str_game_over[], k_str_please_wait[], k_fmt_hud_side_text[];
extern char k_fmt_game_over_banner[];
extern void hud_draw(void);
extern void practice_draw_info(void);
extern int input_get_player_port(void);
extern void sprintf(char *buf, char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);

typedef struct { char pad[0x440]; Vec4 v; } SysV;

void hud_draw_side_text(Fighter *f, float t)
{
    GameState *gs;
    char buf[256];
    char sub[256];
    char *text = buf;
    char *subtext = sub;
    int show = 0;
    int id = f->side;
    int sub_color;
    int color = sub_color = 0xffe8e8e8;
    System *sys = &g_system;
    int mode;
    int flags;
    int blink;
    int alt;
    int state;
    int n;
    float ten;

    sub[0] = 0;
    buf[0] = 0;
    mode = sys->paused;
    flags = sys->frame & 64;
    if (mode == -1) {
        int bits;
    if (0) { color = flags; } /* SHC regalloc barrier */
        blink = (bits = sys->game_frame) & 32;
        alt = bits & 64;
    } else {
    if (0) { id = show; } /* SHC regalloc barrier */
        blink = sys->frame_bit_32;
        alt = flags;
    }
    if (0) { t = 1.0f; } /* SHC regalloc barrier */
    if (0) { id++; }
    ten = 10.0f;
    gs = &g_match;
    if (0) { sub_color = alt; } /* SHC regalloc barrier */
    if (f->continue_state != -1) {
        state = gs->rule;
    
    if (0) { gs->rule = id; gs->last_is_versus = id; gs->is_versus = id; } /* SHC regalloc barrier */
        if (f->join_locked == 0) {
            switch (f->control_type) {
            case 1:
                switch (state) {
                case 1:
                case 7:
                    if (sys->start_prompt == 0) {
                        if (input_get_player_port() >= 0) {
                            sprintf(buf, k_fmt_press_player_start, f->player_number);
                            if (f->opponent->control_type == 0 && alt)
                                text = k_str_challenge_me;
                        } else {
                            text = k_str_insert_coin;
                        }
                        show = blink;
                    }
                    if (sys->paused)
                        show = 0;
                    break;
                case 2:
                    text = k_str_time_attack;
                    show = -1;
                    break;
                case 4:
                    text = k_str_survival;
                    show = -1;
                    break;
                case 5:
                    text = k_str_extra_survival;
                    show = -1;
                    break;
                case 12:
                    text = k_str_battle_theater;
                    if (id == 0)
                        show = -1;
                    break;
                case 8:
                    text = k_str_hud_mission_battle;
                    show = -1;
                    break;
                case 6:
                default:
                    break;
                }
                if (show == -1) {
                    if (sys->play_kind == 1)
                        show = 1;
                    else
                        show = 0;
                }
                break;
            case 0:
                if (sys->play_kind == 1) {
                    switch (state) {
                    case 1:
                    case 2:
                    case 3:
                        if (gs->last_is_versus) {
                            n = f->win_streak;
                            if (n || f->opponent->win_streak) {
                                switch (n) {
                                case 0:
                                    text = k_str_challenger;
                                    break;
                                case 1:
                                    text = k_str_champion_one_win;
                                    break;
                                default:
                                    if (n < 10)
                                        sprintf(buf, k_fmt_champion_wins_1digit, n);
                                    else
                                        sprintf(buf, k_fmt_champion_wins_2digit, n);
                                    break;
                                }
                            }
                        } else {
                            sprintf(buf, k_fmt_hud_stage_number, gs->stage_number + 1);
                            color = 0xff00e8e8;
                            sprintf(sub, k_fmt_hud_clear_time, gs->total_min, gs->total_sec, gs->total_frac);
                            sub_color = 0xffe8e8e8;
                        }
                        show = 1;
                        break;
                    case 4:
                    case 5:
                        {
                            int wins;

                            n = 999;
                            wins = f->win_streak;
                            if (wins <= n)
                                n = wins;
                        }
    if (0) { state = 0; } /* SHC regalloc barrier */
                        sprintf(buf, k_fmt_hud_win_count, n);
    
                        show = 1;
                        break;
                    case 7:
    
                        text = k_str_team_battle;
    
                        if (gs->is_versus) {
                            if (id == 0)
                                show = -1;
                        } else {
                            show = -1;
                        }
                        break;
                    }
                } else if (sys->mode == 15 && sys->pause_allowed) {
                    if (f == &g_fighters[0] && g_fighters[1].control_type == 0) {
                        float y = state == 15 ? ten : 16.0f;
                        if (blink) {
                            if (mode == 1)
                                text_printf_centered(320.0f, y, k_fmt_pause_menu_open_centered, 2000.00013f, 1.0f, 0xffe8e8e8);
                            else
                                text_printf_centered(320.0f, y, k_fmt_pause_menu_press_start_centered, 2000.00013f, 1.0f, 0xffe8e8e8);
                        }
                    } else if (f->opponent->control_type) {
                        if (mode == 1)
                            text = k_str_pause_menu_open;
                        else if (alt)
                            text = k_str_pause_menu;
                        else
                            text = k_str_press_start_button;
                        show = blink;
                    }
                }
                break;
            case 2:
                break;
            }
        } else {
            switch (state) {
            case 2:
            case 7:
            case 3:
            case 4:
            case 5:
            case 11:
            case 13:
                break;
            default:
                if (f->join_locked == 1) {
                    if (flags)
                        text = k_str_game_over;
                    else
                        text = k_str_please_wait;
                    show = blink;
                }
                break;
            }
        }
    }
    if (0) { alt = 0; } /* SHC regalloc barrier */
    if (t < ten && !gs->info_panel_shown)
        show = 0;
    if (show)
        text_printf_centered(f->hud_text_x, (float)((int)sys->hud_text_y + 14), k_fmt_hud_side_text, 1.0f, t, color, text, sub_color, subtext);
}

void hud_show_info_panel(void)
{
    GameState *gs = &g_match;
    gs->info_panel_shown = gs->info_panel_enabled;
}

void hud_hide_info_panel(void)
{
    g_hud_info_panel_kind = 0;
}


void hud_draw_info_text(float t)
{
    System *sys = &g_system;
    float y;
    Vec4 *v;
    float x;
    if (sys->unk_00F8 != -1) {
        switch (sys->play_kind) {
        case 1:
        case 2:
            y = (v = &((SysV *)sys)->v)->w > 1.0f ? 1.0f : v->w;
            break;
        default:
            y = 2000.00013f;
            break;
        }
        hud_draw_side_text(&g_fighters[0], y);
        hud_draw_side_text(&g_fighters[1], y);
        switch (g_hud_info_panel_kind) {
        case 1:
            hud_draw();
            break;
        case 2:
            practice_draw_info();
            break;
        }
    }
}

void hud_draw_game_over(void)
{
    text_printf_centered(320.0f, 229.090909f, k_fmt_game_over_banner, 1.0f, 0xffe8e8e8, 2000.00013f);
}


