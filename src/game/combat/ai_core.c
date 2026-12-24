/* @unit 8c0957e0-8c098a40 -round=zero -speed */
/* Computer player: its work data, how it sees the opponent, move scripts and quick reactions. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"
#define fabsf(x) _builtin_fabsf(x)

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    short x, z;
} Spot;
typedef struct {
    float m[12];
    float x, y, z, w;
} Bone;
typedef struct {
    char unk_0000[0x1D4];
    Bone *now, *last;
    char unk_01DC[17884 - 0x1DC];
} Record;
typedef struct {
    char unk_00[6];
    signed char start_frame;
} Hit;
typedef struct {
    unsigned short *move;
    unsigned short level;
    short cooldown, frame;
    unsigned short character;
} Choice;
typedef struct {
    unsigned short *move;
    unsigned int need;
} Step;
typedef struct {
    Step v[17];
} Steps;
typedef struct {
    int v[4];
} Odds;
typedef struct {
    short a, b, c, d;
} Slot;
typedef struct {
    char unk_000[256];
    Slot slots[16];
} SlotWork;

/* What the computer player works with; one for each side. */
typedef struct {
    short side;
    short level;
    unsigned short personality;
    short base_hold_time;
    unsigned short base_skill;
    unsigned short base_react_threshold;
    unsigned short base_guard_threshold;
    short mode;
    short registers[8];
    short counters[8];
    unsigned short unk_30;
    unsigned short unk_32;
    unsigned short script_level;
    unsigned short script_heights;
    unsigned short move;
    unsigned short special_stance;
    char unk_3C[0x42 - 0x3C];
    short character;
    unsigned short threat_flags;
    short guard_chosen;
    unsigned short threat_distance;
    short opponent_angle;
    short opponent_angle_abs;
    unsigned short opponent_direction;
    short opponent_direction_signed;
    unsigned short opponent_facing;
    short opponent_facing_signed;
    unsigned short opponent_state_flags;
    unsigned short state_flags;
    short attack_result;
    short opponent_attack_result;
    short distance_speed;
    unsigned short range_margin;
    unsigned short guard_chance_low;
    unsigned short guard_chance_high;
    unsigned short skill;
    unsigned short react_threshold;
    unsigned short guard_threshold;
    short pause_frames;
    unsigned short guard_rate;
    unsigned short aggression;
    unsigned short impact_rate;
    unsigned short reach;
    unsigned short opponent_reach;
    unsigned short guard_chance;
    unsigned short peak_guard_chance;
    unsigned short opponent_move_uses;
    short confidence;
    short distance;
    char edge_probe[0x8A - 0x82];
    short opponent;
    int opponent_press_rate;
    int opponent_presses;
    short unk_94;
    short last_move;
    char unk_98[0x9A - 0x98];
    short base_aggression;
    short base_guard_rate;
    short won_easily;
    short limb_reach_checked;
    short input_delay;
    short taunting;
    unsigned short decision_source;
    unsigned int guard_updates;
    unsigned short **script_table;
    unsigned short *script_start;
    unsigned short *script;
    unsigned short *script_return;
    int script_input;
    unsigned short turn_buttons;
    unsigned short block_buttons;
    float script_wait;
    short unk_C8;
    char unk_CA[0xCC - 0xCA];
    unsigned short script_kind;
    unsigned short script_interruptible;
    unsigned short opening_count;
    short skill_bonus;
    short base_guard_chance_low;
    short base_guard_chance_high;
    short base_input_delay;
    short threat_phase;
    char unk_DC[0xE0 - 0xDC];
    short decision_cooldown;
    short base_range_margin;
    short victory_delay;
    char unk_E6[0xE8 - 0xE6];
    int script_op;
    int last_attack;
    int last_reaction;
    char unk_F4[0xF8 - 0xF4];
    int hold_buttons;
    float hold_time;
    char unk_100[0x1A0 - 0x100];
    Spot opponent_joints[46];
    Vec4 opponent_limb_ends[8];
    float speed_x;
    float speed_y;
    char unk_2E0[0x2E8 - 0x2E0];
    short burst_count;
    char unk_2EA[0x2F0 - 0x2EA];
    int draw_burst_counter;
    char unk_2F4[0x2F8 - 0x2F4];
    int range_shift;
} Entry; /* 0x2FC bytes */

typedef struct {
    unsigned short player;
    char unk_002[110];
    unsigned short power; /* 0x70 */
    char unk_072[16];
    short hits[3]; /* 0x82 */
    char unk_088[74];
    short skill_bonus;
} Attack;
typedef struct {
    int react_threshold;
    short guard_threshold, unk_06, skill, unk_0A;
    short guard_rate, aggression, impact_rate, guard_chance_low, guard_chance_high;
    unsigned short unk_16;
    short hold_time, input_delay, range_margin, unk_1E;
} Level;
typedef struct {
    signed char level, column;
} Rank;
typedef struct {
    int move, unk_04;
    short frame;
} Move;
typedef struct {
    char unk_000[0x64];
    int rule; /* 0x64 */
    char unk_068[0x70 - 0x68];
    int round_number;
    char unk_074[0x130 - 0x74];
    int solo_rounds;
} Game;

typedef struct Body Body;
struct Body {
    char unk_00[0x5C0C];
    int side;
    char unk_5C10[0x5C1C - 0x5C10];
    int ai_difficulty;
    int ai_stage;
    char unk_5C24[0x5C30 - 0x5C24];
    int character;
    char unk_5C34[0x5CBC - 0x5C34];
    int moveset;
    char unk_5CC0[0x5CC4 - 0x5CC0];
    int move_family;
    char unk_5CC8[0x5CE4 - 0x5CC8];
    int on_right_side;
    char unk_5CE8[0x5CEC - 0x5CE8];
    int win_run;
    char unk_5CF0[0x5D38 - 0x5CF0];
    Body *opponent;
    char unk_5D3C[0x5DB0 - 0x5D3C];
    float *root_matrix;
    char unk_5DB4[0x5DB8 - 0x5DB4];
    Mtx *last_root_matrix;
    char unk_5DBC[0x7888 - 0x5DBC];
    int buttons_held;
    int buttons_mirrored;
    int buttons_pressed;
    char unk_7894[0x78DC - 0x7894];
    float height_offset;
    char unk_78E0[0x7908 - 0x78E0];
    float heading;
    float body_angle;
    float turn_pending;
    float motion_base_turn;
    float opponent_angle;
    float opponent_angle_abs;
    char unk_7920[0x7958 - 0x7920];
    int homing_window;
    char unk_795C[0x7978 - 0x795C];
    int homing_active;
    char unk_797C[0x7AA0 - 0x797C];
    int early_end_frame;
    char unk_7AA4[0x7AC4 - 0x7AA4];
    float last_frame;
    char unk_7AC8[0x7C04 - 0x7AC8];
    Hit *attack;
    char unk_7C08[0x7C3C - 0x7C08];
    int move_number;
    char unk_7C40[0x7C48 - 0x7C40];
    int move_flags;
    char unk_7C4C[0x7C54 - 0x7C4C];
    int is_running;
    int reaction;
    char unk_7C5C[0x7C64 - 0x7C5C];
    int crouching;
    int lying;
    int airborne;
    char unk_7C70[0x7C7C - 0x7C70];
    int throw_role;
    int guard;
    char unk_7C84[0x7C90 - 0x7C84];
    int attack_phase;
    char unk_7C94[0x7D20 - 0x7C94];
    int charge_goal;
    int charge_state;
    char unk_7D28[0x7D54 - 0x7D28];
    float life;
    char unk_7D58[0x7D84 - 0x7D58];
    float attack_damage;
    char unk_7D88[0x7D90 - 0x7D88];
    unsigned int *incoming_attack;
    char unk_7D94[0x7DEC - 0x7D94];
    int attack_swing;
    char unk_7DF0[0x7E3C - 0x7DF0];
    float stun_time;
    char unk_7E40[0x7F24 - 0x7E40];
    int attack_power;
    char unk_7F28[0x8690 - 0x7F28];
    Vec3 tracked;
    char unk_869C[0x86B8 - 0x869C];
    float motion_rate;
    char unk_86BC[0x86DC - 0x86BC];
};

extern Entry g_ai_work[];
extern Body g_fighters[];
extern Game g_match;
extern int g_cmdlist_demo_state;
extern int g_system_demo_kind;
extern Level g_ai_level_tuning[][8];
extern Level g_ai_high_level_tuning[][16];
extern Rank g_ai_rank_level_map[][8][4];
extern int g_ai_character_script_tables[];
extern unsigned short g_ai_character_reach[];
extern Move **g_ai_character_choice_tables[];
extern float g_ai_opponent_angle;
extern short k_ai_octant_angle_limits[];
extern char g_ai_direction_error_msg[];
extern int mission_is_quicksand_rule(Attack *attack);
extern int mission_targets_one_side(Body *body);
extern int mission_has_shifting_wind(Body *body);
extern int rand_lfsr(void);
extern float math_sin_turns(float angle);
extern float math_get_last_cos(void);
extern float math_atan2_turns(float x, float z);
extern void debug_log_stub(char *format, ...);
extern short g_ai_ground_probe_directions[];
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern int ring_is_outside_stage(float x, float z);
extern float g_fighter_distance;
extern Record g_fighter_models[];
extern signed char g_ai_attack_bit_joints[];
extern Vec4 g_ai_attack_reach_vector;
extern int rand(void);
extern int abs(int number);
extern float math_hypot_2d(float x, float z);
extern float math_cos_turns(float angle);
extern int math_isqrt(unsigned int square);
extern int math_sin12_fixed(int angle);
extern unsigned short g_ai_script_no_yarare_ukemi[], *g_ai_script_table[];
extern char g_ai_counter_index_error_msg[], g_ai_command_attribute_error_msg[],
    g_ai_extended_command_error_msg[];
extern int cmdlist_is_demo_playing(void);
extern void cmdlist_setup_demo_scene(Body *body, int a, int b);
extern unsigned short g_ai_script_kamae_kai[], g_ai_script_escape_back_run[],
    g_ai_reaction_test_random_masks[], g_ai_reaction_test_fields[];
extern Odds g_ai_react_odds_by_level;
extern Steps g_ai_react_step_table;
extern short g_match_fight_time;
extern int ai_collect_quick_attacks(Entry *ai, Choice *choice, int start);
extern int ai_collect_attacks(Entry *ai, Choice *choice, int start, int heights, int range);
extern int ai_collect_attacks_by_odds(Entry *ai, Choice *choice, int start, int heights, int range,
                                      int level, int rate);
extern Choice *g_ai_attack_candidates[];
void ai_set_move_script(Body *body, Entry *ai, unsigned short *move);
void ai_end_move_script(Body *body, Entry *ai);
void ai_run_move_script(Body *body, Entry *ai);
void ai_start_move_script(Body *body, Entry *ai, unsigned short *move);
void ai_react_to_opponent(Body *body, Entry *ai, int force);

#define INPUT_QUEUE_SIZE 16

void ai_clear_input_history(SlotWork *work)
{
    int i;

    for (i = 0; i < INPUT_QUEUE_SIZE; i++)
        work->slots[i].a = work->slots[i].b = work->slots[i].c = 0;
}

Entry *ai_get_work(int number)
{
    return &g_ai_work[number];
}

/* How ready the computer player is to attack, out of 4096. */
#define AGGRESSION_FULL 4096
#define AGGRESSION_HEIGHT_SCALE 10.0f
#define AGGRESSION_LIFE_LOST_SCALE 2.0f
#define AGGRESSION_RUSH_SCALE 3
#define AGGRESSION_RUSH_SKILL 10

/* Strength of an attack after the bonuses of the attacker. */
int ai_get_aggression(Attack *attack)
{
    Body *body = &g_fighters[attack->player];
    int power;
    short *hits;

    if (mission_is_quicksand_rule(attack)) {
        power = attack->power;
        power +=
            (int)((float)power * _builtin_fabsf(body->height_offset) * AGGRESSION_HEIGHT_SCALE);
        if (power > AGGRESSION_FULL)
            power = AGGRESSION_FULL;
        return power;
    } else if (mission_targets_one_side(body)) {
        power = attack->power;
        power += (-body->life + SC_MAX_LIFE) * AGGRESSION_LIFE_LOST_SCALE;
        if (power > AGGRESSION_FULL)
            power = AGGRESSION_FULL;
        return power;
    } else if (mission_has_shifting_wind(body)) {
        hits = attack->hits;
        power = attack->power;
        if (hits[0] || hits[1] || hits[2]) {
            power *= AGGRESSION_RUSH_SCALE;
            attack->skill_bonus += AGGRESSION_RUSH_SKILL;
            if (power > AGGRESSION_FULL)
                power = AGGRESSION_FULL;
        }
        return power;
    } else
        return attack->power;
}

/* Tuning tables: levels 0 to 4 have their own rows, the higher ones share g_ai_high_level_tuning. */
#define LAST_ROW_LEVEL 4
#define LAST_COLUMN 7
#define LAST_LEVEL_IN_MATCH 3
#define LAST_RANK 3
#define SIDE_COLUMN 6
#define FIRST_HIGH_LEVEL 5
#define PERSONALITY_MASK 3

/* Start values. Distances are in thousandths of a unit. */
#define THREAT_DISTANCE_MARGIN 600
#define LONG_REACH 3000
#define RANGE_MARGIN_LEAST 777
#define START_REACT_THRESHOLD 20000
#define START_GUARD_THRESHOLD 33000
#define START_CONFIDENCE 3800
#define COUNTERS 8
#define HABIT_MOVES 9

/* Above this skill everything gets harder still. */
#define EXPERT_SKILL 130
#define EXPERT_SKILL_SCALE 1.1f
#define EXPERT_REACT_SCALE 0.95f
#define EXPERT_GUARD_SCALE 0.9f
#define EXPERT_AGGRESSION_BONUS 40
#define EXPERT_MAX_AGGRESSION 4014
#define EXPERT_GUARD_BONUS 20
#define EXPERT_MAX_GUARD_RATE 1843

/* Sets up the computer player's work for one fighter. */
void ai_init(Body *body)
{
    register int i;
    int rank;
    int column2;
    int level2;
    Entry *cpu;
    Move **list, **moves;
    Game *game;
    int limit;
    int side;
    unsigned character;
    Move *move;
    int level;
    Level(*table)[8];
    Move **end;
    Level *tune;
    Rank *p;
    Body *opponent;
    int column;

    opponent = body->opponent;
    side = body->side;
    column = body->ai_stage;
    limit = 8;
    cpu = &g_ai_work[side];
    level = body->ai_difficulty;
    character = body->move_family;

    g_cmdlist_demo_state = 0;
    game = &g_match;
    if (game->round_number == 1 || game->solo_rounds == 1) {
        cpu->won_easily = 0;
        cpu->opening_count = 0;
    }
    while (0) {
        cpu->base_aggression = 0;
    } /* SHC regalloc barrier */
    table = g_ai_level_tuning;
    if (game->rule != SC_RULE_MISSION && level <= LAST_ROW_LEVEL) {
        if (column < 0)
            column = 0;
        else if (column > LAST_COLUMN)
            column = LAST_COLUMN;
        while (0) {
            table = 0;
        } /* SHC regalloc barrier */
        if (g_system_demo_kind) {
            if (side == 0) {
                if (level < 2)
                    level = 2;
            } else
                level = 1;
            column2 = column;
        } else {
            rank = opponent->win_run;
            if (rank) {
                Rank *ranks = g_ai_rank_level_map[level][column];
                level = rank - 1;
                if (level > LAST_LEVEL_IN_MATCH)
                    level = LAST_LEVEL_IN_MATCH;
                else if (level < 0)
                    level = 0;
                {
                    Rank *rank_row = (Rank *)((int)ranks + (level <<= 1));
                    level = rank_row->level;
                    column = rank_row->column;
                }
                if (rank > LAST_RANK)
                    rank = LAST_RANK;
                else if (rank < 0)
                    rank = 0;
                p = ranks;
                p += rank;
                level2 = p->level;
                column2 = p->column;
            } else {
                column2 = (int)g_ai_rank_level_map[level][column];
                p = (Rank *)column2;
                level2 = p->level;
                column2 = p->column;
            }
        }
        while (0) {
            level = 0;
        } /* SHC regalloc barrier */
        while (0) {
            column2 = 0;
        } /* SHC regalloc barrier */
        cpu->level = level;
        if (g_system_demo_kind)
            column = SIDE_COLUMN - side * 4;
        if (column > limit)
            ;
        if (cpu->won_easily == 0 || column == LAST_COLUMN || level == LAST_ROW_LEVEL)
            tune = &table[level][column];
        else
            tune = &table[level2][column2];
    } else {
        if (level <= LAST_ROW_LEVEL)
            tune = &table[level][column];
        else
            tune = &g_ai_high_level_tuning[level - FIRST_HIGH_LEVEL][column];
    }
    cpu->personality = rand_lfsr() & PERSONALITY_MASK;
    cpu->side = side;
    cpu->character = character;
    cpu->opponent = opponent->move_family;
    cpu->opponent_direction = 0;
    cpu->opponent_direction_signed = 0;
    cpu->attack_result = 0;
    cpu->opponent_attack_result = 0;
    cpu->script_table = (unsigned short **)g_ai_character_script_tables[character];
    cpu->react_threshold = cpu->base_react_threshold = tune->react_threshold;
    cpu->skill = cpu->base_skill = tune->skill;
    cpu->guard_threshold = cpu->base_guard_threshold = tune->guard_threshold;
    cpu->input_delay = cpu->base_input_delay = tune->input_delay;
    cpu->guard_chance_low = cpu->base_guard_chance_low = tune->guard_chance_low;
    cpu->guard_chance_high = cpu->base_guard_chance_high = tune->guard_chance_high;
    cpu->base_hold_time = tune->hold_time;
    cpu->guard_rate = cpu->base_guard_rate = tune->guard_rate;
    cpu->aggression = cpu->base_aggression = tune->aggression;
    cpu->impact_rate = tune->impact_rate;
    if (opponent->character == SC_CHAR_TAKI || opponent->character == SC_CHAR_VOLDO)
        cpu->impact_rate += cpu->impact_rate / 4U;
    cpu->range_margin = cpu->base_range_margin = tune->range_margin;
    cpu->unk_94 = tune->unk_16 << 3;
    cpu->reach = g_ai_character_reach[character];
    cpu->opponent_reach = g_ai_character_reach[opponent->move_family];
    cpu->threat_distance = cpu->opponent_reach - THREAT_DISTANCE_MARGIN;
    if (cpu->opponent_reach > LONG_REACH && cpu->range_margin < RANGE_MARGIN_LEAST)
        cpu->range_margin = RANGE_MARGIN_LEAST;
    while (0) {
        body = 0;
        side = 0;
    } /* SHC regalloc barrier */
    if (g_system_demo_kind && side) {
        cpu->react_threshold = cpu->base_react_threshold = START_REACT_THRESHOLD;
        cpu->guard_threshold = cpu->base_guard_threshold = START_GUARD_THRESHOLD;
    }
    cpu->pause_frames = 0;
    cpu->confidence = START_CONFIDENCE;
    cpu->script = 0;
    cpu->last_attack = 0;
    cpu->last_reaction = 0;
    cpu->script_return = 0;
    cpu->script_wait = 0.0f;
    cpu->unk_C8 = 0;
    cpu->script_input = 0;
    cpu->script_op = 0;
    cpu->script_interruptible = 0;
    for (i = 0; i < COUNTERS; i++) {
        cpu->registers[i] = 0;
        cpu->counters[i] = 0;
    }
    cpu->opponent_press_rate = 0;
    cpu->guard_updates = 0;
    cpu->opponent_presses = 0;
    cpu->taunting = 0;
    cpu->limb_reach_checked = 0;
    cpu->hold_time = 0.0f;
    cpu->victory_delay = 0;
    cpu->burst_count = 0;
    cpu->draw_burst_counter = 0;
    if (game->rule != SC_RULE_ARCADE)
        cpu->skill_bonus = 0;
    moves = g_ai_character_choice_tables[body->move_family];
    for (list = moves; list < moves + HABIT_MOVES;) {
        for (move = *list++; move->move; move++)
            move->frame = 0;
    }
    cpu->range_shift = 0;
    if (game->rule != SC_RULE_MISSION &&
        (character == SC_CHAR_IVY || character == SC_CHAR_MAXI || character == SC_CHAR_KILIK ||
         character == SC_CHAR_ROCK || character == SC_CHAR_YOSHIMITSU)) {
        if (cpu->skill > EXPERT_SKILL) {
            cpu->skill = cpu->base_skill = EXPERT_SKILL_SCALE * cpu->skill;
            cpu->react_threshold = cpu->base_react_threshold =
                cpu->react_threshold * EXPERT_REACT_SCALE;
            cpu->guard_threshold = cpu->base_guard_threshold =
                EXPERT_GUARD_SCALE * cpu->guard_threshold;
            cpu->base_aggression += cpu->aggression + EXPERT_AGGRESSION_BONUS;
            if (cpu->base_aggression > EXPERT_MAX_AGGRESSION)
                cpu->base_aggression = EXPERT_MAX_AGGRESSION;
            cpu->aggression = cpu->base_aggression;
            cpu->base_guard_rate += cpu->guard_rate + EXPERT_GUARD_BONUS;
            if (cpu->base_guard_rate > EXPERT_MAX_GUARD_RATE)
                cpu->base_guard_rate = EXPERT_MAX_GUARD_RATE;
            cpu->guard_rate = cpu->base_guard_rate;
            cpu->range_shift = 2;
        }
    }
}

/* While a fighter runs, its opponent is expected a little ahead: a quarter of a unit in the direction of the run. */
#define RUN_MOVES_FIRST 48
#define RUN_MOVES_END 62
#define RUN_FORWARD_LEFT_END 52
#define RUN_LEFT_FIRST 53
#define RUN_LEFT_END 57
#define RUN_BACK_LEFT_FIRST 58
#define RUN_2_MOVES_FIRST 64
#define RUN_2_MOVES_END 78
#define RUN_2_A_END 68
#define RUN_2_B_FIRST 69
#define RUN_2_B_END 73
#define RUN_2_C_FIRST 74
#define RUN_LEAD_1 0.19444445f /* 70 degrees */
#define RUN_LEAD_2 0.09722223f /* 35 degrees */
#define RUN_LEAD_3 (100.0f / 360.0f)
#define RUN_2_LEAD_1 (290.0f / 360.0f)
#define RUN_2_LEAD_2 0.9027778f /* 325 degrees */
#define RUN_2_LEAD_3 (260.0f / 360.0f)
#define RUN_LEAD_DISTANCE 0.25f

/* Angle from the fighter to where the opponent's move will take it, 4096 to a turn. */
int ai_calc_opponent_angle(Body *body)
{
    Body *opponent = body->opponent;
    Vec3 *target = &body->tracked;
    Vec3 *origin = (Vec3 *)&body->last_root_matrix->f[12];
    unsigned int state = opponent->move_number;
    float dx = 0.0f, dz = 0.0f;
    float angle, turn;

    (void)&opponent;
/* A quarter of a step in the direction the opponent is moving; 70, 35, 100, 290, 325 and
   260 degrees off the fighter's own direction. */
#define LEAD(turn)                               \
    dz = math_sin_turns(body->heading + (turn)); \
    dx = math_get_last_cos()
    if (state >= RUN_MOVES_FIRST && state < RUN_MOVES_END) {
        if (state < RUN_FORWARD_LEFT_END) {
            LEAD(RUN_LEAD_1);
        } else if (state >= RUN_LEFT_FIRST && state < RUN_LEFT_END) {
            LEAD(RUN_LEAD_2);
        } else if (state >= RUN_BACK_LEFT_FIRST) {
            LEAD(RUN_LEAD_3);
        }
    } else if (state >= RUN_2_MOVES_FIRST && state < RUN_2_MOVES_END) {
        if (state < RUN_2_A_END) {
            LEAD(RUN_2_LEAD_1);
        } else if (state >= RUN_2_B_FIRST && state < RUN_2_B_END) {
            LEAD(RUN_2_LEAD_2);
        } else if (state >= RUN_2_C_FIRST) {
            LEAD(RUN_2_LEAD_3);
        }
    }
    dx *= RUN_LEAD_DISTANCE;
    dz *= RUN_LEAD_DISTANCE;
    angle = math_atan2_turns(target->x + dx - origin->x, target->z + dz - origin->z);
    g_ai_opponent_angle = angle;
    if (body->throw_role >= 1) {
        angle -= body->body_angle;
        turn = angle + 0.5f;
        turn -= body->motion_base_turn;
    } else
        turn = angle - body->heading;
    return turn * SC_FIXED_ONE;
}

void ai_update_opponent_angle(Body *body, Entry *cpu)
{
    int angle = ai_calc_opponent_angle(body);
    int size = angle < 0 ? -angle : angle;

    cpu->opponent_angle = angle;
    cpu->opponent_angle_abs = size;
}

/* Directions are the eight parts of a turn. A little slack keeps the last one from flickering. */
#define ANGLE_12_MASK 0xFFF
#define OCTANTS 8
#define OCTANT_MASK 7
#define OCTANT_SLACK 57
#define SEEN_RUNNING 4
#define REACTION_HIGH_BITS 0x7F00
#define PROBE_DIRECTIONS 6
#define PROBE_DISTANCE 2.9900795f
#define EDGE_PROBE_OFFSET 130 /* edge_probe[] in the work of the computer player */

unsigned int ai_classify_opponent_direction(Body *player, Entry *cpu)
{
    int last, angle, i;
    unsigned int prev;
    Body *opp;

    angle = cpu->opponent_angle;
    last = 0;
    prev = cpu->opponent_direction;
    angle &= ANGLE_12_MASK;
    i = 0;
    for (; i <= OCTANTS; i++) {
        int cur = k_ai_octant_angle_limits[i];
        unsigned int oct = i & OCTANT_MASK;
        if (angle < cur) {
            if (prev != oct) {
                if (prev == ((oct - 1) & OCTANT_MASK) && angle <= last + OCTANT_SLACK)
                    goto done;
                if (prev == ((oct + 1) & OCTANT_MASK) && angle >= cur - OCTANT_SLACK)
                    goto done;
            }
            prev = oct;
            goto done;
        }
        last = cur;
    }
    debug_log_stub(g_ai_direction_error_msg, angle);
done:
    opp = player->opponent;
    cpu->opponent_state_flags = ((opp->crouching != 0) | (opp->lying ? 2 : 0)) |
                                (opp->is_running ? SEEN_RUNNING : 0) |
                                (opp->reaction & REACTION_HIGH_BITS);
    cpu->state_flags = ((player->crouching != 0) | (player->lying ? 2 : 0)) |
                       (player->is_running ? SEEN_RUNNING : 0) |
                       (player->reaction & REACTION_HIGH_BITS);
    return prev;
}

unsigned int ai_classify_facing_direction(Body *player, Entry *cpu)
{
    int last, angle, i;
    unsigned int prev;

    angle = (int)(player->opponent_angle * SC_FIXED_ONE) & ANGLE_12_MASK;
    i = 0;
    last = 0;
    prev = cpu->opponent_facing;
    for (; i <= OCTANTS; i++) {
        int cur = k_ai_octant_angle_limits[i];
        unsigned int oct = i & OCTANT_MASK;
        if (angle < cur) {
            if (prev != oct) {
                if (prev == ((oct - 1) & OCTANT_MASK) && angle <= last + OCTANT_SLACK)
                    goto done;
                if (prev == ((oct + 1) & OCTANT_MASK) && angle >= cur - OCTANT_SLACK)
                    goto done;
            }
            prev = oct;
            goto done;
        }
        last = cur;
    }
    debug_log_stub(g_ai_direction_error_msg, angle);
done:
    return prev;
}

/* Look for the ground at six points around a player. */
int ai_probe_ground_around(Body *player, char *found)
{
    Mtx turn;
    Vec4 in, out;
    float *position;
    short *direction;
    char *result;
    float x, angle, sine, cosine;
    int i, total, outside;

    math_mtx_rot_zyx(&turn, 0.0f, player->heading, 0.0f);
    direction = g_ai_ground_probe_directions;
    position = player->root_matrix;
    turn.f[12] = position[12];
    turn.f[13] = 0.0f;
    turn.f[14] = position[14];
    result = found + EDGE_PROBE_OFFSET;
    total = 0;
    in.y = 0.0f;
    in.w = 1.0f;
    for (i = 0; i < PROBE_DIRECTIONS; i++) {
        angle = *direction * (1.0f / SC_FIXED_ONE);
        direction++;
        sine = math_sin_turns(angle);
        cosine = math_get_last_cos();
        in.x = sine * PROBE_DISTANCE;
        in.z = cosine * PROBE_DISTANCE;
        ld_ext((float(*)[4]) & turn);
        ftrv((float *)&in, (float *)&out);
        x = out.x;
        outside = ring_is_outside_stage(x, out.z);
        total += outside;
        *result++ = outside;
    }
    return total;
}

/* How likely it is that the opponent's attack has to be guarded. The higher the chance, the closer the danger. */
#define REACT_LOOK_MARGIN 5000
#define LAST_LEFT_OCTANT 4
#define WEAPON_BUTTONS 768
#define PRESS_RATE_UPDATES 128

/* An opponent who presses many buttons lowers the thresholds. */
#define PRESS_RATE_HIGH 6
#define PRESS_RATE_BASE 3
#define PRESS_REACT_SCALE 2048
#define PRESS_GUARD_SCALE 1024
#define PRESS_CHANCE_SCALE 64
#define NEAR_RANGE 8192
#define LYING_NEAR_DIVISOR 8
#define NEAR_DIVISOR 16

/* Attacks that swing far to the side: these characters' vertical attacks also hit beside them. */
#define WIDE_VERTICAL_CHARACTERS 0x49024 /* Seung Mina, Voldo, Kilik, Yoshimitsu, Astaroth */
#define HALF_TURN_2048 2048.0f
#define HALF_TURN_2048_INT 2048
#define HORIZONTAL_ATTACK_WIDTH 450
#define OTHER_ATTACK_WIDTH 150
#define HOMING_WIDTH 128
#define WIDE_VERTICAL_SHIFT 7
#define WIDE_VERTICAL_VOLDO_SHIFT 3
#define VOLDO_BIT 32

/* The points of the attacking limbs, followed a few frames ahead. */
#define LOOK_AHEAD_FRAMES 4000.0f /* four frames, in thousandths */
#define FIRST_SPOT_BIT 0x200000
#define LAST_SPOT 21
#define FIRST_LIMB_END 96
#define LAST_LIMB_END 103
#define SPOT_STILL 0.001f
#define SWING_STEPS 4
#define SWING_STEP_DECAY 0.98f
#define STRAIGHT_LOOK_AHEAD 2.5f
#define SPOT_LOOK_AHEAD 6
#define TOUCH_DISTANCE 600
#define GUARD_RANGE 4096
#define QUARTER_SINE_START 3072
#define NEARNESS_TO_ANGLE 4 /* GUARD_RANGE / 4 is a quarter turn in 4096ths */
#define MOVE_FAMILY_BONUS_FIRST 171
#define MOVE_FAMILY_BONUS_LAST 187
#define MOVE_FAMILY_BONUS 4
#define REPEATED_MOVE_SCALE 64
#define GUARD_CHANCE_ONE 4096
#define DAMAGE_CHANCE_SCALE 40000.0f
#define MISSES_BESIDE_ANGLE \
    0.08333333f /* 30 degrees: other attacks miss a fighter further to the side */
#define CERVANTES_DIVE_POWER 13
#define CERVANTES_DIVE_SCALE 3
#define GUARD_TYPES 24 /* SC_HITS_GUARD_STANDING and SC_HITS_GUARD_CROUCHING */
#define CHANCE_DIVIDE_8 3
#define ASTAROTH_SEE_FRAME 10.0f
#define TAKI_SEE_FRAME 3.0f
#define HITS_NOT_BLOCKED 32
#define STEP_BACK_MARGIN 1234
#define STEP_BACK_NEAR_MARGIN 900
#define STEP_BACK_CHANCE 0.3f
#define CHARGE_GOAL_HIGH 12
#define HORIZONTAL_SKILL_SCALE 4
#define SHORT_REACH 2500
#define STRAIGHT_CHANCE_CAP 4000
#define LOW_HIT_BITS 6 /* SC_HITS_CROUCHING and SC_HITS_LYING */
#define SKILL_SHIFT_BASE 3
#define SKILL_SHIFT_STEP 64
#define OCTANT_ANGLE 341 /* 30 degrees in 4096ths of a turn */
#define MOVE_FLAG_LATE_DANGER 0x20000000
#define LATE_DANGER_SCALE 1024.0f
#define THREAT_MID 11 /* stands, crouches and a standing guard: guard it standing */
#define APPROACH_FRAMES 7
#define OUT_OF_RANGE_MARGIN (-1000)
#define STRAIGHT_RANGE_BONUS 555
#define OUT_OF_RANGE_STEP 512
#define MAX_GUARD_CHANCE 0xFFFF

/* How likely the computer player is to guard now, 0 to 0xFFFF. */
int ai_calc_guard_chance(Body *body, Entry *cpu)
{
    Bone bone_matrix;
    Vec4 in, out;
    Body *other = body->opponent;
    int chance = 0;
    int count = cpu->guard_updates;
    int high = 0;
    int low = 0;
    int near = 0;
    int busy = cpu->opponent_presses;
    int flags = cpu->threat_flags;
    int shift, n, value;
    count = count + 1;
    cpu->guard_updates = count;
    ai_update_opponent_angle(body, cpu);
    /* Notice where the opponent stands and faces; a less skilled fighter often misjudges it. */
    if ((rand() & SC_ROLL_32768) > cpu->react_threshold - REACT_LOOK_MARGIN) {
        if (0)
            count++; /* SHC regalloc barrier */
        n = ai_classify_opponent_direction(body, cpu);
        cpu->opponent_direction = n;
        if (n > LAST_LEFT_OCTANT)
            n -= OCTANTS;
        cpu->opponent_direction_signed = n;
        n = ai_classify_facing_direction(other, cpu);
        cpu->opponent_facing = n;
        if (n > LAST_LEFT_OCTANT)
            n -= OCTANTS;
        cpu->opponent_facing_signed = n;
        if ((rand_lfsr() & SC_ROLL_512) > cpu->skill) {
            int side = cpu->opponent_direction_signed;
            n = side;
            n = abs(n) / 2;
            if (side >= 0) {
                cpu->opponent_facing_signed = n;
                if (0)
                    n++; /* SHC regalloc barrier */
                cpu->opponent_facing = n;
            } else {
                cpu->opponent_facing_signed = -n;
                cpu->opponent_facing = (OCTANTS - n) & OCTANT_MASK;
            }
        }
    }
    /* Opponents who press attack buttons often are watched more closely. */
    value = other->buttons_pressed;
    if (!(value & SC_BTN_GUARD)) {
        if (value & WEAPON_BUTTONS)
            busy++;
    } else if (!(other->buttons_held & SC_BTN_ALL) && busy > 0)
        busy--;
    cpu->opponent_presses = busy;
    if (0)
        busy++; /* SHC regalloc barrier */
    busy = busy / (count / PRESS_RATE_UPDATES + 1);
    cpu->opponent_press_rate = busy;
    n = cpu->opponent_press_rate;
    if (0)
        n++; /* SHC regalloc barrier */
    if (n >= PRESS_RATE_HIGH) {
        n = n - PRESS_RATE_BASE;
        high = -(n * PRESS_REACT_SCALE);
        low = -(n * PRESS_GUARD_SCALE);
        chance += n * PRESS_CHANCE_SCALE;
    }
    high = high + cpu->base_react_threshold;
    low = low + cpu->base_guard_threshold;
    if (high <= 0)
        high = 1;
    if (low <= 0)
        low = 1;
    cpu->react_threshold = high;
    cpu->guard_threshold = low;
    /* The chance itself, from the distance and the attack that is coming. */
    if (!other->lying || cpu->threat_phase) {
        value = other->stun_time * SC_FIXED_ONE;
        if (value > 32)
            ;
        value = g_fighter_distance * SC_MILLI;
        if (value > NEAR_RANGE)
            value = NEAR_RANGE;
        low = NEAR_RANGE - value;
        chance = abs((int)(cpu->opponent_direction << 29) >> 29) + 1;
        chance *= low / (body->lying ? LYING_NEAR_DIVISOR : NEAR_DIVISOR);
        if (cpu->threat_phase) {
            int mask = WIDE_VERTICAL_CHARACTERS;
            int state = other->attack_swing;
            int edge, bit, frame;
            shift = 0;
            frame = other->opponent_angle_abs * HALF_TURN_2048;
            if (state & SC_SWING_HORIZONTAL)
                edge = HORIZONTAL_ATTACK_WIDTH;
            else
                edge = OTHER_ATTACK_WIDTH;
            value = other->homing_window;
            if (value > 0) {
                if (0)
                    edge++; /* SHC regalloc barrier */
                if (0)
                    edge++; /* SHC regalloc barrier */
                edge += value * HOMING_WIDTH;
            }
            bit = 1 << other->character;
            if ((mask & bit) && (state & SC_SWING_VERTICAL) && frame > HALF_TURN_2048_INT - edge) {
                if (0)
                    if (bit)
                        bit++, bit++; /* SHC regalloc barrier */
                shift = WIDE_VERTICAL_SHIFT - (bit == VOLDO_BIT ? WIDE_VERTICAL_VOLDO_SHIFT : 0);
            }
            if (frame < edge || shift) {
                Record *mine = &g_fighter_models[body->side];
                Bone *bones = mine->now, *root, *obones, *bone;
                Spot *spots = cpu->opponent_joints, *spot;
                unsigned int *held = body->incoming_attack;
                unsigned int limit;
                unsigned int b, bits, far3;
                Record *record;
                unsigned int i;
                int x, z, k, j, a, c, near2, turn, swing;
                n = cpu->distance;
                limit = n * n;
                x = (int)(bones[1].x * SC_MILLI) + LOOK_AHEAD_FRAMES * cpu->speed_x;
                z = (int)(bones[1].z * SC_MILLI) + LOOK_AHEAD_FRAMES * cpu->speed_y;
                record = &g_fighter_models[other->side];
                obones = record->now;
                bits = *held;
                cpu->limb_reach_checked = 0;
                for (b = FIRST_SPOT_BIT, i = LAST_SPOT; b > 0; b >>= 1, i--) {
                    k = g_ai_attack_bit_joints[i];
                    if ((b & bits) != 0) {
                        if (k) {
                            bone = obones + k;
                            spot = (Spot *)(k * 4 + (int)spots);
                            if (k >= FIRST_LIMB_END) {
                                Vec4 *last = &cpu->opponent_limb_ends[k - FIRST_LIMB_END];
                                Bone *old;
                                float dx, dz, spot_x, spot_z, dangle, angle, out_z, length, out_x;
                                unsigned int far2, far;
                                old = record->last;
                                in = g_ai_attack_reach_vector;
                                cpu->limb_reach_checked = 1;
                                dx = bone->x - (old += k)->x;
                                dz = bone->z - old->z;
                                if (fabsf(dx) < SPOT_STILL && fabsf(dz) < SPOT_STILL) {
                                    near = 1;
                                    if (!(flags & SC_HITS_GUARD_STANDING)) {
                                        chance = 0;
                                        goto found;
                                    }
                                }
                                length = math_hypot_2d(dx, dz);
                                angle = math_atan2_turns(dx, dz);
                                dangle = angle - last->w;
                                last->w = angle;
                                spot_x = bone->x;
                                spot_z = bone->z;
                                bone_matrix = *bone;
                                bone_matrix.x = spot_x;
                                bone_matrix.z = spot_z;
                                ld_ext((float(*)[4]) & bone_matrix);
                                ftrv((float *)&in, (float *)&out);
                                a = (int)out.x * 1000;
                                c = (int)out.z * 1000;
                                a = x - a;
                                c = z - c;
                                far = a * a + c * c;
                                if (other->attack_swing & SC_SWING_HORIZONTAL) {
                                    for (n = 0; n < SWING_STEPS; n++) {
                                        angle += dangle;
                                        spot_x += math_sin_turns(angle) * length;
                                        spot_z += math_cos_turns(angle) * length;
                                        length *= SWING_STEP_DECAY;
                                    }
                                } else {
                                    spot_x += dx * STRAIGHT_LOOK_AHEAD;
                                    spot_z += dz * STRAIGHT_LOOK_AHEAD;
                                }
                                bone_matrix.x = spot_x;
                                bone_matrix.z = spot_z;
                                ld_ext((float(*)[4]) & bone_matrix);
                                ftrv((float *)&in, (float *)&out);
                                out_x = out.x;
                                out_z = out.z;
                                a = out_x * SC_MILLI;
                                c = out_z * SC_MILLI;
                                a = x - a;
                                c = z - c;
                                far2 = a * a + c * c;
                                if ((int)far < (int)far2)
                                    far2 = far;
                                if (far2 < limit)
                                    limit = far2;
                            }
                            {
                                int spot_x, spot_z, world_x, a, world_z, c, d, unused_e;
                                unsigned int distance_squared;
                                world_x = spot_x = bone->x * SC_MILLI;
                                world_z = spot_z = bone->z * SC_MILLI;
                                spot_x = (spot->x - spot_x) * SPOT_LOOK_AHEAD;
                                spot_z = (spot->z - spot_z) * SPOT_LOOK_AHEAD;
                                world_x -= spot_x;
                                world_z = world_z - spot_z;
                                a = x - world_x;
                                c = z - world_z;
                                distance_squared = a * a;
                                distance_squared += c * c;
                                if (distance_squared < limit)
                                    limit = distance_squared;
                                distance_squared =
                                    (x - world_x) * (x - world_x) + (z - world_z) * (z - world_z);
                                if (distance_squared < limit)
                                    limit = distance_squared;
                            }
                        }
                    } else if (j >= FIRST_LIMB_END && j <= LAST_LIMB_END) {
                        Vec4 *last = &cpu->opponent_limb_ends[j - FIRST_LIMB_END];
                        last->x = 0.0f;
                        last->y = 0.0f;
                        last->z = 0.0f;
                        last->w = 1.0f;
                    }
                }
                n = math_isqrt(limit) - TOUCH_DISTANCE;
                if (0)
                    n++; /* SHC regalloc barrier */
                if (0)
                    n++; /* SHC regalloc barrier */
                if (n < 0)
                    n = 0;
                else if (n > GUARD_RANGE)
                    n = GUARD_RANGE;
                if (0)
                    n++; /* SHC regalloc barrier */
                near2 = GUARD_RANGE - n;
                turn = other->move_number;
                n = math_sin12_fixed(near2 / NEARNESS_TO_ANGLE + QUARTER_SINE_START) +
                    ((turn >= MOVE_FAMILY_BONUS_FIRST && turn <= MOVE_FAMILY_BONUS_LAST) *
                         MOVE_FAMILY_BONUS +
                     cpu->opponent_move_uses) *
                        REPEATED_MOVE_SCALE +
                    GUARD_CHANCE_ONE;
                chance += n / 2 + n * other->attack_damage * SC_FIXED_ONE / DAMAGE_CHANCE_SCALE;
                if (shift)
                    chance += chance >> shift;
            }
        found:
            if (body->crouching && !(cpu->threat_flags & 2))
                chance = 0;
            if (!other->homing_active && !(other->attack_swing & SC_SWING_HORIZONTAL) &&
                other->opponent_angle_abs >= MISSES_BESIDE_ANGLE)
                chance = 0;
            if (other->move_family == SC_CHAR_CERVANTES && other->airborne &&
                other->attack_power == CERVANTES_DIVE_POWER)
                chance *= CERVANTES_DIVE_SCALE;
            if (flags && !(flags & GUARD_TYPES)) {
                float speed = 0.0f;
                if (other->charge_state == SC_CHARGE_AURA_RISE)
                    chance >>= CHANCE_DIVIDE_8;
                if (other->move_family == SC_CHAR_ASTAROTH)
                    speed = ASTAROTH_SEE_FRAME;
                else if (other->move_family == SC_CHAR_TAKI)
                    speed = TAKI_SEE_FRAME;
                if (other->last_frame < speed) {
                    if (flags & 1)
                        cpu->threat_flags |= SC_HITS_GUARD_STANDING;
                } else if (!(flags & SC_HITS_ACTIVE_ONLY) ||
                           (rand_lfsr() & SC_ROLL_128) < cpu->skill) {
                    cpu->guard_chosen = 1;
                    if ((flags & HITS_NOT_BLOCKED) ||
                        cpu->distance > cpu->reach + STEP_BACK_MARGIN ||
                        (cpu->distance > cpu->reach - STEP_BACK_NEAR_MARGIN &&
                         !(other->attack_swing & SC_SWING_HORIZONTAL)) ||
                        (rand() & SC_RAND_MAX) * (1.0f / SC_RAND_MAX_F) < STEP_BACK_CHANCE)
                        cpu->mode = 1;
                    chance >>= CHANCE_DIVIDE_8;
                    if (!body->attack_phase)
                        cpu->pause_frames = 0;
                }
            } else {
                int a = body->crouching, b = body->airborne, rate, base;
                if (near && (rand_lfsr() & SC_ROLL_256) < cpu->skill) {
                    if (body->guard)
                        chance >>= CHANCE_DIVIDE_8;
                    cpu->mode = 1;
                }
                if (other->charge_state == SC_CHARGE_CHARGING &&
                    other->charge_goal > CHARGE_GOAL_HIGH) {
                    cpu->guard_chosen = 1;
                    chance >>= CHANCE_DIVIDE_8;
                } else {
                    rate = cpu->skill;
                    cpu->guard_chosen = 0;
                    if (other->attack_swing & SC_SWING_HORIZONTAL) {
                        chance += rate * HORIZONTAL_SKILL_SCALE + (chance >> CHANCE_DIVIDE_8);
                    } else if ((other->attack_swing & SC_SWING_STRAIGHT) &&
                               cpu->opponent_reach < SHORT_REACH &&
                               other->moveset != SC_CHAR_TAKI) {
                        base = STRAIGHT_CHANCE_CAP;
                        if (chance > base) {
                            n = chance - STRAIGHT_CHANCE_CAP;
                            value = other->moveset;
                            if (value != SC_CHAR_VOLDO && value != SC_CHAR_NIGHTMARE &&
                                value != SC_CHAR_SIEGFRIED)
                                n = n >> 1;
                            n = n >> 1;
                            chance = n + base;
                        }
                    }
                    if (flags & LOW_HIT_BITS) {
                        if (b)
                            chance >>= CHANCE_DIVIDE_8;
                        else if (!a) {
                            n = SKILL_SHIFT_BASE - rate / SKILL_SHIFT_STEP;
                            if (n < 0)
                                n = 0;
                            chance += chance >> n;
                        }
                    } else if (a) {
                        chance >>= CHANCE_DIVIDE_8;
                        cpu->pause_frames >>= 2;
                    } else if (other->attack_swing & SC_SWING_NARROW) {
                        if (cpu->opponent_angle_abs > OCTANT_ANGLE)
                            chance >>= 2;
                        else
                            chance += chance >> 2;
                    }
                }
            }
        } else {
            if (other->move_flags & MOVE_FLAG_LATE_DANGER) {
                chance += (int)(other->last_frame * LATE_DANGER_SCALE);
                cpu->threat_flags |= THREAT_MID;
                if (other->charge_state == SC_CHARGE_AURA_RISE)
                    chance >>= CHANCE_DIVIDE_8;
            }
            cpu->guard_chosen = 0;
        }
        n = cpu->distance_speed;
        value = cpu->distance;
        if (n > 0)
            n = 0;
        value += n * APPROACH_FRAMES;
        value -= cpu->opponent_reach;
        value += cpu->range_margin;
        n = OUT_OF_RANGE_MARGIN;
        n = n + value;
        if (other->attack_swing & SC_SWING_STRAIGHT)
            n -= STRAIGHT_RANGE_BONUS;
        if (n > 0) {
            n /= OUT_OF_RANGE_STEP;
            n++;
            chance >>= n;
            if (!body->crouching && !body->lying && !(cpu->threat_flags & 1))
                chance -= chance >> 2;
        }
    }
    if (body->lying)
        chance += chance >> 1;
    if (chance < 0)
        chance = 0;
    else if (chance > MAX_GUARD_CHANCE)
        chance = MAX_GUARD_CHANCE;
    return chance;
}

/* A move script starts with six words of data about the attack. */
#define SCRIPT_HEADER_WORDS 6
#define NO_SCRIPT_KIND 0xFFFF
#define NO_VICTORY (-9999)

void ai_set_move_script(Body *body, Entry *cpu, unsigned short *move)
{
    cpu->last_move = -1;
    cpu->script_start = move;
    cpu->script = move + SCRIPT_HEADER_WORDS;
    cpu->script_return = 0;
    cpu->script_op = 0;
    cpu->script_wait = 0.0f;
    cpu->script_input = 0;
    cpu->script_interruptible = 0;
    cpu->script_kind = NO_SCRIPT_KIND;
    cpu->mode = 0;
    if (cpu->victory_delay > 0)
        cpu->victory_delay = NO_VICTORY;
}

/* Ends the current move script. */
void ai_end_move_script(Body *body, Entry *cpu)
{
    cpu->script = 0;
    cpu->script_return = 0;
    cpu->script_op = 0;
    cpu->script_wait = 0.0f;
    cpu->script_input = 0;
    cpu->script_kind = NO_SCRIPT_KIND;
    cpu->script_interruptible = 0;
    cpu->decision_cooldown = 0;
}

/* Words of a move script. From 0xC000 up they are commands, everything else is a set of buttons followed by a time. */
#define AI_OP_BITS 0xC000
#define AI_OP_END 0xFFFF
#define AI_OP_NUMBER 0x3FFF
#define AI_OP_CLEAR_HISTORY 1
#define AI_OP_SET_COUNTER 2
#define AI_OP_SET_KIND 3
#define AI_OP_WAIT_DIRECTION 4
#define AI_OP_WAIT_SIGNED_DIRECTION 5
#define AI_OP_MOVE_TO_RANGE 6
#define AI_OP_RANDOM_BUTTONS 7
#define AI_OP_SET_ATTACK 8
#define AI_OP_JUMP_BY_CHANCE 9
#define AI_OP_JUMP 10
#define AI_OP_REPEAT 12
#define AI_OP_CALCULATE 13
#define AI_OP_COMPARE_JUMP 14
#define AI_OP_WAIT_FOR_HIT 15
#define AI_OP_DEMO_SCENE 16
#define AI_OP_SET_COOLDOWN 17
#define AI_WORD_WAIT_DIRECTION 0xC004
#define AI_WORD_WAIT_SIGNED 0xC005
#define AI_WORD_MOVE_TO_RANGE 0xC006
#define AI_WORD_REPEAT 0xC00C

/* Operators of the two commands that work with registers. */
#define AI_CALC_ADD 0
#define AI_CALC_SUBTRACT 1
#define AI_CALC_MULTIPLY 2
#define AI_CALC_DIVIDE 3
#define AI_CALC_MODULO 4
#define AI_CALC_OR 5
#define AI_CALC_AND 6
#define AI_IS_EQUAL 0
#define AI_IS_NOT_EQUAL 1
#define AI_IS_GREATER 2
#define AI_IS_AT_LEAST 3
#define AI_IS_LESS 4
#define AI_IS_AT_MOST 5

/* Numbers from 0x7000 name a register, or as the target of a jump a script: of the character, from 0x7800 a common one. */
#define FIRST_REGISTER 0x7000
#define REGISTER_MASK 0xFFF
#define FIRST_SCRIPT 0x7000
#define FIRST_COMMON_SCRIPT 0x7800

/* Script kinds: 0 is walking, from FIRST_ATTACK_KIND on it is an attack. */
#define FIRST_ATTACK_KIND 4
#define SCRIPT_KINDS 9
#define SCRIPT_COUNTERS 8
#define MAX_KEPT_SOURCE 3
#define MOVE_LYING_HIT 439
#define MOVE_RISE_1 440
#define MOVE_RISE_2 455
#define MOVE_RISE_3 457
#define LAST_BLOCK_REACTION 6
#define STOP_CHANCE_MARGIN 3000
#define SCRIPT_BUTTONS_CLEAR 0xFFFFC03F
#define OPPONENT_DOWN_DISTANCE 2000
#define RUN_IN_DISTANCE 1200
#define RUN_STOP_DISTANCE 1600
#define TURNED_COOLDOWN 3
#define OPERAND_WORDS 4
#define RANDOM_BUTTON_WORDS 3
#define ATTACK_COOLDOWN 5
#define WAIT_DIRECTION_FRAMES 30
#define RANGE_ONE 4096
#define PAUSE_SKILL_BASE 260
#define PAUSE_SKILL_SHIFT 4
#define PAUSE_SCALE_SKILL_BASE 290
#define PAUSE_SCALE_SHIFT 3
#define PAUSE_LEVEL_SCALE 11
#define MAX_SHORT_COOLDOWN 10

/* Runs the move script of the computer player until it has to wait. */
void ai_run_move_script(Body *body, Entry *ai)
{
    Body *enemy = body->opponent;
    int dist = g_fighter_distance * SC_MILLI;
    float left, time;
    int num, lim;
    short jump;

    if (ai->decision_source > MAX_KEPT_SOURCE)
        ai->decision_source = MAX_KEPT_SOURCE;
    if (!ai->script) {
        if (!ai->script_return)
            return;
        ai->script = ai->script_return;
        ai->script_return = 0;
        ai->script_wait = 0.0f;
    }
    /* A script ends early when the fighter is hit or thrown. */
    if (ai->script_interruptible == 1 || (ai->script_kind == 0 && !cmdlist_is_demo_playing())) {
        int kind = body->reaction;
        if (body->move_number == MOVE_LYING_HIT || body->throw_role == SC_THROW_VICTIM)
            kind = 0;
        if ((kind && (kind < 2 || kind > LAST_BLOCK_REACTION)) ||
            (ai->script_kind >= FIRST_ATTACK_KIND && ai->script_level > 1 &&
             ai->guard_chance > ai->guard_chance_high + STOP_CHANCE_MARGIN) ||
            (ai->script_kind == 0 &&
             ai->guard_chance > ai->guard_chance_high + STOP_CHANCE_MARGIN)) {
            int number = body->move_number;
            if (number == MOVE_RISE_1 || number == MOVE_RISE_2)
                goto yes;
            if (number == MOVE_RISE_3) {
            yes:
                if ((rand() >> 2 & 63) < ai->skill && rand_lfsr() * 2 > ai->react_threshold)
                    ai_set_move_script(body, ai, g_ai_script_no_yarare_ukemi);
                else
                    goto stop;
            } else
                goto stop;
        }
    }
    if (ai->script_wait < 0.0f)
        ai->script_wait = 0.0f;
    if (ai->script_wait && (ai->script_input & SCRIPT_BUTTONS_CLEAR)) {
    stop:
        ai->script_return = 0;
        ai->script = 0;
        ai->script_wait = 0.0f;
        if (ai->script_kind >= FIRST_ATTACK_KIND)
            ai->script_input = 0;
        return;
    }
    if (!cmdlist_is_demo_playing() && ai->script_kind == 0 && body->is_running) {
        for (;;) {
            break;
        } /* SHC regalloc barrier */
        for (;;) {
            break;
        } /* SHC regalloc barrier */
        if ((enemy->lying || enemy->reaction) && dist < OPPONENT_DOWN_DISTANCE)
            goto stop;
        for (;;) {
            break;
        } /* SHC regalloc barrier */
        if (dist < (ai->distance_speed < 0 ? RUN_IN_DISTANCE : RUN_STOP_DISTANCE))
            goto stop;
    }
start:
    left = ai->script_wait;
    if (left > 0.0f)
        goto wait;
    ai->script_wait = 0.0f;
/* Read the next word of the script: a command, a stick position or a button. */
next : {
    unsigned int word;
    if ((int)ai->script & 1) {
        ai_end_move_script(body, ai);
        return;
    }
    word = *ai->script++;
    if ((word & AI_OP_BITS) == AI_OP_BITS) {
        if (word == AI_OP_END) {
            if (!body->lying && ai->script_kind >= FIRST_ATTACK_KIND && body->reaction)
                ai->pause_frames >>= 1;
            if (ai->script_kind <= 2 && abs(ai->opponent_facing_signed) > 1) {
                ai->pause_frames = 0;
                ai->decision_cooldown = TURNED_COOLDOWN;
            }
            if (ai->script_return) {
                ai->script = ai->script_return;
                ai->script_return = 0;
                goto next;
            }
            ai->script = 0;
            return;
        }
        switch (word & AI_OP_NUMBER) {
        case AI_OP_REPEAT: {
            unsigned short *p = ai->script;
            unsigned int count = p[0];
            if (ai->script_op != AI_WORD_REPEAT) {
                ai->counters[0] = count;
                ai->script_op = AI_WORD_REPEAT;
            }
            count = --ai->counters[0];
            if (0 < count) {
                ai->script = p - 1;
                return;
            }
            ai->script = p + 1;
            goto next;
        }
        case AI_OP_CLEAR_HISTORY:
            ai_clear_input_history(ai);
            goto next;
        case AI_OP_CALCULATE: {
            unsigned short *p = ai->script;
            short *work = ai->registers;
            int a, b;
            num = (short)p[0] & REGISTER_MASK;
            a = (short)p[1];
            lim = (short)p[2];
            b = (short)p[3];
            ai->script += OPERAND_WORDS;
            if (a >= FIRST_REGISTER) {
                a &= REGISTER_MASK;
                if (0)
                    work++; /* SHC regalloc barrier */
                a = work[a];
            }
            if (b >= FIRST_REGISTER) {
                b &= REGISTER_MASK;
                b = work[b];
            }
            switch (lim) {
            case AI_CALC_ADD:
                work[num] = a + b;
                break;
            case AI_CALC_SUBTRACT:
                work[num] = a - b;
                break;
            case AI_CALC_MULTIPLY:
                work[num] = a * b;
                break;
            case AI_CALC_DIVIDE:
                work[num] = a / b;
                break;
            case AI_CALC_MODULO:
                work[num] = a % b;
                break;
            case AI_CALC_OR:
                work[num] = a | b;
                break;
            case AI_CALC_AND:
                work[num] = a & b;
                break;
            }
            goto next;
        }
        case AI_OP_COMPARE_JUMP: {
            unsigned short *p = ai->script;
            short *work = ai->registers;
            int a = (short)p[0];
            int kind = (short)p[1];
            int b = (short)p[2];
            int to = (short)p[3];
            int yes = 0;
            ai->script += OPERAND_WORDS;
            if (a >= FIRST_REGISTER) {
                a &= REGISTER_MASK;
                a = work[a];
            }
            if (b >= FIRST_REGISTER) {
                b &= REGISTER_MASK;
                b = work[b];
            }
            switch (kind) {
            case AI_IS_EQUAL:
                yes = a == b;
                break;
            case AI_IS_NOT_EQUAL:
                yes = a != b;
                break;
            case AI_IS_GREATER:
                yes = a > b;
                break;
            case AI_IS_AT_LEAST:
                yes = a >= b;
                break;
            case AI_IS_LESS:
                yes = a < b;
                break;
            case AI_IS_AT_MOST:
                yes = a <= b;
                break;
            }
            if (!yes)
                goto next;
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            if (to >= FIRST_SCRIPT) {
                if (to >= FIRST_COMMON_SCRIPT) {
                    to -= FIRST_COMMON_SCRIPT;
                    ai_set_move_script(body, ai, g_ai_script_table[to]);
                } else {
                    to -= FIRST_SCRIPT;
                    ai_set_move_script(body, ai, ai->script_table[to]);
                }
                goto start;
            }
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            ai->script += to;
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            goto next;
            break;
        }
        case AI_OP_SET_COUNTER: {
            unsigned int to = (short)*ai->script++;
            int a = (short)*ai->script++;
            if (a >= FIRST_REGISTER)
                a = ai->registers[a - FIRST_REGISTER];
            if (to >= SCRIPT_COUNTERS)
                debug_log_stub(g_ai_counter_index_error_msg, to);
            else
                ai->registers[to] = a;
            goto next;
        }
        case AI_OP_SET_KIND: {
            unsigned int kind = (short)*ai->script++;
            if (kind >= SCRIPT_KINDS)
                debug_log_stub(g_ai_command_attribute_error_msg, kind);
            else {
                if (!ai->decision_cooldown && kind >= FIRST_ATTACK_KIND)
                    ai->decision_cooldown = ATTACK_COOLDOWN;
                ai->script_kind = kind;
                ai->script_interruptible = *ai->script++;
            }
            goto next;
        }
        case AI_OP_WAIT_DIRECTION: {
            unsigned short *p = ai->script;
            short *count = ai->counters;
            int low, high, now;
            if (ai->script_op != AI_WORD_WAIT_DIRECTION) {
                count[0] = 0;
                ai->script_op = AI_WORD_WAIT_DIRECTION;
            }
            now = (short)p[0];
            low = (short)p[1];
            high = (short)p[2];
            if (now == 0)
                now = ai->opponent_direction;
            else
                now = ai->opponent_facing;
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            if (++count[0] < WAIT_DIRECTION_FRAMES && (now < low || now > high)) {
                ai->script -= 1;
                left = 1.0f;
                break;
            }
            ai->script = p + OPERAND_WORDS;
            goto next;
        }
        case AI_OP_WAIT_SIGNED_DIRECTION: {
            unsigned short *p = ai->script;
            short *count = ai->counters;
            int low, high, now;
            if (ai->script_op != AI_WORD_WAIT_SIGNED) {
                count[0] = 0;
                ai->script_op = AI_WORD_WAIT_SIGNED;
            }
            now = (short)p[0];
            low = (short)p[1];
            high = (short)p[2];
            if (now == 0)
                now = ai->opponent_direction_signed;
            else
                now = ai->opponent_facing_signed;
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            if (++count[0] < WAIT_DIRECTION_FRAMES && (now < low || now > high)) {
                ai->script -= 1;
                left = 1.0f;
                break;
            }
            p += OPERAND_WORDS;
            ai->script = p;
            goto next;
        }
        case AI_OP_MOVE_TO_RANGE: {
            unsigned short *p = ai->script;
            short *count = ai->counters;
            if (ai->peak_guard_chance > ai->guard_chance_high) {
                ai->script = 0;
                ai->script_return = 0;
                ai->script_wait = 0.0f;
                break;
            }
            ai->script -= 1;
            if (ai->script_op != AI_WORD_MOVE_TO_RANGE) {
                count[0] = p[0];
                count[1] = ai->reach * (short)p[1] / RANGE_ONE;
                count[2] = p[2];
                count[3] = p[3];
                count[4] = rand_lfsr() & SC_ROLL_256;
                ai->script_op = AI_WORD_MOVE_TO_RANGE;
            }
            ai_react_to_opponent(body, ai, 0);
            left = ai->script_wait;
            break;
        }
        case AI_OP_RANDOM_BUTTONS: {
            unsigned short *p = ai->script;
            int bit, mask;
            num = p[0];
            mask = p[1];
            lim = p[2];
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            ai->script += RANDOM_BUTTON_WORDS;
            do
                bit = 1 << (rand_lfsr() & SC_ROLL_16);
            while ((bit & mask) == 0);
            ai->script_input = bit | lim;
            left = ai->script_wait = (unsigned int)num;
            break;
        }
        case AI_OP_SET_ATTACK: {
            unsigned short *p = ai->script;
            int a = p[0];
            int b = p[1];
            int c = p[2];
            int d = p[3];
            unsigned int skill = ai->skill;
            unsigned int extra;
            ai->unk_30 = a;
            ai->unk_32 = b;
            ai->script_level = c;
            ai->script_heights = d;
            ai->script += OPERAND_WORDS;
            extra = (PAUSE_SKILL_BASE - skill) >> PAUSE_SKILL_SHIFT;
            extra += extra >> 1;
            ai->pause_frames = ((PAUSE_SCALE_SKILL_BASE - skill) * a >> PAUSE_SCALE_SHIFT) +
                               (short)c * PAUSE_LEVEL_SCALE + extra;
            goto next;
        }
        case AI_OP_JUMP_BY_CHANCE: {
            unsigned short *p = ai->script;
            short chance = p[0];
            int luck;
            jump = p[1];
            luck = rand_lfsr() & SC_ROLL_4096;
            ai->script += 2;
            if (!((unsigned short)chance >= (unsigned int)luck))
                goto next;
            luck = jump;
            if (luck >= FIRST_SCRIPT) {
                if (luck >= FIRST_COMMON_SCRIPT) {
                    jump -= FIRST_COMMON_SCRIPT;
                    ai_set_move_script(body, ai, g_ai_script_table[jump]);
                } else {
                    jump -= FIRST_SCRIPT;
                    ai_set_move_script(body, ai, ai->script_table[jump]);
                }
                goto start;
            }
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            ai->script += jump;
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            goto next;
            goto next;
        }
        case AI_OP_JUMP: {
            unsigned short *p = ai->script;
            jump = p[0];
            ai->script += 1;
            if (jump >= FIRST_SCRIPT) {
                if (jump >= FIRST_COMMON_SCRIPT) {
                    jump -= FIRST_COMMON_SCRIPT;
                    ai_set_move_script(body, ai, g_ai_script_table[jump]);
                } else {
                    jump -= FIRST_SCRIPT;
                    ai_set_move_script(body, ai, ai->script_table[jump]);
                }
                goto start;
            }
            if (0)
                jump = 0; /* SHC regalloc barrier */
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            ai->script += jump;
            for (;;) {
                break;
            } /* SHC regalloc barrier */
            goto next;
            goto next;
        }
        case AI_OP_WAIT_FOR_HIT: {
            Hit *hit = enemy->attack;
            ai->script_input = 0;
            left = hit->start_frame - enemy->last_frame - 2.0f;
            if ((int)left < 0)
                left = 0.0f;
            ai->script_wait = left;
            break;
        }
        case AI_OP_DEMO_SCENE:
            cmdlist_setup_demo_scene(body, 1, 1);
            goto next;
        case AI_OP_SET_COOLDOWN: {
            short kind = *ai->script;
            ai->script += 1;
            if (ai->decision_cooldown <= MAX_SHORT_COOLDOWN)
                ai->decision_cooldown = kind;
            goto next;
        }
        default:
            debug_log_stub(g_ai_extended_command_error_msg, word);
            break;
        }
    } else {
        ai->script_input = word;
        left = ai->script_wait = (short)*ai->script++;
    }
}
/* Hold the buttons until the wait is over. */
wait:
    if (left != 0.0f) {
        int mode;
        ai->script_wait = left - body->motion_rate;
        mode = ai->script_input;
        for (;;) {
            break;
        } /* SHC regalloc barrier */
        body->buttons_held = mode;
        ai->hold_buttons = mode;
    }
}

/* Starts a move script and runs its first step. */
void ai_start_move_script(Body *body, Entry *cpu, unsigned short *move)
{
    cpu->last_move = -1;
    cpu->script_start = move;
    cpu->script = move + SCRIPT_HEADER_WORDS;
    cpu->script_return = 0;
    cpu->script_op = 0;
    cpu->script_wait = 0.0f;
    cpu->script_input = 0;
    cpu->script_kind = NO_SCRIPT_KIND;
    cpu->script_interruptible = 0;
    cpu->mode = 0;
    if (cpu->victory_delay > 0)
        cpu->victory_delay = NO_VICTORY;
    ai_run_move_script(body, cpu);
}

/* Walking and running towards or around the opponent, or attacking when the distance is right. */
#define DECISION_REACT 5
#define THREAT_SHARE 4
#define LATE_IN_MOVE_FRAMES 10
#define STANCE_MOVE_FIRST 8
#define STANCE_MOVE_LAST 10
#define STANCE_END_MARGIN 100
#define WALK_SKILL 130
#define WALK_GUARD_CHANCE 1000
#define WALK_GUARD_RATE 1444
#define REACH_SHARE 4
#define STRIKE_RANGE_NEAR (-1000)
#define STRIKE_RANGE_FAR 400
#define STRIKE_ANYWAY_ROLL 25000
#define COLLECT_REACH 1500
#define FULL_LIST_SKILL 160
#define COLLECT_HEIGHTS 7555
#define DIRECTION_ROLL_SCALE 8192
#define SIDE_CHOICES 3
#define STEP_FAR_MARGIN 400
#define BEGINNER_SKILL 40
#define STEP_ROLL_BIT 8
#define STEP_SIDE_A 11
#define STEP_SIDE_B 12
#define STEP_BACK_A 8
#define STEP_BACK_B 9
#define RANDOM_STEP_SHIFT 5
#define RANDOM_STEP_MASK 7
#define FIRST_RANDOM_STEP 8
#define STEP_BYTES 8
#define NEED_FIELD_MASK 15
#define NEED_FIELD_2_SHIFT 8
#define NEED_FIELD_3_SHIFT 16
#define LAST_PROBE 5
#define STEP_TRIES 3
#define READ_STICK_SKILL 100
#define READ_STICK_SKILL_BASE 256
#define READ_STICK_SKILL_SCALE 256
#define READ_STICK_AGGRESSION_SCALE 8
#define READ_STICK_DIVISOR 4
#define WATCH_DISTANCE_SCALE 3000
#define WATCH_DISTANCE_ONE 4096
#define WATCH_DISTANCE_EXTRA 4
#define HALF_TURN_MASK 2047
#define FAR_MARGIN 1000
#define PROBE_RIGHT 1
#define PROBE_BACK_RIGHT 2
#define PROBE_BACK_LEFT 4
#define PROBE_LEFT 5
#define JUMP_MIN_SPEED 10
#define JUMP_CHANCE 5000
#define BLOCK_STEP_MASK 3
#define BLOCK_NEAR_DISTANCE 5.0f
#define BLOCK_CONFIDENCE 3072
#define STRAIGHT_CONFIDENCE 2048
#define RETREAT_COUNTER 14
#define BUTTONS_AND_STICK 0x3FC0
#define WALK_TIME_DISTANCE 2048
#define WALK_MIN_FRAMES 18

/* Answers what the opponent does: starts a move, or sets the direction to hold and for how long. */
void ai_react_to_opponent(Body *body, Entry *ai, int force)
{
    int odds[4];
    Body *other, *enemy;
    int kind;

    *(Odds *)odds = g_ai_react_odds_by_level;
    enemy = body->opponent;
    ai->decision_source = DECISION_REACT;
    /* Fighters with a special stance leave it first. */
    if (ai->special_stance) {
        ai->decision_cooldown = 2;
        ai->pause_frames = 0;
        ai_end_move_script(body, ai);
        kind = body->move_family;
        if (kind == SC_CHAR_MITSURUGI || kind == SC_CHAR_NIGHTMARE || kind == SC_CHAR_SIEGFRIED) {
            ai_set_move_script(body, ai, g_ai_script_kamae_kai);
            return;
        }
    }
    /* On the ground: attack when the distance allows it. */
    if (!body->is_running || body->crouching || force) {
        struct {
            Step list[17];
        } work;
        Step *base = work.list;
        int reach;
        Step *step;

        *(Steps *)&work = g_ai_react_step_table;
        reach = ai->reach - ai->threat_distance / THREAT_SHARE;
        if (body->attack_phase &&
            body->early_end_frame - (int)body->last_frame > LATE_IN_MOVE_FRAMES)
            return;
        kind = ai->character;
        if (kind == SC_CHAR_MITSURUGI || kind == SC_CHAR_SIEGFRIED || kind == SC_CHAR_NIGHTMARE) {
            unsigned int stance = ai->move;
            if (stance >= STANCE_MOVE_FIRST && stance <= STANCE_MOVE_LAST &&
                ai->distance > ai->reach + STANCE_END_MARGIN) {
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
                return;
            }
        }
        if ((abs(ai->opponent_direction_signed) <= ai->skill) >= WALK_SKILL &&
            (ai->guard_chance >= reach / REACH_SHARE + WALK_GUARD_CHANCE ||
             (rand_lfsr() & SC_ROLL_4096) >=
                 ai->guard_rate - reach / REACH_SHARE + WALK_GUARD_RATE))
            goto walk;
        reach = ai->distance - reach;
        if ((reach > STRIKE_RANGE_NEAR && reach < STRIKE_RANGE_FAR) ||
            rand_lfsr() > STRIKE_ANYWAY_ROLL) {
            Choice **row = (Choice **)g_ai_character_choice_tables[body->move_family],
                   *choice = row[0];
            int again = 0;
            int n;
            reach = COLLECT_REACH;
            if (ai->skill < FULL_LIST_SKILL)
                n = ai_collect_quick_attacks(ai, choice, 0);
            else
                n = ai_collect_attacks(ai, choice, ai->distance, COLLECT_HEIGHTS, reach);
            if (0)
                again = 0; /* SHC regalloc barrier */
        again:
            if (n) {
                Choice *move;
                n = rand_lfsr() % n;
                move = g_ai_attack_candidates[n];
                ai_start_move_script(body, ai, move->move);
                ai->counters[7] = 0;
                move->frame = g_match_fight_time + move->cooldown;
            } else if (!again) {
                again = 1;
                n = ai_collect_attacks_by_odds(ai, choice, ai->distance, COLLECT_HEIGHTS, reach,
                                               ai->skill, ai->guard_rate);
                goto again;
            }
            return;
        } else {
            int row = ai->personality;
            int yes = !((rand_lfsr() & SC_ROLL_4096) >= odds[row]);
            if (ai->distance < ai->reach / 2 && yes) {
                if (rand_lfsr() > ai->opponent_direction * DIRECTION_ROLL_SCALE)
                    goto fall;
            }
        }
    walk:
        kind = body->move_number;
        if (kind && kind != 2) {
            if (body->is_running)
                goto hold;
            ai->script_input = 0;
            ai->hold_buttons = 0;
            body->buttons_held = 0;
            ai->script = 0;
            ai->script_return = 0;
            ai->script_wait = 0.0f;
            return;
        }
        {
            int side = ai->opponent_direction;
            unsigned short *move;
            int i;
            if (abs(ai->opponent_direction_signed) <= 1)
                side = (rand_lfsr() % SIDE_CHOICES - 1) & OCTANT_MASK;
            step = &base[side];
            if (0)
                step = base; /* SHC regalloc barrier */
            if (!step->move) {
                int far = ai->reach + STEP_FAR_MARGIN;
                int skill = ai->skill;
                far += far >> 1;
                if ((int)(g_fighter_distance * SC_MILLI) < far && skill < BEGINNER_SKILL) {
                    int held = enemy->buttons_held;
                    if ((held & SC_PAD_UP_DOWN) && enemy->is_running &&
                        (rand_lfsr() & SC_ROLL_256) < skill) {
                        if (held & SC_PAD_DOWN) {
                            step = !(rand_lfsr() & STEP_ROLL_BIT) ? &work.list[STEP_SIDE_A]
                                                                  : &work.list[STEP_SIDE_B];
                        } else {
                            step = !(rand_lfsr() & STEP_ROLL_BIT) ? &work.list[STEP_BACK_A]
                                                                  : &work.list[STEP_BACK_B];
                        }
                    } else {
                        step = (Step *)((char *)base +
                                        ((rand_lfsr() >> RANDOM_STEP_SHIFT & RANDOM_STEP_MASK) +
                                         FIRST_RANDOM_STEP) *
                                            STEP_BYTES);
                    }
                } else
                    step = &base[10];
            }
            move = 0;
            i = 0;
            do {
                unsigned int need = step->need;
                unsigned int part = need & NEED_FIELD_MASK;
                if (part <= LAST_PROBE && !ai->edge_probe[part]) {
                    part = need >> NEED_FIELD_2_SHIFT & NEED_FIELD_MASK;
                    if (part > LAST_PROBE || (part <= LAST_PROBE && !ai->edge_probe[part])) {
                        need = need >> NEED_FIELD_3_SHIFT & NEED_FIELD_MASK;
                        if (need > LAST_PROBE || (need <= LAST_PROBE && !ai->edge_probe[need])) {
                            move = step->move;
                            i = STEP_TRIES;
                        }
                    }
                    if (i != STEP_TRIES)
                        step = (Step *)((char *)base +
                                        ((rand_lfsr() >> RANDOM_STEP_SHIFT & RANDOM_STEP_MASK) +
                                         FIRST_RANDOM_STEP) *
                                            STEP_BYTES);
                }
                i++;
            } while (i < STEP_TRIES);
            if (!move)
                move = g_ai_script_escape_back_run;
            ai_start_move_script(body, ai, move);
        }
    } else {
        int out, turn, skew, held, yes, block, limit, near80, flag;
        short *part;
    /* While running: keep running, sidestep or turn away from the edge. */
    hold:
        other = body->opponent;
        block = ai->block_buttons;
        turn = ai->turn_buttons;
        out = 0;
        part = ai->counters;
        if (!other->on_right_side)
            flag = SC_PAD_RIGHT;
        else
            flag = SC_PAD_LEFT;
        if (ai->skill > READ_STICK_SKILL ||
            (rand_lfsr() + ai->opening_count) * 2 >
                (ai->react_threshold * 2 +
                 (READ_STICK_SKILL_BASE - ai->skill) * READ_STICK_SKILL_SCALE +
                 (AGGRESSION_FULL - ai->aggression) * READ_STICK_AGGRESSION_SCALE) /
                    READ_STICK_DIVISOR)
            held = other->buttons_held;
        else if ((rand_lfsr() & SC_ROLL_512) < ai->skill)
            held = other->buttons_held & SC_PAD_LEFT_RIGHT;
        else
            held = 0;
        {
            unsigned short *all = (unsigned short *)ai;
            int test = part[2];
            int value = (rand_lfsr() & g_ai_reaction_test_random_masks[test]) + part[3];
            int now = all[g_ai_reaction_test_fields[test]];
            if (0)
                test++; /* SHC regalloc barrier */
            if (test == 2)
                yes = value < now;
            else
                yes = value > now;
        }
        near80 = ai->distance;
        if (skew >= part[1] * 0 + 2800)
            ;
        limit = part[1] * WATCH_DISTANCE_SCALE / WATCH_DISTANCE_ONE;
        limit += limit / WATCH_DISTANCE_EXTRA;
        if (yes && near80 < limit && !((block | SC_PAD_UP_DOWN) & held) &&
            ((ai->opponent_angle_abs & HALF_TURN_MASK) > part[0] ||
             ai->guard_chance > ai->guard_chance_low)) {
            ai->script_kind = 0;
            ai->script = 0;
            ai->script_return = 0;
            ai->script_wait = 0.0f;
            return;
        }
        {
            short *mode = part + 4;
            if ((!(held & flag) && ai->distance >= ai->reach + FAR_MARGIN) || !other->is_running)
                goto far;
        near : {
            int right, step, mask, left, jump, back, ahead;
            unsigned int c, b, a, d;
            if (0)
                enemy = other; /* SHC regalloc barrier */
            if (!other->on_right_side) {
                ahead = SC_PAD_DOWN;
                back = SC_PAD_UP;
                if (0)
                    turn++; /* SHC regalloc barrier */
                a = PROBE_LEFT;
                b = PROBE_BACK_LEFT;
                c = PROBE_BACK_RIGHT;
                d = PROBE_RIGHT;
            } else {
                ahead = SC_PAD_UP;
                if (0)
                    mask++; /* SHC regalloc barrier */
                back = SC_PAD_DOWN;
                a = PROBE_RIGHT;
                b = PROBE_BACK_RIGHT;
                c = PROBE_BACK_RIGHT;
                if (0)
                    left = mask; /* SHC regalloc barrier */
                if (0)
                    b = left; /* SHC regalloc barrier */
                d = PROBE_LEFT;
            }
            mask = turn;
            if (0)
                held = yes; /* SHC regalloc barrier */
            if (0)
                c = limit; /* SHC regalloc barrier */
            jump = ai->distance_speed > JUMP_MIN_SPEED && rand_lfsr() < JUMP_CHANCE;
            step = mode[0];
            if (!(step & BLOCK_STEP_MASK) ||
                (!(step & 1) && g_fighter_distance < BLOCK_NEAR_DISTANCE) ||
                ai->confidence < BLOCK_CONFIDENCE)
                mask = 0;
            left = ahead | mask;
            if (0)
                d = jump; /* SHC regalloc barrier */
            right = back | mask;
            if (0)
                right++; /* SHC regalloc barrier */
            if (held & SC_PAD_DOWN) {
                if (jump || ai->confidence < STRAIGHT_CONFIDENCE || ai->edge_probe[a] ||
                    ai->edge_probe[b])
                    out = left;
                else if (!ai->edge_probe[d])
                    out = right;
                else if (!ai->edge_probe[a])
                    out = left;
                else {
                    int row = ai->personality;
                    yes = (rand_lfsr() & SC_ROLL_4096) > odds[row];
                    if (ai->distance < ai->reach / 2 && yes) {
                    fall:
                        ai_set_move_script(body, ai, g_ai_script_escape_back_run);
                        ai->counters[7] = RETREAT_COUNTER;
                        return;
                    }
                    out = (ai->hold_buttons & SC_PAD_UP_DOWN) | mask;
                    if (!out)
                        out = SC_PAD_UP;
                }
            } else if (held & SC_PAD_UP) {
                if (0)
                    c = held; /* SHC regalloc barrier */
                if (jump || ai->confidence < STRAIGHT_CONFIDENCE || ai->edge_probe[d] ||
                    ai->edge_probe[c])
                    out = right;
                else if (!ai->edge_probe[a])
                    out = left;
                else if (!ai->edge_probe[d])
                    out = right;
                else {
                    out = (ai->hold_buttons & SC_PAD_UP_DOWN) | mask;
                    if (!out)
                        out = SC_PAD_UP;
                }
            }
            goto done;
        }
        far:
            if (!(mode[0] & BLOCK_STEP_MASK) ||
                (!(mode[0] & BLOCK_STEP_MASK) && g_fighter_distance < BLOCK_NEAR_DISTANCE) ||
                ai->confidence < BLOCK_CONFIDENCE)
                goto near;
            out = (ai->hold_buttons & SC_PAD_UP_DOWN) | turn;
            if (!out)
                out = SC_PAD_UP;
        }
    /* Hold the chosen direction for a while. */
    done:
        ai->script_kind = 0;
        out &= BUTTONS_AND_STICK;
        if (out) {
            ai->hold_buttons = out;
            ai->script_input = out;
        }
        if (ai->script) {
            ai->script_wait = ai->distance / WALK_TIME_DISTANCE * 2 + WALK_MIN_FRAMES;
            ai->hold_time = 0.0f;
        } else {
            ai->script_wait = 0.0f;
            ai->hold_time = ai->distance / WALK_TIME_DISTANCE * 2 + WALK_MIN_FRAMES;
        }
    }
    if (!body->opponent->attack_phase && abs(ai->opponent_facing_signed) > 1) {
        ai->decision_cooldown = 2;
        ai->pause_frames = 0;
    }
}
