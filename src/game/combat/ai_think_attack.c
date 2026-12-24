/* @unit 8c09abe0-8c09c620 -round=zero -speed */
/* Computer player: decides which attack to start, and how to punish an opening. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"
typedef struct {
    unsigned short *move;
    unsigned short level, cooldown, frame, character;
} Choice;
typedef struct {
    int v[4];
} Odds;
typedef struct {
    unsigned short player;
    char unk_02[2];
    unsigned short personality;
    char unk_06[8];
    unsigned short mode; /* 0x0E */
    char unk_10[0x2E - 0x10];
    short last_choice;
    char unk_30[0x3C - 0x30];
    short life, opponent_life;
    char unk_40[2];
    short character; /* 0x42 */
    unsigned short state; /* 0x44 */
    char unk_46[0x4E - 0x46];
    unsigned short opponent_direction;
    short opponent_direction_signed, opponent_facing, opponent_facing_signed;
    char unk_56[0x5E - 0x56];
    short distance_speed;
    unsigned short range_margin, guard_chance_low, guard_chance_high, level, react_threshold,
        guard_threshold;
    short unk_6C;
    unsigned short guard_rate;
    char unk_70[4];
    unsigned short reach, opponent_reach, guard_chance, peak_guard_chance, opponent_move_uses,
        unk_7E;
    short distance;
    union {
        unsigned short pairs[4];
        char hits[8];
    } edge_probe;
    char unk_8A[0xA4 - 0x8A];
    short taunting, decision_source;
    char unk_A8[0xB0 - 0xA8];
    unsigned short *last; /* 0xB0 */
    char unk_B4[0xBC - 0xB4];
    int script_input;
    char unk_C0[0xD0 - 0xC0];
    unsigned short opening_count;
    char unk_D2[0xDA - 0xD2];
    short threat_phase;
    char unk_DC[0xE0 - 0xDC];
    short decision_cooldown;
    char unk_E2[2];
    short victory_delay;
    char unk_E6[0xF8 - 0xE6];
    int hold_buttons;
    float hold_time;
} Attack;
typedef struct {
    char unk_00[52];
    float y;
} Weapon;
typedef struct {
    char unk_00[16];
    unsigned short attack_index;
} Move;
typedef struct Body Body;
struct Body {
    char unk_0000[0x5C30];
    int character; /* 0x5C30 */
    char unk_5C34[0x5CC4 - 0x5C34];
    int move_family;
    char unk_5CC8[0x5D38 - 0x5CC8];
    Body *opponent; /* 0x5D38 */
    char unk_5D3C[0x5DB8 - 0x5D3C];
    Weapon *last_root_matrix;
    char unk_5DBC[0x7888 - 0x5DBC];
    int buttons_held; /* 0x7888 */
    char unk_788C[0x78B8 - 0x788C];
    int input_enabled;
    char unk_78BC[0x7AA0 - 0x78BC];
    int early_end_frame;
    char unk_7AA4[0x7AC4 - 0x7AA4];
    float last_frame;
    char unk_7AC8[0x7BD0 - 0x7AC8];
    Move *move_header;
    char unk_7BD4[0x7C3C - 0x7BD4];
    int move_number;
    char unk_7C40[0x7C54 - 0x7C40];
    int is_running;
    int reaction;
    char unk_7C5C[0x7C64 - 0x7C5C];
    int crouching, lying, airborne;
    char unk_7C70[0x7C7C - 0x7C70];
    int throw_role;
    char unk_7C80[0x7C90 - 0x7C80];
    int attack_phase;
    char unk_7C94[0x7DD4 - 0x7C94];
    float incoming_damage;
    char unk_7DD8[0x7DEC - 0x7DD8];
    int attack_swing;
    char unk_7DF0[0x86DC - 0x7DF0];
};
extern Body g_fighters[];
extern Choice *g_ai_attack_candidates[];
extern Choice g_ai_choice_mission_tame;
extern Odds g_ai_wakeup_roll_odds_by_level;
extern char g_ai_think_state_error_msg[];
extern int g_ai_attack_height_masks[];
extern Choice **g_ai_character_choice_tables[];
extern int g_system_demo_kind, g_system_mode_time;
extern int g_match_scene;
extern int g_match_fight_time;
extern float g_fighter_distance;
extern unsigned short g_ai_script_re_majin[], g_ai_script_a_nuke[], g_ai_script_b_nuke[],
    g_ai_script_back_back_run[], g_ai_script_run_forward[], g_ai_script_maai_forward[],
    g_ai_script_kamae_kai[], g_ai_script_oki_guard[], g_ai_script_temae_koro_oki[],
    g_ai_script_oku_koro_oki[], g_ai_script_temae_back_koro_oki[], g_ai_script_oku_back_koro_oki[],
    g_ai_script_run_guard_forward[], g_ai_script_escape_back_run[];
extern int rand_lfsr(void);
extern float rand_lfsr_unit(void);
extern int rand(void);
extern int abs(int number);
extern int mission_has_charge_bonus(Body *body);
extern int mission_has_guardable_immunity(Body *body);
extern int debug_log_stub(const char *format, ...);
extern int ai_get_aggression(Attack *ai);
extern int ai_set_move_script(Body *body, Attack *ai, unsigned short *move);
typedef int Start(Body *body, Attack *ai, unsigned short *move);
extern volatile Start ai_start_move_script;
extern void ai_react_to_opponent(Body *body, Attack *ai, int a);
extern int ai_collect_attacks_by_odds(Attack *ai, Choice *choice, unsigned int start, int heights,
                                      int range, int skill, int rate);
extern int ai_collect_attacks(Attack *ai, Choice *choice, unsigned int start, int heights,
                              int range);

/* Reading a move script: the kind, then the reach when the word 0xC008 comes next. */
#define MAX_CANDIDATES 128
#define KIND_WORD 7
#define KIND_CATCH 5
#define AI_WORD_SET_ATTACK 0xC008
#define UNKNOWN_REACH 10000
#define FIRST_ATTACK_KIND 4

/* Collect the attack choices that are quick enough; returns how many. */
int ai_collect_quick_attacks(Attack *attack, Choice *choice, int start)
{
    Choice **out = g_ai_attack_candidates;

    Body *body = &g_fighters[attack->player];
    int level = attack->level;
    int count = 0;
    unsigned short *last = attack->last;
    int hit =
        attack->edge_probe.pairs[0] | attack->edge_probe.pairs[1] | attack->edge_probe.pairs[2];
    int limit;
    unsigned short *code;
    unsigned int reach;
    limit = g_match_fight_time - start;

    code = choice->move;

    reach = attack->distance;

    for (; code != 0 && count < MAX_CANDIDATES; choice++, code = choice->move) {

        unsigned short character = choice->character;
        if (!character || character == body->character) {

            if (0)
                if (0)
                    choice++; /* SHC regalloc barrier */
            if (0)
                if (0)
                    choice++; /* SHC regalloc barrier */
            if (0)
                if (0)
                    choice++; /* SHC regalloc barrier */
            if (code != last && choice->level <= level && choice->frame <= limit) {

                int type;
                unsigned int frame;
                code += KIND_WORD;

                type = *code;

                if (0)
                    if (0)
                        type = code[0]; /* SHC regalloc barrier */
                code += 2;

                if (*code == AI_WORD_SET_ATTACK)
                    frame = code[2];
                else
                    frame = UNKNOWN_REACH;

                if (0)
                    if (0)
                        frame++; /* SHC regalloc barrier */
                for (;;) {
                    break;
                } /* SHC regalloc barrier */
                if (frame <= reach) {

                    if ((type == KIND_CATCH || type == 1) && hit)
                        ;
                    else {

                        *out++ = choice;

                        count++;
                    }
                }
            }
        }
    }
    return count;
}

/* What the computer player found itself doing. 0 to 10 also select its table of choices. */
#define THINK_NEUTRAL 0
#define THINK_CROUCHING 1
#define THINK_RUNNING 3
#define THINK_TURNED_AWAY 4
#define THINK_FOE_LYING 7
#define THINK_PUNISH 9
#define THINK_VARY 10
#define THINK_WAIT 11
#define THINK_GUARD 12
#define THINK_REACT 13
#define THINK_BACK_AWAY 14
#define THINK_NOT_ALLOWED 16
#define THINK_ADVANCE 17
#define THINK_STEP_FORWARD 18
#define THINK_RUN_GUARDING 19
#define THINK_ESCAPE 20
#define THINK_STAY_LOW 21
#define THINK_UNDECIDED 22

/* More tables of choices. */
#define CHOICES_OPENING 5
#define CHOICES_NEAR 6
#define CHOICES_VARY_A 7
#define CHOICES_VARY_B 8
#define VARY_A_ROLL 95
#define VARY_B_ROLL 50

/* Distances are in thousandths of a unit, guard_chance and the rates are out of 4096. */
#define RATE_ONE 4096
#define SPECIAL_GUARD_CHANCE 400
#define SPECIAL_MARGIN 200
#define SURE_GUARD_CHANCE 30000
#define DEMO_TAUNT_TIME 690
#define KO_SETTLE_TIME 3
#define LATE_IN_MOVE_FRAMES 9
#define SPEED_FRAMES_AHEAD 4
#define LEAST_DISTANCE 10
#define MOVE_LYING_HIT 439
#define SKILL_BONUS 33
#define THROW_SKILL_MARGIN 60
#define READ_THROW_LEVEL 400
#define READ_THROW_MARGIN 80
#define THROW_A_ROLL 19000

/* Heights that reach an airborne opponent, by how high it is. */
#define AIR_LOW 700
#define AIR_HIGH 900
#define AIR_LOW_HEIGHTS 0x700
#define AIR_HIGH_HEIGHTS 0x1300
#define AIR_MID_HEIGHTS 0x300
#define NO_ATTACK 0xFFFF
#define FIRST_NO_HEIGHT 0xC000
#define DAMAGE_TO_ROLL 32768.0f
#define TURNED_AWAY_FIRST 3
#define TURNED_AWAY_LAST 5
#define RUN_STRIKE_MARGIN 800

/* Pressing on: when the opponent is off balance, or when the own life is well ahead. */
#define LIFE_LEAD 16
#define PRESS_MARGIN 1200
#define PRESS_BASE 512
#define PRESS_AGGRESSION_SHARE 128
#define PRESS_ROLL_BONUS 555
#define LAST_HIT_REACTION 5
#define PUNISH_DISTANCE 1500
#define PUNISH_FRAMES 20
#define TIME_BONUS_SHIFT 4
#define TIME_BONUS_MAX 1024
#define VARY_MARGIN 500
#define VARY_LEVEL_MARGIN 63
#define VARY_ALWAYS_ROLL 252

/* Closing in. */
#define FAR_MARGIN 500
#define LEAVING_SPEED 8
#define OPENING_SHARE 32
#define RUN_IN_MARGIN 900
#define RUN_IN_FAR_MARGIN 2500

/* Attacking from the neutral stance: a collection is tried again with a wider range until something is found. */
#define LAST_TRY 3
#define RESPOND_ROLL 3500
#define SKILL_SCALE 4
#define RESPOND_GUARD_CHANCE 2000
#define RESPOND_MARGIN 1000
#define RESPOND_REACH_MARGIN 400
#define RESPOND_STAY_ROLL 10000
#define RANGE_BONUS_SHARE 8
#define ROLL_MARGIN 5000
#define FIRST_RANGE_MARGIN 300
#define RANGE_STEP 500
#define RANGE_STEP_SMALL 300
#define RANGE_STEP_LYING 800
#define RANGE_STEP_TURNED 1500
#define RANGE_STEP_FOE_LYING 250
#define RETRY_DISTANCE 4500
#define RETRY_ROLL_BITS 12
#define RETRY_RANGE 5000
#define RETRY_RANGE_PUNISH 3000
#define STAY_CLOSE_ROLL 2048
#define CROUCH_WAIT_ROLL 10000

/* Getting up. Common moves count from 4096. */
#define COMMON_MOVES 4096
#define MOVE_LYING_FACE_DOWN 4097
#define RISE_GUARD_MARGIN 1000
#define RISE_FORWARD_MARGIN 1000
#define RISE_STEP_FRAMES 3.0f
#define CROUCHING_OR_LYING 6
#define ROLL_SIDE_CHANCE 20000
#define MOST_FACING_STEPS 4
#define QUICK_FRAME_SHIFT 8
#define RUN_GUARDING_DISTANCE 3000

/* The opponent lies on the ground. */
#define MOVE_USE_BONUS 8
#define AVOID_RISE_DISTANCE 1800
#define STEP_CLOSER_DISTANCE 3500
#define KEEP_AWAY_DISTANCE 2000
#define FRONT_LEFT_PROBE 7
#define PUNISH_RATE_SHARE 8
#define PUNISH_STAY_ROLL 2000
#define QUICK_FRAMES_STEP 12

/* Decides what the computer player does next: which attack to start, or how to wait. */
int ai_think_attack(Body *body, Attack *cpu)
{
    Body *enemy = body->opponent;
    int state = 0;
    int level = cpu->level;
    int chance;
    int result;
    unsigned int taunt;
    int rate;
    int special;
    unsigned int seed;
    int dist;
    int busy;
    int heights;
    int range;
    int i;
    int found;
    int ahead;
    int tries;
    int mode;
    Choice **list;
    Choice *choice;
    Choice *move;
    chance = ai_get_aggression(cpu);
    rate = cpu->guard_rate;
    result = taunt = state;

    special = mission_has_charge_bonus(body) && cpu->guard_chance < SPECIAL_GUARD_CHANCE &&
              cpu->distance > cpu->reach - SPECIAL_MARGIN && !body->is_running;

    if (cpu->mode == 2)
        chance = RATE_ONE, rate = RATE_ONE;
    else if (cpu->guard_chance > SURE_GUARD_CHANCE && cpu->threat_phase) {
        cpu->decision_cooldown = 0;
        return 2;
    }
    cpu->last_choice = THINK_UNDECIDED;
    cpu->decision_source = 2;
    if (g_system_demo_kind && (cpu->taunting || g_system_mode_time > DEMO_TAUNT_TIME))
        taunt = cpu->taunting = 1;
    if (cpu->victory_delay <= 0 &&
        (!body->input_enabled ||
         (g_match_scene == SC_SCENE_KO && g_match_fight_time > KO_SETTLE_TIME))) {
        state = THINK_NOT_ALLOWED;
        goto done;
    }
    if (body->attack_phase && body->early_end_frame - (int)body->last_frame > LATE_IN_MOVE_FRAMES) {
        state = THINK_NOT_ALLOWED;
        goto done;
    }
    /* How far away the opponent will be in a moment. */
    seed = rand_lfsr() ^ (rand() >> 2);
    dist = (int)(g_fighter_distance * SC_MILLI) + cpu->distance_speed * SPEED_FRAMES_AHEAD;
    if (dist < 0)
        dist = LEAST_DISTANCE;
    cpu->distance = dist;

    /* Escape from a throw or a stun. */
    if (body->move_number == MOVE_LYING_HIT)
        if ((seed & 511) + SKILL_BONUS < level) {

            ai_start_move_script(body, cpu, g_ai_script_re_majin);
            return 0;
        }
    if (!mission_has_guardable_immunity(body) && body->throw_role == SC_THROW_VICTIM &&
        (rand_lfsr() & SC_ROLL_256) + THROW_SKILL_MARGIN < level) {
        unsigned short *move;
        if (level > READ_THROW_LEVEL || (seed >> 5 & 511) + READ_THROW_MARGIN < level) {
            if (enemy->buttons_held & SC_BTN_HORIZONTAL)
                goto first;
            else if (enemy->buttons_held & SC_BTN_VERTICAL) {
                move = g_ai_script_b_nuke;
                goto go;
            }
        }
        if (rand_lfsr() < THROW_A_ROLL)
        first:
            move = g_ai_script_a_nuke;
        else
            move = g_ai_script_b_nuke;
    go:
        ai_start_move_script(body, cpu, move);
        return 0;
    }
    busy = enemy->crouching;
    if (busy) {
        if (cpu->last_choice != 1 &&
            ((rand_lfsr() & SC_ROLL_512) > level || rand_lfsr() < cpu->react_threshold))
            busy = 0;
    } else {
        if (cpu->last_choice == 1 &&
            ((rand_lfsr() & SC_ROLL_512) > level || rand_lfsr() < cpu->react_threshold))
            busy = 1;
    }
    /* Which attack heights can hit, and which list of moves to choose from. */
    heights = 1 << cpu->opponent_direction;
    if (!enemy->airborne)
        heights |= g_ai_attack_height_masks[(busy != 0) * 2 + (enemy->lying != 0)];
    else {
        int height = enemy->last_root_matrix->y * SC_MILLI;
        if (height < AIR_LOW)
            heights |= AIR_LOW_HEIGHTS;
        else if (height > AIR_HIGH)
            heights |= AIR_HIGH_HEIGHTS;
        else
            heights |= AIR_MID_HEIGHTS;
    }
    list = g_ai_character_choice_tables[cpu->character];
    {
        int code = enemy->move_header->attack_index;
        if (code != NO_ATTACK && cpu->guard_chance < cpu->peak_guard_chance) {
            int far = code == NO_ATTACK || code >= FIRST_NO_HEIGHT;
            if ((rand_lfsr() & SC_ROLL_8192) - (int)(enemy->incoming_damage * DAMAGE_TO_ROLL) -
                    far * 1024 <
                rate) {
                if (!(enemy->attack_swing & SC_SWING_HORIZONTAL)) {
                    cpu->last_choice = THINK_REACT;
                    ai_react_to_opponent(body, cpu, 1);
                    return 0;
                }
                for (;;) {
                    break;
                } /* SHC regalloc barrier */
                choice = list[9];
                rate += rate;
                state = THINK_PUNISH;
                if (0)
                    ; /* SHC regalloc barrier */
                goto ready;
            }
        }
    }
    range = cpu->range_margin;
    if (body->lying)
        state = 2;
    else if (enemy->lying)
        state = THINK_FOE_LYING;
    else if (!body->crouching && cpu->opponent_direction >= TURNED_AWAY_FIRST &&
             cpu->opponent_direction <= TURNED_AWAY_LAST)
        state = THINK_TURNED_AWAY;
    else if (body->is_running && dist > cpu->reach - RUN_STRIKE_MARGIN)
        state = THINK_RUNNING;
    else if (body->crouching)
        state = 1;
    choice = list[state];
    if (state == 0) {
        int kind = enemy->reaction;
        ahead = cpu->life - LIFE_LEAD > cpu->opponent_life && cpu->opponent_life > LIFE_LEAD;
        if (kind == SC_REACTION_IMPACT_4 || kind == SC_REACTION_IMPACT_3 || ahead) {
            if (dist < cpu->reach + PRESS_MARGIN && abs(dist - cpu->opponent_reach) > range / 2) {
                if (!ahead ||
                    (rand_lfsr() & SC_ROLL_4096) >= PRESS_BASE - chance / PRESS_AGGRESSION_SHARE) {
                    for (;;) {
                        break;
                    } /* SHC regalloc barrier */
                    choice = list[5];
                    rate += rate >> 1;
                } else
                    goto wait;
            } else if (dist >= cpu->reach)
                goto skip;
            else {
                unsigned int reach = cpu->reach;
                int part;
                reach -= reach >> 2;
                part = rate >> 2;
                if (dist < reach)
                    rate -= part;
                else if (abs(cpu->opponent_direction_signed) <= 1)
                    rate += part;
                if ((rand_lfsr() & SC_ROLL_4096) + PRESS_ROLL_BONUS < rate) {
                    rate += rate >> 2;
                    state = THINK_PUNISH;
                } else {
                wait:
                    ai_start_move_script(body, cpu, g_ai_script_back_back_run);
                    state = THINK_BACK_AWAY;
                    goto done;
                }
            }
        } else if (cpu->mode == 1) {
            result = 2;
            goto done;
        }
    }
skip:

    /* An opponent who was just hit can be punished. */
    if (!body->lying && !enemy->lying && !body->airborne && enemy->reaction) {
        int own_reaction = body->reaction;
        if ((own_reaction > 0 && own_reaction <= LAST_HIT_REACTION) ||
            (dist < PUNISH_DISTANCE && rand_lfsr() / 2 > cpu->react_threshold)) {
            if (enemy->early_end_frame - (int)enemy->last_frame > PUNISH_FRAMES)
                state = THINK_PUNISH;
            else if (own_reaction) {
                state = THINK_GUARD;
                result = 2;
                goto done;
            }
        }
    }
ready:
    tries = 0;
    {
        int extra = g_match_fight_time >> TIME_BONUS_SHIFT;
        if (extra > TIME_BONUS_MAX)
            extra = TIME_BONUS_MAX;
        if (dist < cpu->reach)
            rate += (rate >> 3) + extra;
    }
    if ((state == THINK_CROUCHING || state == THINK_TURNED_AWAY || state == THINK_FOE_LYING) &&
        dist < cpu->reach)
        chance += chance >> 1;
    found = rand_lfsr();
    if (state == THINK_NEUTRAL && dist < cpu->reach + VARY_MARGIN &&
        ((found & 127) > level + VARY_LEVEL_MARGIN || (found >> 5 & 255) >= VARY_ALWAYS_ROLL)) {
        unsigned int pick = rand_lfsr();
        if ((pick & 255) < VARY_A_ROLL)
            pick = CHOICES_VARY_A;
        else if ((pick >> 6 & 255) < VARY_B_ROLL)
            pick = CHOICES_NEAR;
        else
            pick = CHOICES_VARY_B;
        choice = list[pick];
        state = THINK_VARY;
    }
    /* Look for a move in the chosen state; a state without one falls back to moving closer or away. */
    i = 0;
    switch (state) {
    case 0:
    start:
        mode = 0;
        if ((dist > cpu->opponent_reach && dist > cpu->reach + FAR_MARGIN) ||
            (cpu->distance_speed > LEAVING_SPEED && enemy->is_running &&
             dist > cpu->reach - FAR_MARGIN)) {
            if ((rand_lfsr() & SC_ROLL_4096) - level - cpu->opening_count / OPENING_SHARE <
                chance) {
                if (dist > cpu->reach + RUN_IN_MARGIN) {
                    if (dist > cpu->opponent_reach + RUN_IN_FAR_MARGIN)
                        ai_start_move_script(body, cpu, g_ai_script_run_forward);
                    else
                        ai_start_move_script(body, cpu, g_ai_script_maai_forward);
                    state = THINK_ADVANCE;
                } else {
                    cpu->last_choice = THINK_REACT;
                    ai_react_to_opponent(body, cpu, 1);
                    return 0;
                }
                result = 0;
                break;
            }
        }
        found = rand_lfsr() & SC_ROLL_4096;
        if (found > RESPOND_ROLL - cpu->guard_rate / 2) {
            int part = level * SKILL_SCALE;
            if (cpu->guard_chance < RESPOND_GUARD_CHANCE - part && dist > part + RESPOND_MARGIN) {
                int guard_roll, react_roll;
                if (dist < cpu->reach + RESPOND_REACH_MARGIN) {
                    if (rand_lfsr() < RESPOND_STAY_ROLL)
                        goto find;
                    range += cpu->reach / RANGE_BONUS_SHARE;
                }
                guard_roll = rand_lfsr();
                react_roll = rand_lfsr();
                if (guard_roll - ROLL_MARGIN < cpu->guard_threshold ||
                    (react_roll & 1023) < level) {
                    choice = list[CHOICES_NEAR];
                    mode = CHOICES_NEAR;
                } else if (taunt || react_roll - ROLL_MARGIN < cpu->react_threshold) {
                    choice = list[CHOICES_OPENING];
                    mode = CHOICES_OPENING;
                }
            }
        find:
            range -= FIRST_RANGE_MARGIN;
            do {
                found = ai_collect_attacks_by_odds(cpu, choice, dist, heights, !i ? range : -range,
                                                   level, rate);
                i++;
                if (!mode)
                    range += RANGE_STEP;
                else
                    range += RANGE_STEP_SMALL;
            } while (!found && i <= LAST_TRY);
            if (found) {
                int j = 0;
                int pick;
                unsigned short *code;
                do {
                    pick = seed % found;
                    move = g_ai_attack_candidates[pick];
                    code = move->move;
                    code += KIND_WORD;
                } while (j++ < LAST_TRY && *code >= FIRST_ATTACK_KIND &&
                         (rand_lfsr() & SC_ROLL_4096) > rate);
                if (special && rand_lfsr_unit() < 1.0f)
                    move = &g_ai_choice_mission_tame;
                ai_start_move_script(body, cpu, move->move);
                move->frame = g_match_fight_time + move->cooldown;
            } else if (++tries == 0 && dist < RETRY_DISTANCE && (rand_lfsr() & RETRY_ROLL_BITS)) {
                mode = CHOICES_NEAR;
                choice = list[CHOICES_NEAR];
                range = RETRY_RANGE;

                goto find;
            } else {
                for (;;) {
                    break;
                } /* SHC regalloc barrier */
                if (dist > cpu->reach || rand_lfsr() < STAY_CLOSE_ROLL) {
                    cpu->last_choice = THINK_REACT;
                    ai_react_to_opponent(body, cpu, 1);
                    return 0;
                } else {
                    result = 1;
                    mode = THINK_WAIT;
                }
            }
        } else if (special && rand_lfsr_unit() < 1.0f) {
            choice = &g_ai_choice_mission_tame;
            ai_start_move_script(body, cpu, choice->move);
        } else {
            cpu->last_choice = THINK_REACT;
            ai_react_to_opponent(body, cpu, 1);
            return 0;
        }
        state = mode;
        break;
    case 1:
        if (rand_lfsr() > cpu->react_threshold / 2) {
            range -= RANGE_STEP;
            do {
                found = ai_collect_attacks_by_odds(cpu, choice, dist, heights, !i ? range : -range,
                                                   level, rate);
                range += RANGE_STEP;
                i++;
            } while (!found && i <= LAST_TRY);
            if (found) {
                move = g_ai_attack_candidates[seed % found];
                ai_start_move_script(body, cpu, move->move);
                move->frame = g_match_fight_time + move->cooldown;
            } else if (dist < cpu->reach && rand_lfsr() < CROUCH_WAIT_ROLL) {
                state = THINK_WAIT;
                result = 1;
            } else
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
        } else {
            body->buttons_held |= SC_PAD_DOWN;
            state = THINK_STAY_LOW;
        }
        break;
    case 2: {
        int luck = (rand_lfsr() & SC_ROLL_4096) - cpu->opponent_move_uses * 64;
        int odds[4];
        int kind;
        int luck2;
        *(Odds *)odds = g_ai_wakeup_roll_odds_by_level;

        kind = body->move_number + COMMON_MOVES;

        if (kind != COMMON_MOVES && kind != MOVE_LYING_FACE_DOWN)
            break;
        {
            unsigned short *action;

            if (dist > cpu->opponent_reach + RISE_GUARD_MARGIN) {
                action = g_ai_script_oki_guard;
                goto go2;
            }
            if ((!cpu->opponent_facing && rand_lfsr() >> 2 < odds[cpu->personality]) ||
                ((!(enemy->attack_swing & SC_SWING_HORIZONTAL) ||
                  !(cpu->state & CROUCHING_OR_LYING)) &&
                 luck < chance)) {
                if (cpu->edge_probe.hits[1] || cpu->edge_probe.hits[2]) {
                    if (cpu->edge_probe.hits[4] || cpu->edge_probe.hits[5]) {
                        if (rand_lfsr() < ROLL_SIDE_CHANCE)
                            action = g_ai_script_temae_back_koro_oki;
                        else
                            action = g_ai_script_oku_back_koro_oki;
                    } else
                        action = g_ai_script_temae_koro_oki;
                } else if (cpu->edge_probe.hits[4] || cpu->edge_probe.hits[5])
                    action = g_ai_script_oku_koro_oki;
                else if (rand_lfsr() < ROLL_SIDE_CHANCE)
                    action = g_ai_script_oku_back_koro_oki;
                else
                    action = g_ai_script_temae_back_koro_oki;
            go2:
                ai_start_move_script(body, cpu, action);
                result = 0;
                goto done;
                break;
            } else if (cpu->guard_chance > (cpu->guard_chance_low + cpu->guard_chance_high) / 2) {
                state = THINK_GUARD;
                result = 2;
            } else {
                range -= RANGE_STEP;
                do {
                    found = ai_collect_attacks_by_odds(cpu, choice, dist, heights,
                                                       !i ? range : -range, level, rate);
                    range += RANGE_STEP_LYING;
                    i++;
                } while (!found && i <= 2);
                if (found) {
                    move = g_ai_attack_candidates[seed % found];
                    ai_start_move_script(body, cpu, move->move);
                    move->frame = g_match_fight_time + move->cooldown;
                } else if (dist < cpu->reach) {
                    state = THINK_WAIT;
                    result = 1;
                } else {
                    if (dist > cpu->reach + RISE_FORWARD_MARGIN)
                        ai_start_move_script(body, cpu, g_ai_script_maai_forward);
                    else {
                        cpu->hold_buttons = cpu->script_input = SC_PAD_RIGHT;
                        cpu->hold_time = RISE_STEP_FRAMES;
                    }
                    state = THINK_STEP_FORWARD;
                }
            }
        }
    out:
        break;
    }
    case THINK_RUNNING: {
        int facing_steps = MOST_FACING_STEPS - abs(cpu->opponent_facing_signed);
        if ((rand_lfsr() & SC_ROLL_128) < facing_steps * MOST_FACING_STEPS) {
            choice = list[0];
            goto start;
        }
        do {
            found = ai_collect_quick_attacks(cpu, choice, range >> QUICK_FRAME_SHIFT);
            range += RANGE_STEP;
            i++;
        } while (!found && i <= 2);
        if (found) {
            found = seed % found;
            move = g_ai_attack_candidates[found];
            if (special && rand_lfsr_unit() < 1.0f)
                move = &g_ai_choice_mission_tame;
            ai_start_move_script(body, cpu, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        } else if (dist < cpu->reach) {
            choice = list[0];
            goto start;
        } else {
            cpu->last_choice = THINK_REACT;
            ai_react_to_opponent(body, cpu, 0);
            return 0;
        }
        break;
    }
    case THINK_TURNED_AWAY:
        do {
            found = ai_collect_attacks_by_odds(cpu, choice, dist, heights, !i ? range : -range,
                                               level, rate);
            range += RANGE_STEP_TURNED;
            i++;
        } while (!found && i <= LAST_TRY);
        if (found) {
            move = g_ai_attack_candidates[seed % found];
            ai_start_move_script(body, cpu, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        } else if (dist > RUN_GUARDING_DISTANCE && (rand_lfsr() & 2047) < cpu->level) {
            ai_start_move_script(body, cpu, g_ai_script_run_guard_forward);
            state = THINK_RUN_GUARDING;
        } else {
            state = THINK_WAIT;
            result = 1;
        }
        break;
    case THINK_FOE_LYING:
        if (enemy->move_family == SC_CHAR_XIANGHUA &&
            cpu->level + cpu->opponent_move_uses * MOVE_USE_BONUS > (rand() & SC_ROLL_256) &&
            cpu->distance < (rand() & SC_ROLL_256) + AVOID_RISE_DISTANCE) {
            ai_start_move_script(body, cpu, g_ai_script_escape_back_run);
            break;
        }
        do {
            found = ai_collect_attacks_by_odds(cpu, choice, dist, heights, !i ? range : -range,
                                               level, rate);
            range += RANGE_STEP_FOE_LYING;
            i++;
        } while (!found && i <= LAST_TRY);
        if (found) {
            move = g_ai_attack_candidates[seed % found];
            ai_start_move_script(body, cpu, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        } else if (abs(cpu->opponent_direction_signed) <= 1 && !cpu->edge_probe.hits[0] &&
                   dist > STEP_CLOSER_DISTANCE) {
            ai_start_move_script(body, cpu, g_ai_script_maai_forward);
            state = THINK_ADVANCE;
        } else if (dist > KEEP_AWAY_DISTANCE || cpu->edge_probe.hits[0] ||
                   cpu->edge_probe.hits[1] || cpu->edge_probe.hits[FRONT_LEFT_PROBE] ||
                   (rand_lfsr() & SC_ROLL_4096) > rate) {
            cpu->last_choice = THINK_REACT;
            ai_react_to_opponent(body, cpu, 1);
            return 0;
        } else {
            state = THINK_WAIT;
            result = 1;
        }
        break;
    case THINK_PUNISH:
        if ((rand_lfsr() & SC_ROLL_4096) > RATE_ONE - (chance + rate) / PUNISH_RATE_SHARE) {
            choice = list[0];
            range -= range >> 2;
            do {
                found = ai_collect_attacks(cpu, choice, dist, heights, !i ? range : -range);
                range += RANGE_STEP_FOE_LYING;
                i++;
            } while (!found && i <= LAST_TRY);
            if (found) {
                move = g_ai_attack_candidates[seed % found];
                ai_start_move_script(body, cpu, move->move);
                move->frame = g_match_fight_time + move->cooldown;
            } else if (++tries == 0 && dist < RETRY_DISTANCE && (rand_lfsr() & RETRY_ROLL_BITS)) {
                choice = list[0];
                range = RETRY_RANGE_PUNISH;

                goto find;
            } else {
                for (;;) {
                    break;
                } /* SHC regalloc barrier */
                if (dist > cpu->reach || rand_lfsr() < PUNISH_STAY_ROLL) {
                    ai_start_move_script(body, cpu, g_ai_script_escape_back_run);
                    state = THINK_ESCAPE;
                } else {
                    state = THINK_WAIT;
                    result = 1;
                }
            }
        }
        break;
    case THINK_VARY:
        range = 0;
        do {
            found = ai_collect_quick_attacks(cpu, choice, range);
            range += QUICK_FRAMES_STEP;
            i++;
        } while (!found && i <= LAST_TRY);
        if (found) {
            found = seed % found;
            move = g_ai_attack_candidates[found];
            if (special && rand_lfsr_unit() < 1.0f)
                move = &g_ai_choice_mission_tame;
            ai_start_move_script(body, cpu, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        }
        break;
    default:
        debug_log_stub(g_ai_think_state_error_msg, state);
        break;
    }
done0:
done:
    cpu->last_choice = state;
    return result;
}

/* Punishing. */
#define USUAL_REACH 2300
#define REACH_SCALE 18
#define REACH_DIVISOR 16
#define PUNISH_BASE_DISTANCE 1100
#define VOLDO_DISTANCE 300
#define HWANG_DISTANCE 600
#define XIANGHUA_DISTANCE 765
#define THREAT_THROW 128
#define THROW_RANGE_BONUS 1234
#define RANGE_MARGIN_LEAST 777

/* The same choice when the other fighter leaves an opening. */
int ai_think_punish(Body *body, Attack *cpu)
{
    Body *enemy = body->opponent;
    int level = cpu->level;
    int state = 3;
    int rate, dist;
    ai_get_aggression(cpu);
    rate = cpu->guard_rate;
    rate += rate;
    if (cpu->mode == 2)
        rate = RATE_ONE;
    cpu->last_choice = THINK_UNDECIDED;
    cpu->decision_source = 2;
    if ((!body->input_enabled && cpu->victory_delay <= 0) ||
        (g_match_scene == SC_SCENE_KO && g_match_fight_time > KO_SETTLE_TIME))
        state = THINK_NOT_ALLOWED;
    else {
        unsigned int seed = rand_lfsr() ^ (rand() >> 2);
        int dist = (int)(g_fighter_distance * SC_MILLI) +
                   (cpu->reach - USUAL_REACH) * REACH_SCALE / REACH_DIVISOR + PUNISH_BASE_DISTANCE;
        int heights;
        int skew;
        int range;
        int found;
        Choice **list;
        Choice *choice;
        switch (cpu->character) {
        case SC_CHAR_VOLDO:
            dist -= VOLDO_DISTANCE;
            break;
        case SC_CHAR_HWANG:
            dist += HWANG_DISTANCE;
            break;
        case SC_CHAR_XIANGHUA:
            dist += XIANGHUA_DISTANCE;
            break;
        }
        if (dist < 0)
            dist = LEAST_DISTANCE;
        heights = 1 << cpu->opponent_direction;
        if (!enemy->airborne)
            heights |= g_ai_attack_height_masks[(enemy->crouching != 0) * 2 + (enemy->lying != 0)];
        else {
            int height = enemy->last_root_matrix->y * SC_MILLI;
            if (height < AIR_LOW)
                heights |= AIR_LOW_HEIGHTS;
            else if (height > AIR_HIGH)
                heights |= AIR_HIGH_HEIGHTS;
            else
                heights |= AIR_MID_HEIGHTS;
        }
        list = g_ai_character_choice_tables[cpu->character];
        choice = list[3];
        range = skew;
        if ((cpu->state & THREAT_THROW) && (rand_lfsr() & SC_ROLL_256) < level) {
            found = rate * 2;
            rate = rate + (rate >> 1);
            range += THROW_RANGE_BONUS;
        }
        if (range < RANGE_MARGIN_LEAST)
            range = RANGE_MARGIN_LEAST;
        found = ai_collect_attacks_by_odds(cpu, choice, dist, heights, range, level, rate);
        if (found) {
            Choice *move = g_ai_attack_candidates[seed % found];
            ai_set_move_script(body, cpu, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        }
    }
    cpu->last_choice = state;
    return 0;
}
