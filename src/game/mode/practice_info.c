/* @unit 8c028980-8c0294a0 -round=zero -speed */
/* Life and round rules of a match, and the information board of the practice mode. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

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
typedef struct {
    float x0, y0, x1, y1, z;
} Box;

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
typedef struct {
    char pad[0x28];
    char text[0x100];
} LineWork;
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

/* Levels of the CPU fighter when nothing else decides them. */
#define DEFAULT_DIFFICULTY 3
#define DEFAULT_STAGE 7

/* A level byte: the stage in the low four bits, the difficulty above. */
#define LEVEL_BITS 15
#define DIFFICULTY_SHIFT 4
#define LAST_SURVIVAL_LEVEL 100
#define MOST_ROUNDS 5
#define ATTACK_SCALE 1.2f

void ai_set_difficulty(register Fighter *f)
{
    GameState *game = &g_match;
    Fighter *enemy = f->opponent;
    register int wins;
    unsigned char level;

    f->ai_behavior = game->ai_behavior;
    switch (game->rule) {
    default:
        f->ai_difficulty = game->ai_difficulty;
        f->ai_stage = game->stage_number;
        break;
    case SC_RULE_BATTLE_THEATER:
        f->ai_difficulty = DEFAULT_DIFFICULTY;
        f->ai_stage = DEFAULT_STAGE;
        break;
    case SC_RULE_TIME_ATTACK:
        f->ai_difficulty = 1;
        f->ai_stage = game->stage_number;
        break;
    case SC_RULE_PRACTICE:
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
    case SC_RULE_TEAM_BATTLE:
        level = g_team_ai_stage_table[g_battle_mode_work.team_size[f->side] - 1][enemy->round_wins];
        f->ai_stage = level & LEVEL_BITS;
        f->ai_difficulty = game->ai_difficulty;
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        wins = game->stage_number < LAST_SURVIVAL_LEVEL ? game->stage_number : LAST_SURVIVAL_LEVEL;
        level = g_survival_ai_level_table[wins];
        f->ai_stage = level & LEVEL_BITS;
        f->ai_difficulty = level >> DIFFICULTY_SHIFT & LEVEL_BITS;
        break;
    case SC_RULE_MISSION:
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
    case SC_RULE_TEAM_BATTLE:
        g_fighters[0].rounds_to_win = g_battle_mode_work.team_size[0];
        g_fighters[1].rounds_to_win = g_battle_mode_work.team_size[1];
        g_match.rounds_to_win = MAX(g_fighters[0].rounds_to_win, g_fighters[1].rounds_to_win);
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        g_match.rounds_to_win = g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = 1;
        g_fighters[0].damage_scale = g_fighters[1].damage_scale = 1.0f;
        break;
    case SC_RULE_TIME_ATTACK:
        g_match.rounds_to_win = g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = 2;
        g_fighters[0].damage_scale = g_fighters[1].damage_scale = 1.0f;
        break;
    case SC_RULE_VERSUS:
        g_fighters[0].handicap_scale = g_match.handicap_scale_1p;
        g_fighters[1].handicap_scale = g_match.handicap_scale_2p;
        g_match.rounds_to_win = g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = rounds;
        break;
    case SC_RULE_PRACTICE:
        g_fighters[0].damage_scale = g_fighters[1].damage_scale = 1.0f;
        g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = rounds;
        break;
    case SC_RULE_MISSION:
        g_fighters[0].damage_scale = g_fighters[1].damage_scale = 1.0f;
        break;
    default:
        g_match.rounds_to_win = g_fighters[0].rounds_to_win = g_fighters[1].rounds_to_win = rounds;
        break;
    }
    g_match.max_rounds = g_fighters[0].rounds_to_win + g_fighters[1].rounds_to_win - 1;
    g_match.rounds_to_win = MIN(g_match.rounds_to_win, MOST_ROUNDS);
    if (g_match.rule != SC_RULE_MISSION)
        g_fighters[0].ring_edge_rules = g_fighters[1].ring_edge_rules = 1;
}

void fighter_init_life_and_power(Fighter *f)
{
    unsigned short *p;
    p = (void *)f->profile;
    {
        int start_life = (unsigned short)p[13];
        f->defense_scale = math_fixed12_to_float(start_life);
    }
    f->attack_scale = 1.0f;
    f->knockback_scale = 1.0f;
    switch (g_match.rule) {
    case SC_RULE_ARCADE:
    case SC_RULE_TIME_ATTACK:
        if (f->character.i_5C30 == SC_CHAR_INFERNO && f->control_type == SC_CONTROL_CPU)
            f->attack_scale = ATTACK_SCALE;
    case SC_RULE_EXTRA_SURVIVAL:
    default:
        fighter_set_life(f, SC_MAX_LIFE);
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_TEAM_BATTLE:
        if (f->rounds_since_entry == 0)
            fighter_set_life(f, SC_MAX_LIFE);
        break;
    case SC_RULE_MISSION:
        mission_init_life_and_power(f);
        break;
    }
}

int mode_leave_after_match(void)
{
    switch (g_match.rule) {
    case SC_RULE_VERSUS:
        fighter_clear_skin_overrides();
        mode_change(SC_MODE_CHARACTER_SELECT_INIT);
        return 1;
    case SC_RULE_TEAM_BATTLE:
        mode_change(SC_MODE_RESULT_INIT);
        return 1;
    }
    return 0;
}

int mode_leave_without_continue(void)
{
    switch (g_match.rule) {
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
    case SC_RULE_TEAM_BATTLE:
        mode_change(SC_MODE_RESULT_INIT);
        g_battle_exit_request = 1;
        return 1;
    }
    return 0;
}

#pragma inline(set_board_mode)
static void set_board_mode(int mode)
{
    g_battle_mode_work.record_state = mode;
    g_battle_mode_work.record_time = 0;
}

void practice_reset_info(void)
{
    practice_clear_attack_data();
    set_board_mode(0);
}

/* The panel of practice mode. */
#define HEADING_Y 32.0f
#define LINE_1_Y 48.0f
#define LINE_2_Y 64.0f
#define LINE_3_Y 80.0f
#define LINE_4_Y 96.0f
#define TEXT_DEPTH 2068.9655f
#define RIGHT_PANEL_X 380.0f
#define LEFT_PANEL_X 40.0f
#define HEADING_COLOR 0xffe0e000
#define VALUE_COLOR 0xffe0e0e0
#define HIT_COLOR 0xffe80000
#define LABEL_COLOR 0xff3ae73a
#define BOX_TOP 24.0f
#define BOX_RIGHT 300.0f
#define BOX_BOTTOM 92.0f
#define BOX_DEPTH 1896.5516f
#define BOX_RADIUS 10.0f
#define BOX_COLOR 0x80202020

/* Draws the information of the practice mode: the setting of the opponent at the top right, and the data of the last
 * attack with its type, damage and combo. It also hands changed settings to the computer opponent. */
void practice_draw_info(void)
{
    float value_y = LINE_1_Y;
    float heading_y = HEADING_Y;
    float one = 1.0f;
    void (*show)(char *fmt, ...) = text_printf;
    TextBoard *board = (TextBoard *)&g_battle_mode_work;
    GameState *game = &g_match;
    Fighter *trainee = game->player_fighter;
    Fighter *dummy = game->cpu_fighter;
    unsigned int color;
    char *text;
    unsigned int shade;
    float x;
    LineWork *scratch;
    int hits;

    practice_record_menu_update_replay_item();
    game->winner_side = game->player_side;
    if (game->scene != SC_SCENE_FIGHT)
        pause_menu_close();
    if (game->scene == SC_SCENE_READY)
        g_system_pause_allowed = 1;
    if (g_system_pause_view == 3)
        return;
    if (g_system_paused != 0 || --g_practice_info_timer < 0)
        board->sum = 0.0f;
    if (game->scene == SC_SCENE_READY)
        practice_clear_attack_data();
    switch (board->kind) {
    case 2:
        if (dummy->ai_behavior != -1)
            ai_set_difficulty(dummy);
        break;
    case 0:
        if (dummy->ai_behavior != board->throw_id)
            ai_set_difficulty(dummy);
        break;
    case 1:
        if (dummy->ai_difficulty != board->level || dummy->ai_stage != board->stage)
            ai_set_difficulty(dummy);
        break;
    }
    show(k_fmt_practice_text_setup, TEXT_DEPTH);
    x = RIGHT_PANEL_X;
    switch (board->kind) {
    case 0:
        show(k_fmt_practice_freestyle_label, x, heading_y, one, HEADING_COLOR, one);
        show(k_fmt_practice_value_small, x, value_y, VALUE_COLOR,
             g_practice_stance_names[dummy->ai_behavior]);
        break;
    case 1:
        show(k_fmt_practice_vs_cpu_label, x, heading_y, one, HEADING_COLOR, one);
        show(k_fmt_practice_value_small, x, value_y, VALUE_COLOR,
             g_practice_difficulty_names[dummy->ai_difficulty]);
        show(k_fmt_practice_value, x, LINE_2_Y, VALUE_COLOR,
             g_practice_stage_names[dummy->ai_stage]);
        break;
    case 2:
        show(k_fmt_practice_controller_label, x, heading_y, one, HEADING_COLOR, one);
        break;
    }
    if (board->shown) {
        if (0)
            dummy->ai_behavior = 0; /* SHC regalloc barrier */
        switch (trainee->attack_phase) {
        case SC_ATTACK_IDLE:
            color = SC_COLOR_WHITE;
            break;
        case SC_ATTACK_STARTUP:
            color = SC_COLOR_YELLOW;
            break;
        case SC_ATTACK_ACTIVE:
        case -2:
            color = HIT_COLOR;
            break;
        case SC_ATTACK_RECOVERY:
            color = SC_COLOR_GREEN;
            break;
        }
        text = k_str_practice_empty;
        if (--board->time > 0) {
            scratch = &g_scratch_work;
            text = scratch->text;
            if ((hits = board->hits, hits) > 1)
                sprintf(scratch->text, k_fmt_combo_hits, hits);
            else
                sprintf(scratch->text, k_fmt_combo_single_hit, hits);
            if (0)
                color = 0; /* SHC regalloc barrier */
            shade = board->time & 2 ? SC_COLOR_YELLOW : SC_COLOR_CYAN;
            switch (dummy->counter_kind) {
            case SC_COUNTER_ATTACK:
                strcat(scratch->text, k_str_counter);
                break;
            case SC_COUNTER_RUN:
                strcat(scratch->text, k_str_run_counter);
                text = k_str_run_counter;
                break;
            case SC_COUNTER_BACKDASH:
                strcat(scratch->text, k_str_backdash_counter);
                break;
            }
        } else
            shade = SC_COLOR_WHITE;
        if (0) {
            trainee = dummy;
        } /* SHC regalloc barrier */
        x = LEFT_PANEL_X;
        show(k_fmt_attack_data_heading, x, heading_y, HEADING_COLOR, one, one);
        show(k_fmt_attack_data_type, x, value_y, LABEL_COLOR, color, board->text[trainee->side]);
        show(k_fmt_attack_data_damage, x, LINE_2_Y, LABEL_COLOR, shade, board->last,
             board->rate * 100.0f);
        show(k_fmt_attack_data_total, x, LINE_3_Y, LABEL_COLOR, VALUE_COLOR, board->sum);
        show(k_fmt_attack_data_combo, x, LINE_4_Y, LABEL_COLOR, shade, text);
        {
            Box box;

            box.x0 = heading_y;
            box.y0 = BOX_TOP;
            box.x1 = BOX_RIGHT;
            box.y1 = BOX_BOTTOM;
            box.z = BOX_DEPTH;
            menu_draw_rounded_box(&box, BOX_RADIUS, BOX_COLOR);
        }
    }
    if (0) {
        strcat(text, k_str_counter);
    } /* SHC regalloc barrier */
    if (g_system_paused == 0)
        board->held = 0;
}

void practice_clear_attack_data(void)
{
    register TextBoard *text_board = (TextBoard *)&g_battle_mode_work;
    int i;

    text_board->last = text_board->rate = text_board->sum = 0.0f;
    text_board->time = 0;
    text_board->info_timer = 0;
    text_board->hits = 0;
    for (i = 0; i < 2; i++) {
        text_board->icon[i] = text_board->line[i] = 0;
        text_board->text[i] = k_str_practice_empty;
    }
}
