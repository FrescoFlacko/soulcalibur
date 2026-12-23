/* @unit 8c028980-8c0294a0 -round=zero -speed */
#include "game/battle.h"

typedef struct {
    int kind;
    int throw_id;
    int pad_8;
    int stage;
    int level;
    int shown;
    int pad_18;
    int held;
    int pad_20[2];
    int at_28;
    int at_2C;
    char pad_30[0x1E4];
    float last;
    float rate;
    float sum;
    int time;
    int info_timer;
    int kinds[2], icon[2], line[2];
    char *text[2];
    int hits;
} TextBoard;
typedef struct { float x0, y0, x1, y1, z; } Box;

extern GameState g_match;
extern Select g_battle_mode_work;
extern unsigned char g_survival_ai_level_table[];
extern unsigned char g_team_ai_stage_table[][8];
extern void mission_set_enemy_ai_level(Fighter *f);
extern void ai_init(Fighter *f);
extern Fighter g_fighters[2];
extern System g_system;
extern int g_battle_exit_request;
extern int g_system_pause_allowed;
extern int g_system_pause_view;
extern int g_system_paused;
extern int g_practice_info_timer;
typedef struct { char pad[0x28]; char text[0x100]; } LineWork;
extern LineWork g_scratch_work;
extern char *g_practice_stance_names[];
extern char *g_practice_difficulty_names[];
extern char *g_practice_stage_names[];
extern char k_fmt_practice_text_setup[];
extern char k_fmt_practice_freestyle_label[];
extern char k_fmt_practice_value_small[];
extern char k_fmt_practice_vs_cpu_label[];
extern char k_fmt_practice_value[];
extern char k_fmt_practice_controller_label[];
extern char k_str_practice_empty[];
extern char k_fmt_combo_hits[];
extern char k_fmt_combo_single_hit[];
extern char k_str_counter[];
extern char k_str_run_counter[];
extern char k_str_backdash_counter[];
extern char k_fmt_attack_data_heading[];
extern char k_fmt_attack_data_type[];
extern char k_fmt_attack_data_damage[];
extern char k_fmt_attack_data_total[];
extern char k_fmt_attack_data_combo[];
extern float math_fixed12_to_float(int angle);
extern void fighter_set_life(Fighter *f, float x);
extern void mission_init_life_and_power(Fighter *f);
extern void fighter_clear_skin_overrides(void);
extern void mode_change(int n);
extern void practice_record_menu_update_replay_item(void);
extern void pause_menu_close(void);
extern void text_printf(char *fmt, ...);
extern int sprintf(char *buf, char *fmt, ...);
extern char *strcat(char *to, const char *from);
extern void menu_draw_rounded_box(Box *box, float z, unsigned int color);
void ai_set_difficulty(register Fighter *f);
void practice_clear_attack_data(void);

void ai_set_difficulty(register Fighter *f)
{
    GameState *gs = &g_match;
    Fighter *enemy = f->opponent;
    register int v;
    unsigned char c;

    f->ai_behavior = gs->ai_behavior;
    switch (gs->rule) {
        default:
            f->ai_difficulty = gs->ai_difficulty;
            f->ai_stage = gs->stage_number;
            break;
        case 12:
            f->ai_difficulty = 3;
            f->ai_stage = 7;
            break;
        case 2:
            f->ai_difficulty = 1;
            f->ai_stage = gs->stage_number;
            break;
        case 6:
            switch (g_battle_mode_work.head.mode) {
                case 0:
                    f->ai_behavior = g_battle_mode_work.ai_behavior;
                    break;
                case 2:
                    f->ai_behavior = -1;
                    break;
                case 1:
                    f->ai_behavior = 0;
                    break;
            }
            f->ai_stage = g_battle_mode_work.ai_stage;
            f->ai_difficulty = g_battle_mode_work.ai_difficulty;
            break;
        case 7:
            c = g_team_ai_stage_table[g_battle_mode_work.team_size[f->side] - 1][enemy->round_wins];
            f->ai_stage = c & 15;
            f->ai_difficulty = gs->ai_difficulty;
            break;
        case 4:
        case 5:
            v = gs->stage_number < 100 ? gs->stage_number : 100;
            c = g_survival_ai_level_table[v];
            f->ai_stage = c & 15;
            f->ai_difficulty = c >> 4 & 15;
            break;
        case 8:
            mission_set_enemy_ai_level(f);
            break;
    }
    ai_init(f);
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))

void match_apply_round_rules(void)
{
    int rounds;
    float life;

    if (g_match.is_versus == 0) {
        rounds = g_match.solo_rounds;
        life = g_match.solo_damage_scale;
    } else {
        rounds = g_match.versus_rounds;
        life = g_match.versus_damage_scale;
    }
    if (g_system.demo_kind)
        life = 0.0f;
    else if (g_system.play_kind)
        g_system.settings_changed = 1;
    g_fighters[0].handicap_scale = g_fighters[1].handicap_scale = 1.0f;
    g_fighters[0].damage_scale = g_fighters[1].damage_scale = life;
    switch (g_match.rule) {
    case 7:
        g_fighters[0].rounds_to_win = g_battle_mode_work.team_size[0];
        g_fighters[1].rounds_to_win = g_battle_mode_work.team_size[1];
        g_match.rounds_to_win = MAX(g_fighters[0].rounds_to_win, g_fighters[1].rounds_to_win);
        break;
    case 4:
    case 5:
        g_match.rounds_to_win = g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = 1;
        g_fighters[0].damage_scale = g_fighters[1].damage_scale = 1.0f;
        break;
    case 2:
        g_match.rounds_to_win = g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = 2;
        g_fighters[0].damage_scale = g_fighters[1].damage_scale = 1.0f;
        break;
    case 3:
        g_fighters[0].handicap_scale = g_match.handicap_scale_1p;
        g_fighters[1].handicap_scale = g_match.handicap_scale_2p;
        g_match.rounds_to_win = g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = rounds;
        break;
    case 6:
        g_fighters[0].damage_scale = g_fighters[1].damage_scale = 1.0f;
        g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = rounds;
        break;
    case 8:
        g_fighters[0].damage_scale = g_fighters[1].damage_scale = 1.0f;
        break;
    default:
        g_match.rounds_to_win = g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = rounds;
        break;
    }
    g_match.max_rounds = g_fighters[0].rounds_to_win + g_fighters[1].rounds_to_win - 1;
    g_match.rounds_to_win = MIN(g_match.rounds_to_win, 5);
    if (g_match.rule != 8)
        g_fighters[0].ring_edge_rules = g_fighters[1].ring_edge_rules = 1;
}

void fighter_init_life_and_power(Fighter *f)
{
    unsigned short *p;
    p = (void *)f->profile;
    {
        int n = (unsigned short)p[13];
        f->defense_scale = math_fixed12_to_float(n);
    }
    f->attack_scale = 1.0f;
    f->knockback_scale = 1.0f;
    switch (g_match.rule) {
    case 1:
    case 2:
        if (f->character.i_5C30 == 19 && f->control_type == 1)
            f->attack_scale = 1.2f;
    case 5:
    default:
        fighter_set_life(f, 240.0f);
        break;
    case 4:
    case 7:
        if (f->rounds_since_entry == 0)
            fighter_set_life(f, 240.0f);
        break;
    case 8:
        mission_init_life_and_power(f);
        break;
    }
}

int mode_leave_after_match(void)
{
    switch (g_match.rule) {
    case 3:
        fighter_clear_skin_overrides();
        mode_change(14);
        return 1;
    case 7:
        mode_change(38);
        return 1;
    }
    return 0;
}

int mode_leave_without_continue(void)
{
    switch (g_match.rule) {
    case 4:
    case 5:
    case 7:
        mode_change(38);
        g_battle_exit_request = 1;
        return 1;
    }
    return 0;
}

#pragma inline(set_board_mode)
static void set_board_mode(int n)
{
    g_battle_mode_work.record_state = n;
    g_battle_mode_work.record_time = 0;
}

void practice_reset_info(void)
{
    practice_clear_attack_data();
    set_board_mode(0);
}

void practice_draw_info(void)
{
    float y2 = 48.0f;
    float y1 = 32.0f;
    float one = 1.0f;
    void (*show)(char *fmt, ...) = text_printf;
    TextBoard *t = (TextBoard *)&g_battle_mode_work;
    GameState *gs = &g_match;
    Fighter *foe = gs->player_fighter;
    Fighter *f = gs->cpu_fighter;
    unsigned int color;
    char *text;
    unsigned int shade;
    float x;
    LineWork *w;
    int n;

    practice_record_menu_update_replay_item();
    gs->winner_side = gs->player_side;
    if (gs->scene != 1)
        pause_menu_close();
    if (gs->scene == 0)
        g_system_pause_allowed = 1;
    if (g_system_pause_view == 3)
        return;
    if (g_system_paused != 0 || --g_practice_info_timer < 0)
        t->sum = 0.0f;
    if (gs->scene == 0)
        practice_clear_attack_data();
    switch (t->kind) {
    case 2:
        if (f->ai_behavior != -1)
            ai_set_difficulty(f);
        break;
    case 0:
        if (f->ai_behavior != t->throw_id)
            ai_set_difficulty(f);
        break;
    case 1:
        if (f->ai_difficulty != t->level || f->ai_stage != t->stage)
            ai_set_difficulty(f);
        break;
    }
    show(k_fmt_practice_text_setup, 2068.9655f);
    x = 380.0f;
    switch (t->kind) {
    case 0:
        show(k_fmt_practice_freestyle_label, x, y1, one, 0xffe0e000, one);
        show(k_fmt_practice_value_small, x, y2, 0xffe0e0e0, g_practice_stance_names[f->ai_behavior]);
        break;
    case 1:
        show(k_fmt_practice_vs_cpu_label, x, y1, one, 0xffe0e000, one);
        show(k_fmt_practice_value_small, x, y2, 0xffe0e0e0, g_practice_difficulty_names[f->ai_difficulty]);
        show(k_fmt_practice_value, x, 64.0f, 0xffe0e0e0, g_practice_stage_names[f->ai_stage]);
        break;
    case 2:
        show(k_fmt_practice_controller_label, x, y1, one, 0xffe0e000, one);
        break;
    }
    if (t->shown) {
        if (0) f->ai_behavior = 0; /* SHC regalloc barrier */
        switch (foe->attack_phase) {
        case 0:
            color = 0xffe8e8e8;
            break;
        case 1:
            color = 0xffe8e800;
            break;
        case 2:
        case -2:
            color = 0xffe80000;
            break;
        case -1:
            color = 0xff00e800;
            break;
        }
        text = k_str_practice_empty;
        if (--t->time > 0) {
            w = &g_scratch_work;
            text = w->text;
            if ((n = t->hits, n) > 1)
                sprintf(w->text, k_fmt_combo_hits, n);
            else
                sprintf(w->text, k_fmt_combo_single_hit, n);
            if (0) color = 0; /* SHC regalloc barrier */
            shade = t->time & 2 ? 0xffe8e800 : 0xff00e8e8;
            switch (f->counter_kind) {
            case 0:
                strcat(w->text, k_str_counter);
                break;
            case 1:
                strcat(w->text, k_str_run_counter);
                text = k_str_run_counter;
                break;
            case 2:
                strcat(w->text, k_str_backdash_counter);
                break;
            }
        } else
            shade = 0xffe8e8e8;
        if (0) { foe = f; } /* SHC regalloc barrier */
        x = 40.0f;
        show(k_fmt_attack_data_heading, x, y1, 0xffe0e000, one, one);
        show(k_fmt_attack_data_type, x, y2, 0xff3ae73a, color, t->text[foe->side]);
        show(k_fmt_attack_data_damage, x, 64.0f, 0xff3ae73a, shade, t->last, t->rate * 100.0f);
        show(k_fmt_attack_data_total, x, 80.0f, 0xff3ae73a, 0xffe0e0e0, t->sum);
        show(k_fmt_attack_data_combo, x, 96.0f, 0xff3ae73a, shade, text);
        {
            Box box;

            box.x0 = y1;
            box.y0 = 24.0f;
            box.x1 = 300.0f;
            box.y1 = 92.0f;
            box.z = 1896.5516f;
            menu_draw_rounded_box(&box, 10.0f, 0x80202020);
        }
    }
    if (0) { strcat(text, k_str_counter); } /* SHC regalloc barrier */
    if (g_system_paused == 0)
        t->held = 0;
}

void practice_clear_attack_data(void)
{
    register TextBoard *t = (TextBoard *)&g_battle_mode_work;
    int i;

    t->last = t->rate = t->sum = 0.0f;
    t->time = 0;
    t->info_timer = 0;
    t->hits = 0;
    for (i = 0; i < 2; i++) {
        t->icon[i] = t->line[i] = 0;
        t->text[i] = k_str_practice_empty;
    }
}

