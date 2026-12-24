/* @unit 8c01cd20-8c01d400 -round=zero -speed */
/* The text beside each player's gauge (press start, mode, wins, stage) and the hints about the
   pause menu. */
#include "game/battle.h"
#include "game/sc_ui_defs.h"

#define INFO_PANEL_FIGHT 1 /* g_hud_info_panel_kind */
#define INFO_PANEL_PRACTICE 2

extern System g_system;
extern Fighter g_fighters[2];
extern GameState g_match;
extern int g_hud_info_panel_kind;
extern char k_fmt_press_player_start[], k_str_challenge_me[], k_str_insert_coin[],
    k_str_time_attack[], k_str_survival[], k_str_extra_survival[], k_str_battle_theater[],
    k_str_hud_mission_battle[];
extern char k_str_challenger[], k_str_champion_one_win[], k_fmt_champion_wins_1digit[],
    k_fmt_champion_wins_2digit[], k_fmt_hud_stage_number[], k_fmt_hud_clear_time[],
    k_fmt_hud_win_count[], k_str_team_battle[];
extern char k_fmt_pause_menu_open_centered[], k_fmt_pause_menu_press_start_centered[],
    k_str_pause_menu_open[], k_str_pause_menu[], k_str_press_start_button[], k_str_game_over[],
    k_str_please_wait[], k_fmt_hud_side_text[];
extern char k_fmt_game_over_banner[];
extern void hud_draw(void);
extern void practice_draw_info(void);
extern int input_get_player_port(void);
extern void sprintf(char *buf, char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);

typedef struct {
    char pad[0x440];
    Vec4 v;
} SysV;

/* Draws the text beside one player's gauge. For a side played by the computer it is the invitation to join or the
 * name of the mode; for a human the win streak, the stage number and time, or the number of wins; after a lost
 * continue, GAME OVER or PLEASE WAIT. While the game is paused it blinks by the frame counter that keeps running.
 *
 * show ends as nonzero to draw the text; -1 stands for "only during a fight" on the computer's side. */
void hud_draw_side_text(Fighter *f, float depth)
{
    GameState *match;
    char buffer[256];
    char sub[256];
    char *text = buffer;
    char *subtext = sub;
    int show = 0;
    int id = f->side;
    int sub_color;
    int color = sub_color = SC_COLOR_WHITE;
    System *sys = &g_system;
    int mode;
    int flags;
    int blink;
    int alt;
    int state;
    int count;
    float ten;

    sub[0] = 0;
    buffer[0] = 0;
    mode = sys->paused;
    flags = sys->frame & 64;
    /* Which counter the blinking follows. */
    if (mode == -1) {
        int bits;
        if (0) {
            color = flags;
        } /* SHC regalloc barrier */
        blink = (bits = sys->game_frame) & 32;
        alt = bits & 64;
    } else {
        if (0) {
            id = show;
        } /* SHC regalloc barrier */
        blink = sys->frame_bit_32;
        alt = flags;
    }
    if (0) {
        depth = 1.0f;
    } /* SHC regalloc barrier */
    if (0) {
        id++;
    } /* SHC regalloc barrier */
    ten = 10.0f;
    match = &g_match;
    if (0) {
        sub_color = alt;
    } /* SHC regalloc barrier */
    /* Choose the text for this side. */
    if (f->continue_state != -1) {
        state = match->rule;

        if (0) {
            match->rule = id;
            match->last_is_versus = id;
            match->is_versus = id;
        } /* SHC regalloc barrier */
        if (f->join_locked == 0) {
            switch (f->control_type) {
            /* Computer side: invite a second player, or name the mode. */
            case SC_CONTROL_CPU:
                switch (state) {
                case SC_RULE_ARCADE:
                case SC_RULE_TEAM_BATTLE:
                    if (sys->start_prompt == 0) {
                        if (input_get_player_port() >= 0) {
                            sprintf(buffer, k_fmt_press_player_start, f->player_number);
                            if (f->opponent->control_type == SC_CONTROL_HUMAN && alt)
                                text = k_str_challenge_me;
                        } else {
                            text = k_str_insert_coin;
                        }
                        show = blink;
                    }
                    if (sys->paused)
                        show = 0;
                    break;
                case SC_RULE_TIME_ATTACK:
                    text = k_str_time_attack;
                    show = -1;
                    break;
                case SC_RULE_SURVIVAL:
                    text = k_str_survival;
                    show = -1;
                    break;
                case SC_RULE_EXTRA_SURVIVAL:
                    text = k_str_extra_survival;
                    show = -1;
                    break;
                case SC_RULE_BATTLE_THEATER:
                    text = k_str_battle_theater;
                    if (id == 0)
                        show = -1;
                    break;
                case SC_RULE_MISSION:
                    text = k_str_hud_mission_battle;
                    show = -1;
                    break;
                case SC_RULE_PRACTICE:
                default:
                    break;
                }
                if (show == -1) {
                    if (sys->play_kind == SC_PLAY_IN_GAME)
                        show = 1;
                    else
                        show = 0;
                }
                break;
            /* Human side: wins, stage number or the pause hint. */
            case SC_CONTROL_HUMAN:
                if (sys->play_kind == SC_PLAY_IN_GAME) {
                    switch (state) {
                    case SC_RULE_ARCADE:
                    case SC_RULE_TIME_ATTACK:
                    case SC_RULE_VERSUS:
                        if (match->last_is_versus) {
                            count = f->win_streak;
                            if (count || f->opponent->win_streak) {
                                switch (count) {
                                case 0:
                                    text = k_str_challenger;
                                    break;
                                case 1:
                                    text = k_str_champion_one_win;
                                    break;
                                default:
                                    if (count < 10)
                                        sprintf(buffer, k_fmt_champion_wins_1digit, count);
                                    else
                                        sprintf(buffer, k_fmt_champion_wins_2digit, count);
                                    break;
                                }
                            }
                        } else {
                            sprintf(buffer, k_fmt_hud_stage_number, match->stage_number + 1);
                            color = SC_COLOR_CYAN;
                            sprintf(sub, k_fmt_hud_clear_time, match->total_min, match->total_sec,
                                    match->total_frac);
                            sub_color = SC_COLOR_WHITE;
                        }
                        show = 1;
                        break;
                    case SC_RULE_SURVIVAL:
                    case SC_RULE_EXTRA_SURVIVAL: {
                        int wins;

                        count = 999;
                        wins = f->win_streak;
                        if (wins <= count)
                            count = wins;
                    }
                        if (0) {
                            state = 0;
                        } /* SHC regalloc barrier */
                        sprintf(buffer, k_fmt_hud_win_count, count);

                        show = 1;
                        break;
                    case SC_RULE_TEAM_BATTLE:

                        text = k_str_team_battle;

                        if (match->is_versus) {
                            if (id == 0)
                                show = -1;
                        } else {
                            show = -1;
                        }
                        break;
                    }
                } else if (sys->mode == SC_MODE_CHARACTER_SELECT && sys->pause_allowed) {
                    if (f == &g_fighters[0] && g_fighters[1].control_type == SC_CONTROL_HUMAN) {
                        float y = state == SC_RULE_OPENING_DIRECTION ? ten : 16.0f;
                        if (blink) {
                            if (mode == 1)
                                text_printf_centered(SC_SCREEN_CENTER_X, y,
                                                     k_fmt_pause_menu_open_centered, 2000.00013f,
                                                     1.0f, SC_COLOR_WHITE);
                            else
                                text_printf_centered(SC_SCREEN_CENTER_X, y,
                                                     k_fmt_pause_menu_press_start_centered,
                                                     2000.00013f, 1.0f, SC_COLOR_WHITE);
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
            case SC_CONTROL_NONE:
                break;
            }
        } else {
            switch (state) {
            case SC_RULE_TIME_ATTACK:
            case SC_RULE_TEAM_BATTLE:
            case SC_RULE_VERSUS:
            case SC_RULE_SURVIVAL:
            case SC_RULE_EXTRA_SURVIVAL:
            case SC_RULE_EXHIBITION_THEATER:
            case SC_RULE_CHARACTER_PROFILES:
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
    if (0) {
        alt = 0;
    } /* SHC regalloc barrier */
    /* Hidden behind the info panel; otherwise draw it. */
    if (depth < ten && !match->info_panel_shown)
        show = 0;
    if (show)
        text_printf_centered(f->hud_text_x, (float)((int)sys->hud_text_y + 14), k_fmt_hud_side_text,
                             1.0f, depth, color, text, sub_color, subtext);
}

void hud_show_info_panel(void)
{
    GameState *game = &g_match;
    game->info_panel_shown = game->info_panel_enabled;
}

void hud_hide_info_panel(void)
{
    g_hud_info_panel_kind = 0;
}


void hud_draw_info_text(float depth)
{
    System *sys = &g_system;
    float y;
    Vec4 *v;
    float x;
    if (sys->unk_00F8 != -1) {
        switch (sys->play_kind) {
        case SC_PLAY_IN_GAME:
        case SC_PLAY_MATCH_OVER:
            y = (v = &((SysV *)sys)->v)->w > 1.0f ? 1.0f : v->w;
            break;
        default:
            y = 2000.00013f;
            break;
        }
        hud_draw_side_text(&g_fighters[0], y);
        hud_draw_side_text(&g_fighters[1], y);
        switch (g_hud_info_panel_kind) {
        case INFO_PANEL_FIGHT:
            hud_draw();
            break;
        case INFO_PANEL_PRACTICE:
            practice_draw_info();
            break;
        }
    }
}

void hud_draw_game_over(void)
{
    text_printf_centered(SC_SCREEN_CENTER_X, 229.090909f, k_fmt_game_over_banner, 1.0f,
                         SC_COLOR_WHITE, 2000.00013f);
}
