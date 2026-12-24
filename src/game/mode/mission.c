/* @unit 8c029e40-8c02d1a0 -round=zero -speed */
/* Mission Battle: teams, time and life rules, and the special conditions of each mission. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"


typedef struct {
    char *text;
    unsigned int color;
} Label;
extern Label g_mission_condition_label_table[2][10];

typedef struct {
    char unk_0[24];
    unsigned short angle;
} Spin;
typedef struct Meter {
    float v;
    char pad[60];
} Meter;
typedef struct {
    int val;
    char pad[60];
} Elem64;

extern Fighter g_fighters[2];
extern System g_system;
extern GameState g_match;
extern Select g_battle_mode_work;
extern void mission_notice_init(void);
extern int g_system_skin_override[2];
extern int costume_get_weapon_variant(Fighter *f);
extern void game_time_set(void *p, int a, int n, int b);
extern int g_mission_condition_id;
extern int g_forced_counter_type;
extern float g_ring_edge_margin;
extern Fighter *g_main_player;
extern void fighter_push_character_history(Fighter *f, int n);
extern Fighter *g_rival_fighter;
extern unsigned short character_pick_random(Fighter *f, int n);
extern int costume_get_count(int move);
extern void fighter_clear_character_history(Fighter *f);
extern int rand(void);
extern void fighter_set_life(Fighter *f, float x);
extern float g_stage_effect_depth;
extern float g_mission_wind_angle;
extern int g_mission_condition_flags[2];
extern int g_system_game_frame;
extern void wind_set_direction_angle(float x);
extern float math_wrap_half_turn(float x);
extern float math_fixed12_to_float(int a);
extern void fighter_start_move(Fighter *f, int n);
extern Meter g_mission_edge_fuse[2];
extern int g_match_scene;
extern short *g_stage_center_point;
extern float math_atan2_turns(float x, float z);
extern void effect_spawn_contact_flash(Fighter *f, int n);
extern void charge_reset(Fighter *f);
extern Elem64 g_mission_revival_timers[];
int mission_condition_affects(Fighter *f, int mask, int side);

void mission_set_time_rule(Fighter *f, int a, unsigned int b);
void mission_build_both_teams(void);
void mission_set_ring_edge_rules(Fighter *f, int a);
void mission_set_condition(Fighter *f, int code);

void mission_clear_effects(void)
{
    Fighter *f;

    for (f = &g_fighters[0]; f <= &g_fighters[1]; f++) {
        f->motion_rate = 1.0f;
        f->unk_86BC = 0.0f;
        f->unk_86C0 = 0;
        f->mission_hit_count = 0;
        f->unk_86C8 = 0;
        f->life_steal_on = 0;
        f->floor_slippery = 0;
        g_system.fighter_draw_flags[f->side] = 1;
    }
    g_match.mission_condition = SC_MISSION_NONE;
    g_match.mission_target_kind = 0;
    g_match.unk_0398 = 0;
    g_match.unk_039C = 0;
}

void mission_start(RowTable *row_table)
{
    Fighter *f = g_match.player_fighter;
    Fighter *opp = f->opponent;

    f->rounds_survived = opp->rounds_survived = 0;
    g_battle_mode_work.head.rows = row_table;
    g_match.stage_id = row_table->stage_id;
    mission_clear_effects();
    mission_build_both_teams();
    mission_notice_init();
    mission_set_ring_edge_rules(f, row_table->ring_edge_rules);
    mission_set_condition(f, row_table->condition);
    mission_set_time_rule(f, row_table->seconds, row_table->time_rule);
}

#define COSTUME_METAL 0x80000000

void mission_set_player_member(Fighter *f)
{
    Select *sel = &g_battle_mode_work;
    int i = f->opponent->round_wins;

    f->character.i_5C30 = sel->player_team_characters[i];
    f->costume = sel->player_team_costumes[i];
    f->locked_style = sel->player_team_styles[i];
    if (g_system_skin_override[f->side])
        f->costume |= COSTUME_METAL;
}

void mission_set_enemy_member(Fighter *f)
{
    Fighter *opp = f->opponent;
    int last = opp->round_wins < opp->rounds_to_win - 1 ? opp->round_wins : opp->rounds_to_win - 1;

    f->character.i_5C30 = g_battle_mode_work.enemy_team_characters[last];
    f->costume = g_battle_mode_work.enemy_team_costumes[last];
    f->locked_style = g_battle_mode_work.enemy_team_styles[last];
    if (g_battle_mode_work.enemy_team_metal[last]) {
        f->costume |= COSTUME_METAL;
        g_system.skin_override[f->side] = 1;
    } else {
        g_system.skin_override[f->side] = 0;
    }
    f->weapon_variant = costume_get_weapon_variant(f);
}

void mission_check_member_change(void)
{
    Fighter *f = g_fighters;
    int i;

    for (i = 0; i < 2; i++, f++) {
        int old_character = f->character.i_5C30;
        int old_costume = f->costume;
        int old_weapon = f->weapon_variant;
        int old_style = f->locked_style;

        if (f->control_type == SC_CONTROL_HUMAN)
            mission_set_player_member(f);
        else
            mission_set_enemy_member(f);
        if (old_character == f->character.i_5C30 && old_costume == f->costume &&
            old_weapon == f->weapon_variant && old_style == f->locked_style)
            ;
        if (old_character != f->character.i_5C30)
            f->rounds_since_entry = 0;
        f->character.i_5C30 = old_character;
        f->costume = old_costume;
        f->weapon_variant = old_weapon;
        f->locked_style = old_style;
    }
}

/* The rule for the time of a round: what happens when it runs out in bits 4 to 7, how the next round starts below, and the seconds that it adds above. */
#define RULE_NIBBLE 15
#define RESULT_SHIFT 4
#define SECONDS_SHIFT 8
#define SECONDS_MASK 255
#define MOST_SECONDS 99
#define KEEP_CLOCK 3
#define CONDITION_SLOTS 16
#define LEVEL_BYTE 0xff
#define STAGE_SHIFT 8

void mission_set_time_rule(Fighter *f, int seconds, unsigned int rule)
{
    Select *sel = &g_battle_mode_work;

    sel->mission_seconds = seconds;
    sel->time_up_result = rule >> RESULT_SHIFT & RULE_NIBBLE;
    sel->round_time_rule = rule & RULE_NIBBLE;
    sel->added_seconds = rule >> SECONDS_SHIFT & SECONDS_MASK;
    sel->round_time_ready = 0;
}

void mission_init_round_time(void)
{
    Select *sel = &g_battle_mode_work;
    int rule = sel->round_time_rule;

    if (sel->round_time_ready == 0) {
        GameState *game = &g_match;

        if (game->round_number == 1)
            rule = 0;
        switch (rule) {
        case 0:
            game_time_set(&game->clock, 0, sel->mission_seconds, 0);
            game->round_seconds = sel->mission_seconds;
            break;
        case 1:
            game_time_set(&game->clock, 0, sel->added_seconds, 0);
            game->round_seconds = sel->added_seconds;
            break;
        case 2: {
            int max = MOST_SECONDS;
            int seconds = game->clock_seconds + sel->added_seconds;

            seconds = seconds > max ? max : seconds;
            game_time_set(&game->clock, 0, seconds, 0);
            game->round_seconds = seconds;
            break;
        }
        case KEEP_CLOCK:
            break;
        }
        sel->round_time_ready = 1;
    }
}

void mission_init_round_state(void);
void mission_decode_condition_target(Fighter *f, unsigned int bits, int *kind, int *side);

void mission_init_round_state(void)
{
    Fighter *f;
    int i;
    unsigned int j;

    switch (g_mission_condition_id) {
    case SC_MISSION_HIT_LIMIT:
        g_battle_mode_work.condition_counts[0] = g_battle_mode_work.condition_counts[1] = 0;
        break;
    }
    g_battle_mode_work.enemy_defeats = 0;
    for (f = g_fighters; f <= &g_fighters[1]; f++) {
        f->motion_rate = 1.0f;
        f->unk_86BC = 0.0f;
        f->unk_86C0 = 0;
        f->mission_hit_count = 0;
        f->unk_86C8 = 0;
        f->life_steal_on = 0;
        f->floor_slippery = 0;
        g_system.fighter_draw_flags[f->side] = 1;
    }
    for (i = 0; i < 2; i++) {
        g_battle_mode_work.drift[i].x = g_battle_mode_work.drift[i].y =
            g_battle_mode_work.drift[i].z = 0.0f;
        g_battle_mode_work.drift_decay[i] = 1.0f;
        g_battle_mode_work.max_attack_level[i] = 0;
        for (j = 0; j < CONDITION_SLOTS; j++) {
            g_battle_mode_work.condition_counters[i][j] = 0;
            g_battle_mode_work.condition_values[i][j] = 0.0f;
        }
    }
    g_battle_mode_work.condition_values[0][1] = g_battle_mode_work.condition_values[1][1] = 1.0f;
    g_ring_edge_margin = 0.0f;
    g_forced_counter_type = SC_COUNTER_NONE;
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define RAND(n) ((int)((float)(rand() & 0x7fff) * (n)*0.000030517578125f))

void mission_set_enemy_ai_level(Fighter *f)
{
    Row16 *row = g_battle_mode_work.head.rows->row16;
    int code;

    row += f->opponent->round_wins;
    code = row->codes[1];
    f->ai_difficulty = code & LEVEL_BYTE;
    f->ai_stage = MAX((code >> STAGE_SHIFT & LEVEL_BYTE) - 1, 0);
}

/* The code of a team member: a character in five bits, or flags for a random one, the same one again or a borrowed style. */
#define CODE_RANDOM_BITS 0xfe00
#define CODE_RANDOM 0x8000
#define CODE_REPEAT 0xc0
#define CODE_KIND_BITS 0xe0
#define CODE_CHARACTER_BITS 31
#define CODE_SAME_AS_PLAYER 32
#define CODE_EDGE_MASTER 0x80
#define CODE_METAL 0x100
#define MOST_MEMBERS 8
#define RAND_BITS 0x7fff
#define COSTUME_BIT 16
#define COSTUME_BIT_SHIFT 4
#define COSTUME_WITHOUT_METAL 0x7fffffff

void mission_decode_character_code(Fighter *f, unsigned short code, unsigned short *character,
                                   unsigned short *style)
{
    int kind;

    if (code & CODE_RANDOM_BITS)
        code = CODE_RANDOM;
    kind = code;
    switch (kind) {
    case CODE_RANDOM:
    case CODE_REPEAT:
        return;
    default:
        break;
    }
    kind &= CODE_KIND_BITS;
    code &= CODE_CHARACTER_BITS;
    if (kind & CODE_SAME_AS_PLAYER)
        code = g_main_player->character.i_5C30;
    if (!(kind & CODE_REPEAT)) {
        *character = code;
        *style = 0;
    } else {
        switch (code) {
        case SC_CHAR_EDGE_MASTER:
            code = SC_CHAR_KILIK;
            break;
        case SC_CHAR_INFERNO:
            code = SC_CHAR_NIGHTMARE;
            break;
        }
        *style = code;
        if (kind & CODE_EDGE_MASTER)
            *character = SC_CHAR_EDGE_MASTER;
        else
            *character = SC_CHAR_INFERNO;
    }
    fighter_push_character_history(f, *character);
}

unsigned short mission_pick_random_character(Fighter *f, unsigned short choices,
                                             unsigned short *moves)
{
    unsigned short pick = SC_CHAR_EDGE_MASTER;

    while (pick == SC_CHAR_EDGE_MASTER || pick == SC_CHAR_INFERNO)
        pick = character_pick_random(f, choices);
    return pick;
}

int mission_find_opposing_costume(Fighter *f, int character)
{
    unsigned short *from, *to;
    int i;

    if (f->control_type == SC_CONTROL_CPU) {
        from = g_battle_mode_work.player_team_characters;
        to = g_battle_mode_work.player_team_costumes;
    } else {
        from = g_battle_mode_work.enemy_team_characters;
        to = g_battle_mode_work.enemy_team_costumes;
    }
    for (i = 0; i < f->rounds_to_win; i++, from++, to++)
        if (character == *from)
            return *to + 1;
    return 0;
}

/* Reads the list of character codes of one team. Random entries are drawn here without repeats, and 0xC0 means the
 * same as the one before. The player keeps the chosen costume where it exists; the computer takes a random one, but
 * not the one that the same character wears on the other side. */
void mission_build_team(Fighter *f, unsigned short *codes, unsigned short *moves,
                        unsigned short *levels, unsigned short *kinds, unsigned short *flags)
{
    Fighter *opp = f->opponent;
    int free = f->control_type == SC_CONTROL_CPU;
    int member;

    fighter_clear_character_history(f);
    for (member = 0; member < MOST_MEMBERS; member++) {
        moves[member] = 1;
        levels[member] = 0;
        kinds[member] = 0;
        flags[member] = 0;
    }
    opp->rounds_to_win = 0;
    {
        unsigned short *from = codes;
        unsigned short *move = moves;
        unsigned short *kind = kinds;

        /* Decode the characters; the length of the team is the number of rounds to win. */
        while (*from != 0 && opp->rounds_to_win < MOST_MEMBERS) {
            int code = *from & ~CODE_METAL;
            from++;

            mission_decode_character_code(f, code, move, kind);
            opp->rounds_to_win++;
            move++;
            kind++;
        }
    }
    {
        unsigned short *from = codes;
        unsigned short *move = moves;
        unsigned short *kind = kinds;

        /* Draw the random ones. */
        for (member = 0; member < opp->rounds_to_win; member++, from++, move++, kind++) {
            int code = *from & ~CODE_METAL;

            switch (code) {
            default:
                if (*from & CODE_RANDOM_BITS) {
                    *move = mission_pick_random_character(f, code, moves);
                    *kind = 0;
                    fighter_push_character_history(f, *move);
                }
                break;
            case CODE_REPEAT:
                *move = move[-1];
                *kind = kind[-1];
                fighter_push_character_history(f, *move);
                break;
            }
        }
    }
    {
        unsigned short *from = codes;
        unsigned short *level = levels;
        unsigned short *flag = flags;
        unsigned short *move = moves;

        for (member = 0; member < opp->rounds_to_win; member++, move++, from++, level++, flag++) {
            /* Choose the costumes. */
            int costumes = costume_get_count(*move);

            if (!free) {
                if (costumes > f->costume)
                    *level = f->costume;
                else
                    *level = ((int)((float)(rand() & RAND_BITS) * 2.0f) & COSTUME_BIT) >>
                             COSTUME_BIT_SHIFT;
            } else {
                int last;

                if ((last = mission_find_opposing_costume(f, *move)) != 0) {
                    last--;
                    *level = last;
                    while (*level == last)
                        *level = RAND((float)costumes);
                } else
                    *level = RAND((float)costumes);
            }
            if (*from & CODE_METAL)
                *flag = 1;
            else
                *flag = 0;
        }
    }
}

void mission_build_both_teams(void)
{
    unsigned short code[8];
    register unsigned short *to;
    register Row8 *row8;
    register Row16 *row16;
    register int i;

    g_fighters[0].costume &= COSTUME_WITHOUT_METAL;
    g_fighters[1].costume &= COSTUME_WITHOUT_METAL;
    row8 = g_battle_mode_work.head.rows->row8;
    to = code;
    for (i = 0; i < MOST_MEMBERS; i++, row8++)
        *to++ = row8->code;
    mission_build_team(g_main_player, code, g_battle_mode_work.player_team_characters,
                       g_battle_mode_work.player_team_costumes,
                       g_battle_mode_work.player_team_styles, g_battle_mode_work.player_team_metal);
    row16 = g_battle_mode_work.head.rows->row16;
    to = code;
    for (i = 0; i < MOST_MEMBERS; i++, row16++)
        *to++ = row16->codes[0];
    mission_build_team(g_rival_fighter, code, g_battle_mode_work.enemy_team_characters,
                       g_battle_mode_work.enemy_team_costumes, g_battle_mode_work.enemy_team_styles,
                       g_battle_mode_work.enemy_team_metal);
}

Row16 *mission_get_enemy_row(Fighter *f)
{
    return &g_battle_mode_work.head.rows->row16[f->opponent->round_wins];
}

short mission_get_start_life(Fighter *f)
{
    int i = f->opponent->round_wins;
    RowTable *row_table = g_battle_mode_work.head.rows;

    if (f->control_type == SC_CONTROL_HUMAN)
        return row_table->row8[i].start_life;
    else
        return row_table->row16[i].start_life;
}

short mission_get_next_round_life(Fighter *f)
{
    int i = f->opponent->round_wins;
    RowTable *row_table = g_battle_mode_work.head.rows;

    if (f->control_type == SC_CONTROL_HUMAN)
        return row_table->row8[i].next_round_life;
    else
        return row_table->row16[i].next_round_life;
}

#pragma inline(row16)
static Row16 *row16(Fighter *f)
{
    return &g_battle_mode_work.head.rows->row16[f->opponent->round_wins];
}

/* Life for the next round: a new value, or with bit 15 set an amount that is given back. */
#define LIFE_IS_RECOVERY 0x8000
#define LIFE_AMOUNT_BITS 0x7fff

void mission_init_life_and_power(Fighter *f)
{
    unsigned short start_life = mission_get_start_life(f);
    unsigned short next_life = mission_get_next_round_life(f);
    float life;

    if (f->rounds_survived == 0)
        life = start_life;
    else if (!(next_life & LIFE_IS_RECOVERY))
        life = next_life;
    else
        life = 0.0f;
    if (life > 0.0f)
        fighter_set_life(f, life);
    if (f->control_type == SC_CONTROL_HUMAN) {
        f->defense_scale = f->attack_scale = 1.0f;
    } else {
        Row16 *row = row16(f);

        f->defense_scale = row->defense_scale;
        f->attack_scale = row->attack_scale;
    }
}

void mission_grant_round_recovery(Fighter *f)
{
    unsigned short next_life = mission_get_next_round_life(f);

    if (next_life & LIFE_IS_RECOVERY)
        f->life_recovery = next_life & LIFE_AMOUNT_BITS;
}

/* Rules for the edge of the ring, two bits for each side. */
#define EDGE_OWN_WALL 8
#define EDGE_OPPONENT_WALL 4

void mission_set_ring_edge_rules(register Fighter *f, register int bits)
{
    register Fighter *opp = f->opponent;

    f->ring_edge_rules = 1;
    opp->ring_edge_rules = 1;
    if (bits & 2)
        f->ring_edge_rules &= ~1;
    if (bits & EDGE_OWN_WALL)
        f->ring_edge_rules |= 2;
    if (bits & 1)
        opp->ring_edge_rules &= ~1;
    if (bits & EDGE_OPPONENT_WALL)
        opp->ring_edge_rules |= 2;
}

/* Whom a condition is for: a number in the top three bits; from 4 up it is one side only. */
#define TARGET_SHIFT 29
#define TARGET_ONE_SIDE 4
#define TARGET_RANDOM_SIDE 3
#define RANDOM_SIDE_SCALE 0.0030517578125f /* 100/32768 */
#define CONDITION_NUMBER_MASK 0xfff
#define MOST_LIFE 240.0f
#define LOW_LIFE_SPEED 1.5f

void mission_decode_condition_target(Fighter *f, unsigned int bits, int *kind, int *side)
{
    Fighter *opp = f->opponent;

    bits >>= TARGET_SHIFT;
    if (bits & TARGET_ONE_SIDE) {
        *kind = TARGET_ONE_SIDE;
        switch (bits & ~TARGET_ONE_SIDE) {
        case 1:
            *side = f->side;
            break;
        case 2:
            *side = opp->side;
            break;
        case TARGET_RANDOM_SIDE:
        case 0:
            *side = (int)((float)(rand() & SC_RAND_MAX) * RANDOM_SIDE_SCALE) & 1;
            break;
        }
    } else {
        *kind = bits;
        *side = -1;
    }
}

int mission_condition_affects(Fighter *f, int mask, int side)
{
    if (side != -1) {
        if (side == f->side)
            return 1;
        else
            return 0;
    } else {
        if (f->control_type == SC_CONTROL_HUMAN) {
            if (mask & 1)
                return 1;
            else
                return 0;
        } else {
            if (mask & 2)
                return 1;
            else
                return 0;
        }
    }
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))

void mission_set_condition(Fighter *f, int code)
{
    GameState *game = &g_match;

    mission_decode_condition_target(f, code, &game->mission_target_kind,
                                    &game->mission_target_side);
    game->mission_condition = code & CONDITION_NUMBER_MASK;
    mission_init_round_state();
    if (game->mission_condition == SC_MISSION_SHIFTING_WIND)
        g_mission_wind_angle = 0.0f;
}

/* Labels of the conditions: bits of condition_labels. */
#define LABEL_FAST 4
#define LABEL_SLOW 8
#define LABEL_CHARGE_HEAL 16
#define LABEL_REVIVALS 32
#define LABEL_HITS_LEFT 64
#define LABEL_LIFE_STEAL 128

void mission_apply_low_life_speed(Fighter *f, int on)
{
    float life_lost;

    if (on) {
        if (g_match.scene != SC_SCENE_FIGHT) {
            f->motion_rate = 1.0f;
            return;
        }
        life_lost = (MOST_LIFE - f->life) / MOST_LIFE;
        /* Prevent frontend folding of (1.5f - 1.0f); ROM evaluates 1.5f + (-1.0f) at runtime */
        f->motion_rate = 1.0f + (MIN(LOW_LIFE_SPEED, 2.0f) - 1.0f) * life_lost;
        f->mission_glow = 1;
        if (f->motion_rate > 1.0f)
            g_mission_condition_flags[f->side] |= LABEL_FAST;
    } else
        f->motion_rate = 1.0f;
}

/* Quicksand: a fighter sinks while standing in it and rises when it moves. */
#define QUICKSAND_DEPTH 0.98f
#define QUICKSAND_STAGE_KEY 3187
#define SAND_RISE_AIRBORNE 0.03f
#define SAND_RISE_RUNNING 0.01f
#define SAND_SINK 0.001f
#define SAND_DEEPEST (-0.3f)
#define SAND_DEPTH 0.3f
#define SAND_SLOWEST 0.7f
#define POISON_SAND_RISE_AIRBORNE 0.1f
#define POISON_SAND_RISE_RUNNING 0.03f
#define POISON_SAND_SINK 0.005f
#define POISON_SAND_DAMAGE 0.25f
#define GLOW_POISON 4
#define GLOW_REGEN 3
#define REGEN_PER_FRAME 0.15f
#define DOWN_DAMAGE 300.0f
#define HIT_LIMIT_DAMAGE 15.0f
#define LIFE_STEAL_LABEL_FRAMES 44

void mission_apply_quicksand(Fighter *f, int on)
{
    GameState *game = &g_match;
    float depth;

    g_stage_effect_depth = QUICKSAND_DEPTH;
    g_match.set[1].key[4].unk_0000 = QUICKSAND_STAGE_KEY;
    switch (g_match.scene) {
    case SC_SCENE_INTRO_BOTH:
        return;
    case SC_SCENE_INTRO_NEW_FIGHTER:
        return;
    case SC_SCENE_READY:
        return;
    }
    if (f->airborne || !on)
        f->height_offset += SAND_RISE_AIRBORNE;
    else if (f->is_running)
        f->height_offset += SAND_RISE_RUNNING;
    else
        f->height_offset -= SAND_SINK;
    f->height_offset = MIN(f->height_offset, 0.0f);
    f->height_offset = MAX(SAND_DEEPEST, f->height_offset);
    if (f->airborne == 0 && f->air_flags == 0) {
        depth = -f->height_offset / SAND_DEPTH;
        f->motion_rate = 1.0f - depth * (1.0f - SAND_SLOWEST);
        g_mission_condition_flags[f->side] |= LABEL_SLOW;
    }
}


void mission_apply_poison_quicksand(Fighter *f, int on)
{
    GameState *game = &g_match;
    int mode;
    float depth;

    g_stage_effect_depth = QUICKSAND_DEPTH;
    g_match.set[1].key[4].unk_0000 = QUICKSAND_STAGE_KEY;
    switch (g_match.scene) {
    case SC_SCENE_INTRO_BOTH:
        return;
    case SC_SCENE_INTRO_NEW_FIGHTER:
        return;
    case SC_SCENE_READY:
        return;
    case SC_SCENE_RESULT:
        if (f->defeat_kind)
            return;
        break;
    }
    if (f->airborne || !on)
        f->height_offset += POISON_SAND_RISE_AIRBORNE;
    else if (f->is_running)
        f->height_offset += POISON_SAND_RISE_RUNNING;
    else
        f->height_offset -= POISON_SAND_SINK;
    f->height_offset = MIN(f->height_offset, 0.0f);
    f->height_offset = MAX(-0.5f, f->height_offset);
    if (f->airborne == 0 && f->air_flags == 0 && f->defeat_kind == SC_DEFEAT_NONE) {
        depth = -f->height_offset / 0.5f;
        f->pending_damage += depth * POISON_SAND_DAMAGE;
        if (depth > 0.0f) {
            g_mission_condition_flags[f->side] |= 1;
            f->mission_glow = GLOW_POISON;
        } else {
            f->mission_glow = 0;
        }
    }
}

void mission_apply_wind_push(Fighter *f, int on, float strength)
{
    float sine, cosine;
    int angle;

    if (on) {
        GameState *game = &g_match;

        if (game->scene == SC_SCENE_FIGHT && f->throw_role == SC_THROW_NONE &&
            f->opponent->throw_role == SC_THROW_NONE) {
            angle = (int)(game->fighter_angle * SC_ANGLE_UNITS);
            if (f->side != 0)
                angle -= 0x8000;
            fsca(angle, &sine, &cosine);
            f->pos.x += strength * cosine;
            f->pos.z += strength * sine;
        }
    }
}

void mission_apply_poison(Fighter *f, int on, float x)
{
    if (on) {
        f->mission_glow = 2;
        g_mission_condition_flags[f->side] |= 1;
        if (g_match.scene == SC_SCENE_FIGHT && f->defeat_kind == SC_DEFEAT_NONE)
            f->pending_damage += x;
    }
}

void mission_apply_life_regen(Fighter *f, int on)
{
    if (on) {
        f->mission_glow = GLOW_REGEN;
        g_mission_condition_flags[f->side] |= 2;
        if (g_match.scene == SC_SCENE_FIGHT && f->defeat_kind == SC_DEFEAT_NONE)
            f->life_recovery += REGEN_PER_FRAME;
    }
}

void mission_apply_down_is_death(Fighter *f, int on)
{
    f->attack_scale = 0.0f;
    if (f->lying && f->life > 0.0f)
        f->pending_damage = DOWN_DAMAGE;
}

float mission_get_hit_limit_damage(void)
{
    return HIT_LIMIT_DAMAGE;
}

void mission_apply_life_steal(Fighter *f, int on, float share)
{
    f->life_steal_on = 0;
    if (on && g_match.scene == SC_SCENE_FIGHT) {
        Select *sel = &g_battle_mode_work;

        f->life_steal_on = 1;
        sel->life_steal_scale = share;
        sel->condition_labels[f->side] |= LABEL_LIFE_STEAL;
    }
}

void mission_steal_life(Fighter *f, float x)
{
    if (x > 1.0f && f->defeat_kind == SC_DEFEAT_NONE) {
        Select *sel = &g_battle_mode_work;

        f->life_recovery += x * sel->life_steal_scale;
        sel->condition_counters[f->side][6] = LIFE_STEAL_LABEL_FRAMES;
    }
}

/* Draw flags that leave out the body or the weapon but keep its shadow. */
#define DRAW_WITHOUT_BODY 76
#define DRAW_WITHOUT_WEAPON 74
#define HEAL_HOLD 0.32f
#define HEAL_RISE 0.65f
#define LABEL_BLINK_FRAMES 8
#define CHARGE_SPEED_KEEP 0.999999f
#define CHARGE_SPEED_SCALE 1.5f
#define WAVER_STEP 0.001f
#define WAVER_SIZE 0.30000002f
#define WAVER_MIDDLE 1.1f
#define MOST_ATTACK_LEVEL 15

void mission_apply_invisible_body(Fighter *f, int on)
{
    int side = f->side;

    if (on)
        g_system.fighter_draw_flags[side] = DRAW_WITHOUT_BODY;
    else
        g_system.fighter_draw_flags[side] = 1;
}

void mission_apply_invisible_weapon(Fighter *f, int on)
{
    int side = f->side;

    if (on)
        g_system.fighter_draw_flags[side] = DRAW_WITHOUT_WEAPON;
    else
        g_system.fighter_draw_flags[side] = 1;
}

void mission_apply_charge_heal(Fighter *f, int on)
{
    float x = 0.0f;

    if (on) {
        float y = HEAL_HOLD;
        switch (f->charge_state) {
        case SC_CHARGE_AURA_RISE:
            x = HEAL_RISE;
            break;
        case SC_CHARGE_AURA_FADE:
        case SC_CHARGE_AURA_HOLD:
            x = y;
            break;
        }
        if (x > 0.0f && g_system_game_frame & LABEL_BLINK_FRAMES)
            g_mission_condition_flags[f->side] |= LABEL_CHARGE_HEAL;
        if (g_match.scene == SC_SCENE_FIGHT)
            f->life_recovery += x;
    }
}

void mission_apply_charge_speed(Fighter *f, int on)
{
    Select *sel = &g_battle_mode_work;
    register float *p = &sel->condition_values[f->side][1];
    register float one;
    float k;

    one = 1.0f;
    if (!on) {
        f->motion_rate = one;
        return;
    }
    if (f->reaction || f->throw_role)
        f->motion_rate = one;
    k = CHARGE_SPEED_KEEP;
    switch (f->charge_state) {
    case SC_CHARGE_AURA_RISE:
        f->motion_rate = f->charge_level * CHARGE_SPEED_SCALE;
        *p = one;
        break;
    case SC_CHARGE_AURA_FADE:
    case SC_CHARGE_AURA_HOLD:
        *p = k;
        break;
    }
    f->motion_rate *= *p;
    f->motion_rate = f->motion_rate < one ? one : f->motion_rate;
    if (f->motion_rate > one)
        sel->condition_labels[f->side] |= LABEL_FAST;
}

void mission_apply_wavering_speed(Fighter *f, int on)
{
    float *p = &g_battle_mode_work.condition_values[f->side][2];
    float sine, cosine;

    if (!on || f->throw_role || g_match.scene != SC_SCENE_FIGHT) {
        f->motion_rate = 1.0f;
        *p = 0.0f;
    }
    *p += WAVER_STEP;
    fsca((int)(*p * SC_ANGLE_UNITS), &sine, &cosine);
    f->motion_rate = sine * WAVER_SIZE + WAVER_MIDDLE;
}

#pragma inline(mission_apply_knockback_scale, mission_force_counter_type)
void mission_apply_knockback_scale(Fighter *f, int on, float x)
{
    if (!on)
        f->knockback_scale = 1.0f;
    else
        f->knockback_scale = x;
}

void mission_force_counter_type(Fighter *f, int on, int kind)
{
    if (!on) {
        g_match.forced_counter_type = SC_COUNTER_NONE;
        return;
    }
    g_match.forced_counter_type = kind;
}

void mission_apply_max_attack_level(Fighter *f, int on)
{
    Select *sel = &g_battle_mode_work;

    if (!on) {
        sel->max_attack_level[f->side] = 0;
        return;
    }
    f->attack_power = MOST_ATTACK_LEVEL;
    sel->max_attack_level[f->side] = 1;
}

#define RANDF() ((float)(rand() & 0x7fff) * 0.000030517578125f)

void mission_update_wind_direction(void)
{
    wind_set_direction_angle(g_mission_wind_angle + SC_QUARTER_TURN);
}

/* The wind that shifts: its pull on a fighter in the air and on the ground. */
#define WIND_AIR_STEP 0.002f
#define WIND_AIR_MOST 0.3f
#define WIND_GROUND_STEP 0.001f
#define WIND_GROUND_MOST 0.01f
#define WIND_TURN_STEP 0.0000166666654f /* 1/60000 */
#define WIND_SLOWING 0.2f

void mission_apply_shifting_wind(register Fighter *f)
{
    Vec4 *drift = &g_battle_mode_work.drift[f->side];
    int hit = f->airborne;
    register GameState *game = &g_match;
    float acc, max, speed;
    float sine, cosine;

    game->wind_update = mission_update_wind_direction;
    switch (game->scene) {
    case SC_SCENE_FIGHT:
    case SC_SCENE_KO:
        break;
    default:
        drift->x = drift->y = drift->z = 0.0f;
        return;
    }
    if (f->ringout_state) {
        drift->x = drift->y = drift->z = 0.0f;
        return;
    }
    {
        if (f->throw_role || f->opponent->throw_role)
            hit = 0;
        if (hit) {
            acc = WIND_AIR_STEP;
            max = WIND_AIR_MOST;
        } else {
            acc = WIND_GROUND_STEP;
            max = WIND_GROUND_MOST;
        }
        g_battle_mode_work.wind_phase += WIND_TURN_STEP;
        if (RANDF() < 0.0f)
            g_battle_mode_work.wind_phase = math_wrap_half_turn(RANDF());
        fsca((int)(g_battle_mode_work.wind_phase * SC_ANGLE_UNITS), &sine, &cosine);
        drift->x += acc * sine;
        drift->z += acc * cosine;
        speed = sqrt(drift->x * drift->x + drift->z * drift->z);
        if (speed > max) {
            float x, z;

            speed = max / speed;
            x = drift->x * speed;
            z = drift->z * speed;

            if (hit) {
                drift->x = x;
                drift->z = z;
            } else {
                drift->x -= (drift->x - x) * WIND_SLOWING;
                drift->z -= (drift->z - z) * WIND_SLOWING;
            }
        }
        drift->w = 1.0f;
    }
}

void mission_apply_slippery_floor(Fighter *f, int on)
{
    if (0)
        f->floor_slippery = on; /* SHC regalloc barrier */
    f->floor_slippery = 0;
    if (on)
        f->floor_slippery = 1;
}

/* Sliding on a slippery floor. */
#define SLIDE_EASE_SPEEDING_UP 0.025f
#define SLIDE_EASE 0.01f
#define SLIDE_KEEP 0.9999999f
#define GROUND_FRICTION 0.921875f
#define MOVE_TRIPPED 0x11C0
#define TRIP_DAMAGE 5.0f

void mission_update_slide(Fighter *f)
{
    register Select *sel = &g_battle_mode_work;
    register Vec4 *drift = &sel->drift[f->side];

    if (g_match.mission_condition == SC_MISSION_SLIPPERY_FLOOR) {
        switch (g_match.scene) {
        case SC_SCENE_FIGHT:
        case SC_SCENE_KO:
            break;
        default:
            drift->x = drift->z = 0.0f;
            return;
        }
        if (f->ringout_state)
            f->floor_slippery = 0;
        if (f->floor_slippery) {
            float delta_x = f->last_move_x - drift->x;
            register float delta_z = f->last_move_z - drift->z;
            float change = sqrt(delta_x * delta_x + delta_z * delta_z);
            float k;
            float speed = sqrt(drift->x * drift->x + drift->z * drift->z);

            delta_x -= drift->x;
            delta_z -= drift->z;
            if (change > speed)
                k = SLIDE_EASE_SPEEDING_UP;
            else
                k = SLIDE_EASE;
            drift->x += k * delta_x;
            drift->z += k * delta_z;
            sel->drift_decay[f->side] = SLIDE_KEEP;
            if (f->throw_role)
                drift->w = 0.0f;
            else if (f->airborne == 0)
                drift->w = 1.0f;
            else
                drift->w = 0.0f;
        } else {
            drift->x = drift->z = 0.0f;
        }
    }
}

float fighter_load_ground_friction(Fighter *f)
{
    f->ground_friction = math_fixed12_to_float(((Spin *)f->profile)->angle);
    return GROUND_FRICTION;
}

int mission_has_deadly_rats(void)
{
    GameState *game = &g_match;

    if (game->rule == SC_RULE_MISSION && game->mission_condition == SC_MISSION_RATS)
        return 1;
    return 0;
}

int mission_can_be_tripped(Fighter *f)
{
    if (g_match.scene != SC_SCENE_FIGHT)
        return 0;
    if (f->defeat_kind)
        return 0;
    if (f->lying)
        return 0;
    if (f->throw_role)
        return 0;
    if (f->airborne)
        return 0;
    if (f->move_number == MOVE_TRIPPED)
        return 0;
}

void mission_apply_rat_trip(Fighter *f, int on)
{
    if (mission_can_be_tripped(f) && g_battle_mode_work.condition_counters[f->side][0]) {
        f->damage = TRIP_DAMAGE;
        fighter_start_move(f, MOVE_TRIPPED);
        g_battle_mode_work.condition_counters[f->side][0] = 0;
    }
}


#define ratio(t, k) ((0.0f > (t) ? 0.0f : (t)) / (k))

/* The edge that explodes: a fuse burns faster the nearer the fighter is. */
#define EDGE_MARGIN 2.5f
#define EDGE_FLASH_FRAMES 20
#define MOVE_BLOWN_UP 0x11d4
#define EDGE_DAMAGE 40.0f
#define CENTER_SCALE 1000.0f
#define EDGE_THROW_SPEED 0.1f
#define UNBLOCKABLE_LEVEL 15

void mission_apply_explosive_edge(Fighter *f, int on)
{
    Meter *meter = &g_mission_edge_fuse[f->side];
    float nearness;
    float sine, cosine;

    g_ring_edge_margin = EDGE_MARGIN;
    if (on == 0)
        return;
    if (g_match_scene == SC_SCENE_FIGHT) {
        nearness = ratio(-f->edge_distance + EDGE_MARGIN, EDGE_MARGIN);
        nearness = nearness * nearness;
        meter->v += nearness;
        if (nearness > 0.0f && meter->v >= 0.5f && f->airborne == 0 &&
            f->throw_role == SC_THROW_NONE) {
            short *pos;
            float scale;
            float x, z, angle;

            effect_spawn_contact_flash(f, EDGE_FLASH_FRAMES);
            fighter_start_move(f, MOVE_BLOWN_UP);
            charge_reset(f);
            f->pending_damage = EDGE_DAMAGE;
            scale = CENTER_SCALE;
            pos = g_stage_center_point;
            x = pos[0] / scale - f->root_matrix->x;
            z = pos[1] / scale - f->root_matrix->z;
            angle = math_atan2_turns(x, z);
            fsca((int)(angle * SC_ANGLE_UNITS), &sine, &cosine);
            f->velocity_x = sine * EDGE_THROW_SPEED;
            f->velocity_z = cosine * EDGE_THROW_SPEED;
            meter->v = 0.0f;
        }
    }
}

int mission_check_parry_immunity(Fighter *f)
{
    if (g_match.mission_condition == SC_MISSION_CIRCLE_ENEMY) {
        if (f->control_type == SC_CONTROL_CPU)
            return 1;
        return -1;
    }
    return 0;
}

/* Asks the rule of the mission what to do with a hit on "f". 0 lets the hit work as usual. -1 turns it against the
 * attacker, because the mission asks for another kind of attack; 1 takes away its damage, and 2 ignores it. */
int mission_filter_hit(Fighter *f)
{
    Fighter *opp = f->opponent;
    int is_p2 = f->control_type == SC_CONTROL_CPU;
    int side =
        mission_condition_affects(f, g_match.mission_target_kind, g_match.mission_target_side);

    switch (g_match.mission_condition) {
    case SC_MISSION_CIRCLE_ENEMY:
        if (is_p2)
            return -1;
        break;
    case SC_MISSION_RUN_ATTACK:
        if (is_p2) {
            if (opp->is_running == 0)
                goto ret_m1;
        }
        break;
    case SC_MISSION_CHARGE_ATTACK:
        if (is_p2) {
            switch (opp->charge_state) {
            case SC_CHARGE_AURA_FADE:
            case SC_CHARGE_AURA_HOLD:
                break;
            default:
                return -1;
            }
        }
        break;
    case SC_MISSION_UNBLOCKABLE:
        if (!is_p2)
            return 0;
        if (f->incoming_damage == 0.0f)
            return -1;
        if (opp->attack_power >= UNBLOCKABLE_LEVEL)
            return 0;
        if (f->incoming_attack_code & (SC_HITS_GUARD_STANDING | SC_HITS_GUARD_CROUCHING)) {
        ret_m1:
            return -1;
        }
        break;
    case SC_MISSION_AIR_HITS_ONLY:
        if (side) {
            if (f->airborne == 0 || f->throw_role != SC_THROW_NONE)
                return 1;
        }
        break;
    case SC_MISSION_ATTACK_HEIGHT:
        if (!side)
            return 0;
        if (f->throw_role != SC_THROW_NONE)
            return 0;
        if (opp->attack_power >= UNBLOCKABLE_LEVEL)
            return 0;
        if (f->incoming_attack_code & (SC_HITS_GUARD_STANDING | SC_HITS_GUARD_CROUCHING))
            return 1;
        if (f->incoming_attack_code == SC_HEIGHT_GROUND_ONLY)
            return 1;
        return 0;
    case SC_MISSION_ENEMY_WAVE:
        if (f->control_type == SC_CONTROL_CPU) {
            if (g_mission_revival_timers[f->side].val > 0)
                return 2;
        }
        return 0;
    case SC_MISSION_HIT_LIMIT:
        if (f->mission_hit_count > 0)
            return 2;
        break;
    }
    return 0;
}

int mission_can_control_fighter(Fighter *f)
{
    if (f->control_type == SC_CONTROL_HUMAN) {
        if (f->defeat_kind)
            goto no;
        goto yes;
    }
    if (f->defeat_kind || g_battle_mode_work.condition_counters[f->side][4] > 0) {
    no:
        return 0;
    }
yes:
    return 1;
}

extern void ai_init(Fighter *f);

/* Sixteen directions round the opponent, or four throws from its sides. */
#define DIRECTION_BITS 0xf000
#define DIRECTION_16_SHIFT 12
#define DIRECTION_4_SHIFT 14
#define FOUR_THROW_DAMAGE 60.0f
#define THROW_LABEL_LEFT 120.0f
#define THROW_LABEL_RIGHT 520.0f
#define THROW_LABEL_Y 108.0f
#define THROW_LABEL_STEP 22.0f
#define THROWS 4

void mission_track_circled_directions(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == SC_CONTROL_HUMAN) {
        if (g_match.scene == SC_SCENE_READY) {
            g_battle_mode_work.condition_counters[f->side][2] = 0;
            opp->ai_behavior = SC_DUMMY_STAND;
            ai_init(opp);
        }
        g_battle_mode_work.condition_counters[f->side][2] |=
            1 << (((int)(g_match.fighter_angle * SC_ANGLE_UNITS) & DIRECTION_BITS) >>
                  DIRECTION_16_SHIFT);
    }
}

void mission_init_run_attack_rule(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == SC_CONTROL_HUMAN && g_match.scene == SC_SCENE_READY) {
        opp->ai_behavior = SC_DUMMY_STAND;
        ai_init(opp);
    }
}

void mission_init_charge_attack_rule(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == SC_CONTROL_HUMAN && g_match.scene == SC_SCENE_READY) {
        opp->ai_behavior = SC_DUMMY_OFF;
        opp->ai_difficulty = 0;
        opp->ai_stage = 1;
        ai_init(opp);
    }
}

void mission_init_unblockable_rule(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == SC_CONTROL_HUMAN && g_match.scene == SC_SCENE_READY) {
        opp->ai_behavior = SC_DUMMY_GUARD_ALL;
        ai_init(opp);
    }
}

extern int g_system_blink_8;
extern int g_mission_throw_direction_order[4];
extern char *g_mission_throw_ok_labels[4];
extern char k_fmt_four_throws_text_setup[];
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);

void mission_update_four_throws(Fighter *f)
{
    Fighter *opp = f->opponent;
    int hit = -1;
    int i;
    float x, y;

    if (f->control_type)
        return;
    if (g_match_scene == SC_SCENE_READY) {
        opp->ai_behavior = SC_DUMMY_STAND;
        ai_init(opp);
    }
    if (f->throw_role == SC_THROW_ATTACKER) {
        int bit;

        hit = ((int)(f->motion_base_turn * SC_ANGLE_UNITS) & DIRECTION_BITS) >> DIRECTION_4_SHIFT;
        bit = 1 << hit;
        if (!(g_battle_mode_work.condition_counters[f->side][3] & bit)) {
            opp->life -= FOUR_THROW_DAMAGE;
            g_battle_mode_work.condition_counters[f->side][3] |= bit;
        }
    }
    x = f->side == 0 ? THROW_LABEL_LEFT : THROW_LABEL_RIGHT;
    y = THROW_LABEL_Y;
    text_printf(k_fmt_four_throws_text_setup, 1.0f, SC_COLOR_WHITE);
    for (i = 0; i < THROWS; i++) {
        int dir = g_mission_throw_direction_order[i];

        if (g_battle_mode_work.condition_counters[f->side][3] & 1 << dir) {
            if (dir != hit || g_system_blink_8)
                text_printf_centered(x, y, g_mission_throw_ok_labels[dir]);
        }
        y += THROW_LABEL_STEP;
    }
}

void mission_init_guard_impact_rule(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == SC_CONTROL_HUMAN && g_match_scene == SC_SCENE_READY) {
        opp->ai_behavior = SC_DUMMY_SCRIPT_WB;
        ai_init(opp);
    }
}

extern int g_system_paused;
extern int g_mission_time_rule;
extern int g_match_result_kind;
extern char k_fmt_hit_left[], k_fmt_hits_left[], k_str_mission_blank[];
extern int sprintf(char *buf, char *fmt, ...);
void mission_draw_condition_labels(Fighter *f);
void mission_update_revival(Fighter *f);

/* Strengths of the conditions, per frame. */
#define WIND_PUSH 0.02f
#define POISON_DAMAGE 0.07f
#define POISON_GROUND_DAMAGE 0.13f
#define POISON_SPEED 1.3f
#define POISON_CHARGE_DAMAGE 0.08f
#define HIT_LIMIT 16
#define FEW_HITS_LEFT 5
#define FEW_HITS_BLINK 4
#define LABEL_BLINK_RED 0xffe80000
#define LIFE_STEAL_SHARE 0.7f
#define KNOCKBACK_SCALE 1.8f
#define KNOCKBACK_SCALE_MIXED 1.5f
#define WIND_PUSH_MIXED 0.018f
#define LIFE_STEAL_SHARE_MIXED 0.55f
#define REVIVALS_NEEDED 5
#define END_TIME_UP 4
#define END_GOAL_REACHED 5
#define ALL_DIRECTIONS 0xffff
#define ALL_THROWS 15

/* Applies the special condition of the mission to one fighter, once per frame: poison, wind, quicksand, speed,
 * invisible bodies and so on. "on" tells whether the condition is meant for this fighter. It also sets the labels
 * under the life bars. */
void mission_apply_condition(Fighter *f)
{
#define gs (&g_match)
    int on = mission_condition_affects(f, gs->mission_target_kind, gs->mission_target_side);
    Fighter *opp = f->opponent;
    int side = f->side;
    Select *sel = &g_battle_mode_work;

    {
        /* unused reads: the ROM still loads the opponent pointer */
        float unused;

        unused = opp->motion_rate;
        unused = opp->life;
    }
    sel->condition_labels[side] = 0;
    f->mission_glow = 0;
    switch (gs->mission_condition) {
    case SC_MISSION_ENEMY_WAVE:
        mission_update_revival(f);
        break;
    case SC_MISSION_LOW_LIFE_SPEED:
        mission_apply_low_life_speed(f, on);
        break;
    case SC_MISSION_WAVERING_SPEED:
        mission_apply_wavering_speed(f, on);
        if (on) {
            float rate = f->motion_rate;

            if (rate != 1.0f) {
                if (rate < 1.0f)
                    sel->condition_labels[f->side] |= LABEL_SLOW;
                else
                    sel->condition_labels[f->side] |= LABEL_FAST;
            }
        }
        break;
    case SC_MISSION_QUICKSAND:
        mission_apply_quicksand(f, on);
        break;
    case SC_MISSION_POISON_QUICKSAND:
        mission_apply_poison_quicksand(f, on);
        break;
    case SC_MISSION_WIND:
        mission_apply_wind_push(f, on, WIND_PUSH);
        break;
    case SC_MISSION_POISON:
        mission_apply_poison(f, on, POISON_DAMAGE);
        break;
    case SC_MISSION_POISON_GROUND:
        if (f->airborne == 0)
            mission_apply_poison(f, on, POISON_GROUND_DAMAGE);
        break;
    case SC_MISSION_POISON_SPEED:
        mission_apply_poison(f, on, POISON_DAMAGE);
        if (on) {
            f->motion_rate = POISON_SPEED;
            sel->condition_labels[f->side] |= LABEL_FAST;
        } else
            f->motion_rate = 1.0f;
        break;
    case SC_MISSION_POISON_CHARGE_HEAL:
        mission_apply_poison(f, on, POISON_CHARGE_DAMAGE);
        mission_apply_charge_heal(f, on);
        break;
    case SC_MISSION_CHARGE_SPEED:
        mission_apply_charge_speed(f, on);
        break;
    case SC_MISSION_LIFE_REGEN:
        mission_apply_life_regen(f, on);
        break;
    case SC_MISSION_DOWN_IS_DEATH:
        mission_apply_down_is_death(f, on);
        break;
    case SC_MISSION_HIT_LIMIT: {
        unsigned int *color;
        int hits, rest;
        char *buf;

        hits = sel->condition_counts[side];
        rest = HIT_LIMIT - hits;
        color = &g_mission_condition_label_table[side][6].color;
        sel->condition_labels[f->side] |= LABEL_HITS_LEFT;
        if ((buf = sel->condition_text[side], hits < HIT_LIMIT) &&
            sel->condition_counts[1 - side] < HIT_LIMIT) {
            if (rest < 2)
                sprintf(buf, k_fmt_hit_left, rest);
            else
                sprintf(buf, k_fmt_hits_left, rest);
            if (0) /* SHC regalloc barrier */
                f->profile = buf;
            {
                unsigned int normal = SC_COLOR_WHITE;

                if (0) /* SHC regalloc barrier */
                    f->profile = (char *)color;
                if (rest < FEW_HITS_LEFT && (g_system_game_frame & FEW_HITS_BLINK) == 0) {
                    while (0) /* SHC regalloc barrier */
                        ;
                    *color = LABEL_BLINK_RED;
                } else
                    *color = normal;
            }
        } else {
            if (0) /* SHC regalloc barrier */
                f->unk_7CC0 = hits;
            sprintf(buf, k_str_mission_blank);
        }
    } break;
    case SC_MISSION_LIFE_STEAL:
        mission_apply_life_steal(f, on, LIFE_STEAL_SHARE);
        break;
    case SC_MISSION_SHIFTING_WIND:
        mission_apply_shifting_wind(f);
        break;
    case SC_MISSION_SLIPPERY_FLOOR:
        mission_apply_slippery_floor(f, on);
        break;
    case SC_MISSION_KNOCKBACK:
        mission_apply_knockback_scale(f, on, KNOCKBACK_SCALE);
        break;
    case SC_MISSION_INVISIBLE_BODY:
        mission_apply_invisible_body(f, on);
        break;
    case SC_MISSION_INVISIBLE_WEAPON:
        mission_apply_invisible_weapon(f, on);
        break;
    case SC_MISSION_RATS:
        mission_apply_rat_trip(f, on);
        break;
    case SC_MISSION_EXPLOSIVE_EDGE:
        mission_apply_explosive_edge(f, on);
        break;
    case SC_MISSION_FORCED_COUNTER:
        mission_force_counter_type(f, on, 0);
        break;
    case SC_MISSION_COUNTER_ATTACK_LEVEL:
        mission_force_counter_type(f, on, 0);
        mission_apply_max_attack_level(f, on);
        break;
    case SC_MISSION_CIRCLE_ENEMY:
        mission_track_circled_directions(f);
        break;
    case SC_MISSION_RUN_ATTACK:
        mission_init_run_attack_rule(f);
        break;
    case SC_MISSION_CHARGE_ATTACK:
        mission_init_charge_attack_rule(f);
        break;
    case SC_MISSION_FOUR_THROWS:
        mission_update_four_throws(f);
        break;
    case SC_MISSION_UNBLOCKABLE:
        mission_init_unblockable_rule(f);
        break;
    case SC_MISSION_GUARD_IMPACT:
        mission_init_guard_impact_rule(f);
        break;
    case SC_MISSION_EDGE_WIND:
        mission_apply_explosive_edge(f, on);
        mission_apply_wind_push(f, on, WIND_PUSH);
        break;
    case SC_MISSION_EDGE_KNOCKBACK:
        mission_apply_explosive_edge(f, on);
        mission_apply_knockback_scale(f, on, KNOCKBACK_SCALE_MIXED);
        break;
    case SC_MISSION_KNOCKBACK_WIND:
        mission_apply_knockback_scale(f, on, KNOCKBACK_SCALE_MIXED);
        mission_apply_wind_push(f, on, WIND_PUSH_MIXED);
        break;
    case SC_MISSION_LIFE_STEAL_POISON:
        mission_apply_life_steal(f, on, LIFE_STEAL_SHARE_MIXED);
        mission_apply_poison(f, on, POISON_DAMAGE);
        break;
    }
    if (gs->mission_condition != SC_MISSION_CHARGE_SPEED && f->throw_role)
        f->motion_rate = 1.0f;
    switch (gs->scene) {
    case SC_SCENE_INTRO_BOTH:
    case SC_SCENE_INTRO_NEW_FIGHTER:
    case SC_SCENE_READY:
        f->motion_rate = 1.0f;
        break;
    }
    mission_draw_condition_labels(f);
}

#undef gs
void mission_update_conditions(void)
{
    Fighter *f = g_fighters;
    Fighter *fighter, *end;

    if (g_system_paused) {
        mission_draw_condition_labels(f);
        mission_draw_condition_labels(f + 1);
        return;
    }
    mission_set_ring_edge_rules(g_main_player, g_battle_mode_work.head.rows->ring_edge_rules);
    fighter = f;
    end = fighter + 1;
    for (; f <= end; f++)
        mission_apply_condition(f);
    if (g_match_scene == SC_SCENE_FIGHT)
        g_mission_time_rule = 0;
}

void mission_end_round(Fighter *f, int code, int undo)
{
    g_match_result_kind = f->opponent->defeat_kind = code;
    f->defeat_kind = SC_DEFEAT_NONE;
    if (undo)
        f->round_wins = f->unk_7CC0 = f->rounds_to_win - 1;
}

/* Ends a round by the rule of the mission. With "mode" set it only confirms the win for missions that ask for a
 * certain kind of attack. Otherwise it judges a round whose time has run out, and the missions that are won by
 * reaching a goal. Returns 1 when time decided the round. */
int mission_judge(int mode)
{
    register GameState *game = &g_match;
    Fighter *f = game->player_fighter;
    Fighter *opp = f->opponent;
    int side = f->side;
    int rule = game->mission_condition;
    register Select *sel;

    if (mode) {
        switch (rule) {
        case SC_MISSION_RUN_ATTACK:
        case SC_MISSION_CHARGE_ATTACK:
        case SC_MISSION_UNBLOCKABLE:
            if (opp->defeat_kind)
                game->round_result = SC_RESULT_MISSION_CLEAR;
            return;
        }
    }
    sel = &g_battle_mode_work;
    if (game->time_up) {
        int last;

        if (game->rule != SC_RULE_MISSION)
            last = 0;
        else
            last = rule == SC_MISSION_ENEMY_WAVE;
        if (last) {
            if (0) /* SHC regalloc barrier */
                side = 0;
            if (sel->enemy_defeats >= REVIVALS_NEEDED)
                mission_end_round(f, END_TIME_UP, 1);
            else
                mission_end_round(opp, END_TIME_UP, 1);
        } else {
            switch (sel->time_up_result) {
            case 0:
                goto next;
            case 1:
                mission_end_round(f, END_TIME_UP, 1);
                break;
            case 2:
                mission_end_round(opp, END_TIME_UP, 1);
                break;
            }
        }
        return 1;
    }
next : {
    int *row = sel->condition_counters[side];

    switch (rule) {
    case SC_MISSION_CIRCLE_ENEMY:
        if (row[2] == ALL_DIRECTIONS)
            mission_end_round(f, END_GOAL_REACHED, 1);
        break;
    case SC_MISSION_FOUR_THROWS:
        if (row[3] == ALL_THROWS)
            mission_end_round(f, END_GOAL_REACHED, 1);
        break;
    case SC_MISSION_GUARD_IMPACT:
        if (0) /* SHC regalloc barrier */
            sel->time_up_result = 0;
        switch (opp->reaction) {
        case SC_REACTION_IMPACT_3:
        case SC_REACTION_IMPACT_4:
            mission_end_round(f, END_GOAL_REACHED, 1);
        }
        break;
    }
}
    return 0;
}

int mission_can_offer_continue_bet(void)
{
    Fighter *f = g_match.player_fighter;

    switch (g_match.mission_condition) {
    case SC_MISSION_CONTINUE_BET:
        if (f->round_wins < f->rounds_to_win)
            return 1;
    }
    return 0;
}

extern char k_fmt_mission_condition_label[];

int mission_is_quicksand_rule(void)
{
    switch (g_mission_condition_id) {
    case SC_MISSION_QUICKSAND:
    case SC_MISSION_POISON_QUICKSAND:
        return 1;
    }
    return 0;
}

/* The labels below the life bars. */
#define LABELS_Y 108
#define LABEL_KINDS 32
#define LABEL_INSET 120
#define LABEL_INSET_WIDE 148
#define KIND_SLOW 3
#define KIND_HITS_LEFT 6
#define KIND_LIFE_STEAL 7
#define LABEL_GREEN 228
#define LABEL_BLUE_F 228.0f
#define PULSE_RATE 8.0f
#define SLOW_COLOR_AT 1.4f
#define LABEL_RED 0xffe40000
#define STEAL_BLINK_BIT 8
#define SCREEN_WIDTH 640
#define LABEL_DEPTH 2000.0002f
#define LABEL_STEP 24

/* Draws the labels of the mission's condition below a fighter's life bar. The speed labels pulse with the current
 * speed; label 7 is only shown for a short time and blinks. */
void mission_draw_condition_labels(Fighter *f)
{
    int side = f->side;
    unsigned int mask = g_battle_mode_work.condition_labels[side];
    Label *label = g_mission_condition_label_table[side];
    int y = LABELS_Y;
    int kind;

    for (kind = 0; kind < LABEL_KINDS; kind++, mask >>= 1, label++) {
        int color;
        int offset;

        if ((mask & 1) == 0)
            continue;
        color = label->color;
        offset = LABEL_INSET;
        switch (kind) {
        default:
            break;
        case KIND_HITS_LEFT:
            offset = LABEL_INSET_WIDE;
            break;
        case 2:
        case KIND_SLOW: {
            float rate = f->motion_rate;
            float pulse, unused_c;
            int green = LABEL_GREEN;
            int blue = 0;

            if (rate != 1.0f) {
                g_battle_mode_work.condition_values[side][3] += (rate - 1.0f) / PULSE_RATE;
                fsca((int)(g_battle_mode_work.condition_values[side][3] * SC_ANGLE_UNITS), &pulse,
                     &unused_c);
                pulse = (pulse + 1.0f) / 2.0f;
                pulse = 0.0f > pulse ? 0.0f : pulse;
                pulse = pulse > 1.0f ? 1.0f : pulse;
                if (rate >= 1.0f)
                    blue += pulse * LABEL_BLUE_F;
                else {
                    green -= (SLOW_COLOR_AT - rate) * 128.0f;
                    g_battle_mode_work.condition_values[side][3] = 0.0f;
                }
            }
            color = LABEL_RED | (green << 8 | blue);
        } break;
        case KIND_LIFE_STEAL:
            if (g_battle_mode_work.condition_counters[side][6] > 0) {
                g_battle_mode_work.condition_counters[side][6]--;
                if ((g_battle_mode_work.condition_counters[side][6] & STEAL_BLINK_BIT) == 0)
                    break;
            }
            goto next;
        }
        {
            int x;
            if (side == 0)
                x = offset;
            else
                x = SCREEN_WIDTH - offset;
            text_printf_centered(x, y, k_fmt_mission_condition_label, color, LABEL_DEPTH, 0,
                                 label->text);
        }
    next:
        y += LABEL_STEP;
    }
}

extern void hud_life_chips_reset(Fighter *f);
extern void sound_play_announcer(int n);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float a);
extern void pose_overlay_clear(Fighter *f);
extern void fighter_force_move(Fighter *f, int n);
extern Camera g_camera_state;
typedef struct {
    int color;
    char pad_04[76];
} LabelColor;
extern LabelColor g_mission_revival_label_colors[];
extern char k_str_mission_blank[], k_str_mission_ok[], k_fmt_mission_bonus[],
    k_fmt_mission_revivals_left[];
extern char *strcpy(char *dst, char *src);
void mission_revive_enemy(Fighter *f);
#define ABS(x) ((x) < 0.0f ? -(x) : (x))

void mission_apply_drift(Fighter *f)
{
    int side = f->side;
    Select *sel = &g_battle_mode_work;
    Vec4 *drift = &sel->drift[side];

    if (drift->w == 0.0f)
        return;
    {
        f->pos.x += drift->x;
        f->pos.z += drift->z;
        f->last_pos.x += drift->x;
        f->last_pos.z += drift->z;
        if (f->airborne == 0) {
            float k = sel->drift_decay[side];

            drift->x *= k;
            drift->z *= k;
        }
    }
}

/* An enemy that comes back. */
#define FADE_OUT_FRAMES 120
#define FADE_OUT_FRAMES_F 120.0f
#define FULL_ALPHA_F 255.0f
#define FULL_ALPHA 255
#define SHOW_AGAIN_FRAME 3
#define REVIVE_BLINK_BIT 8
#define RING_SIDE_X 5.0f
#define REVIVE_DISTANCE 7.0f

void mission_update_revival(Fighter *f)
{
    int side = f->side;

    if (f->control_type == SC_CONTROL_CPU) {
        int *color;

        color = &g_mission_revival_label_colors[side].color;
        g_battle_mode_work.condition_labels[f->side] |= LABEL_REVIVALS;
        if (g_battle_mode_work.enemy_defeats == REVIVALS_NEEDED) {
            sprintf(g_battle_mode_work.condition_text[side], k_str_mission_ok);
            *color = SC_COLOR_WHITE;
        } else {
            if (g_battle_mode_work.enemy_defeats > REVIVALS_NEEDED) {
                sprintf(g_battle_mode_work.condition_text[side], k_fmt_mission_bonus,
                        g_battle_mode_work.enemy_defeats - REVIVALS_NEEDED);
                *color = SC_COLOR_YELLOW;
            } else {
                sprintf(g_battle_mode_work.condition_text[side], k_fmt_mission_revivals_left,
                        REVIVALS_NEEDED - g_battle_mode_work.enemy_defeats);
                *color = SC_COLOR_CYAN;
            }
        }
        if (g_battle_mode_work.condition_counters[side][4] > 0) {
            float frames_left, k;

            g_battle_mode_work.condition_counters[side][4]--;
            g_battle_mode_work.condition_counters[side][5] = 0;
            frames_left = g_battle_mode_work.condition_counters[side][4];
            k = FADE_OUT_FRAMES_F;
            g_system.fighter_alpha[side] = frames_left * FULL_ALPHA_F / k;
            if (g_battle_mode_work.condition_counters[side][4] == 0)
                mission_revive_enemy(f);
            f->opponent->attack_phase = f->incoming_attack_phase = SC_ATTACK_IDLE;
            if (g_system.game_frame & REVIVE_BLINK_BIT)
                strcpy(g_battle_mode_work.condition_text[side], k_str_mission_blank);
        } else {
            g_battle_mode_work.condition_counters[side][5]++;
            if (g_match.scene == SC_SCENE_FIGHT) {
                if (g_battle_mode_work.condition_counters[side][5] == SHOW_AGAIN_FRAME)
                    g_system.fighter_alpha[side] = FULL_ALPHA;
            }
        }
    }
}

void mission_count_enemy_defeat(Fighter *f)
{
    int side;

    if (g_match.scene == SC_SCENE_FIGHT && f->control_type == SC_CONTROL_CPU) {
        side = f->side;
        f->defeat_kind = SC_DEFEAT_NONE;
        f->input_enabled = 0;
        if (g_battle_mode_work.condition_counters[side][5] > 0) {
            sound_play_announcer(SC_ANNOUNCE_YOU_WIN);
            g_battle_mode_work.condition_counters[side][4] = FADE_OUT_FRAMES;
            g_battle_mode_work.enemy_defeats++;
            g_battle_mode_work.condition_counters[side][5] = 0;
        }
    }
}

void mission_revive_enemy(Fighter *f)
{
    Fighter *opp = f->opponent;
    float x, angle;
    int dir;

    if (g_match.scene != SC_SCENE_FIGHT)
        return;
    {
        f->life_recovery = 240.0f;
        hud_life_chips_reset(f);
        sound_play_announcer(SC_ANNOUNCE_FIGHT);
        x = opp->pos.x;
        dir = g_system.frame & 1;
        if (x < -RING_SIDE_X)
            dir = 1;
        else if (x > RING_SIDE_X)
            dir = 0;
        if (dir) {
            x += REVIVE_DISTANCE;
            angle = -0.25f;
        } else {
            x += -REVIVE_DISTANCE;
            angle = 0.25f;
        }
        fighter_set_position(f, x, 0.0f, 0.0f, angle);
        pose_overlay_clear(f);
        fighter_force_move(f, 0);
        f->input_enabled = 1;
        opp->last_pos = opp->pos;
    }
}

/* A camera from the side that follows the player. */
#define SIDE_CAMERA_PITCH (-0.0138888881f) /* 5 degrees */
#define SIDE_CAMERA_DISTANCE 4.0f
#define SIDE_CAMERA_EASE 0.2f
#define SIDE_CAMERA_STEP 0.05f
#define SIDE_CAMERA_HEIGHT 1.2f

void mission_update_side_camera(void)
{
    float least_distance;
    GameState *game = &g_match;
    Fighter *f;
    Mtx *root;
    Camera *cam;
    float step;
    float k;
    switch (game->scene) {
    case SC_SCENE_INTRO_BOTH:
        return;
    case SC_SCENE_RESULT:
        return;
    }
    f = game->player_fighter;
    root = f->last_root_matrix;
    if (f->on_right_side)
        k = -1.0f;
    else
        k = 1.0f;
    cam = &g_camera_state;
    cam->mode = SC_CAM_FREE_LOOK;
    cam->yaw = 0.0f;
    cam->pitch = SIDE_CAMERA_PITCH;
    least_distance = SIDE_CAMERA_DISTANCE;
    cam->distance = (least_distance > root->y) ? (least_distance) : (root->y);
    step = ((root->x + k) - cam->target_x) * SIDE_CAMERA_EASE;
    if (!(((step < 0.0f) ? (-step) : (step)) < 0.0f))
        step = (step > SIDE_CAMERA_STEP) ? (SIDE_CAMERA_STEP) : (step);
    else if ((-SIDE_CAMERA_STEP) > step)
        step = -SIDE_CAMERA_STEP;
    else
        step = step;
    cam->target_x += step;
    cam->target_y += SIDE_CAMERA_EASE * ((-cam->target_y) + SIDE_CAMERA_HEIGHT);
    cam->target_z += SIDE_CAMERA_EASE * (root->z - cam->target_z);
}
