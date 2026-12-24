/* @unit 8c098a40-8c0997e0 -round=zero -speed */
/* Computer player: decides how to guard, dodge or step away. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"
typedef struct {
    unsigned short *move;
    unsigned short level;
    short cooldown;
    short frame;
    unsigned short character;
} Choice;
typedef struct {
    short side, level, unk_04;
    unsigned short base_hold_time;
    unsigned short unk_08, unk_0A, unk_0C;
    unsigned short mode; /* 0x0E */
    char unk_10[0x2A - 0x10];
    short edge_seen, last_edge_distance, last_choice;
    char unk_30[0x42 - 0x30];
    short character; /* 0x42 */
    unsigned short threat_flags;
    short guard_chosen, unk_48, opponent_angle;
    char unk_4C[0x50 - 0x4C];
    short opponent_direction_signed;
    unsigned short opponent_facing;
    char unk_54[0x66 - 0x54];
    unsigned short skill, react_threshold, unk_6A;
    short pause_frames;
    unsigned short guard_rate, unk_70, impact_rate, unk_74, opponent_reach, guard_chance,
        peak_guard_chance, opponent_move_uses, unk_7E;
    short distance;
    char unk_82[0x94 - 0x82];
    unsigned short unk_94;
    char unk_96[0xA0 - 0x96];
    short limb_reach_checked, unk_A2, taunting, decision_source;
    char unk_A8[0xBC - 0xA8];
    int script_input;
    char unk_C0[0xF4 - 0xC0];
    int last_held, hold_buttons;
    float hold_time;
} Entry;
typedef struct {
    char unk_00[16];
    unsigned short attack_index;
} Anim;
typedef struct {
    char unk_00[30];
    short flags;
    char unk_20[4];
} Frame;
typedef struct {
    char unk_00[6];
    signed char start_frame;
} Hit;
typedef struct Body Body;
struct Body {
    char unk_0000[0x5CE4];
    int on_right_side;
    char unk_5CE8[0x5D38 - 0x5CE8];
    Body *opponent; /* 0x5D38 */
    char unk_5D3C[0x5DB0 - 0x5D3C];
    float *root_matrix;
    char unk_5DB4[0x7888 - 0x5DB4];
    int buttons_held;
    char unk_788C[0x7918 - 0x788C];
    float opponent_angle;
    char unk_791C[0x7AA0 - 0x791C];
    int early_end_frame;
    char unk_7AA4[0x7AC4 - 0x7AA4];
    float last_frame;
    char unk_7AC8[0x7B8C - 0x7AC8];
    Frame *attack_tables[17];
    Anim *move_header;
    char unk_7BD4[0x7C04 - 0x7BD4];
    Hit *attack;
    char unk_7C08[0x7C40 - 0x7C08];
    int move_bank;
    char unk_7C44[0x7C54 - 0x7C44];
    int is_running;
    int reaction;
    char unk_7C5C[0x7C64 - 0x7C5C];
    int crouching;
    int lying;
    int airborne;
    char unk_7C70[0x7C80 - 0x7C70];
    int guard;
    char unk_7C84[0x7DD4 - 0x7C84];
    float incoming_damage;
    char unk_7DD8[0x7DEC - 0x7DD8];
    int attack_swing;
    char unk_7DF0[0x86B8 - 0x7DF0];
    float motion_rate;
    char unk_86BC[0x86DC - 0x86BC];
};
extern Choice *g_ai_attack_candidates[];
extern unsigned short **g_ai_character_choice_tables[];
extern short g_match_fight_time;
extern char g_ai_script_a_slash[], g_ai_script_a_nage[], g_ai_script_b_nage[],
    g_ai_script_run_temae_yoke[], g_ai_script_run_back_temae_yoke[], g_ai_script_run_oku_yoke[],
    g_ai_script_run_back_oku_yoke[];
extern char g_ai_script_nage_nuke[], g_ai_script_sit_down[], g_ai_script_impact_up[],
    g_ai_script_impact_down[], g_ai_script_inashi_up[], g_ai_script_inashi_down[],
    g_ai_script_run_forward[];
extern unsigned int ai_get_aggression(Entry *ai);
extern int rand_lfsr(void);
extern int syTmrGenGetCount(void);
extern int rand(void);
extern float ring_edge_distance(float x, float z);
extern int mission_has_guardable_immunity(Body *body);
extern int abs(int number);
typedef int Start(Body *body, Entry *ai, void *move);
extern volatile Start ai_start_move_script;
extern int ai_collect_quick_attacks(Entry *ai, void *list, int a);
extern int ai_collect_attacks(Entry *ai, void *list, int start, int heights, int range);

/* Guarding on: whether the attack that comes in would hit in spite of the guard. */
#define SWITCH_GUARD_SKILL 80
#define SURE_SWITCH_SKILL 120
#define NO_ATTACK 0xFFFF
#define FIRST_NO_HEIGHT 0xC000

/* Steering in the air near the edge of the ring. Distances are in thousandths of a unit. */
#define STEER_SKILL 50
#define STEER_DAMAGE_SCALE 2048.0f
#define STEER_ROLL_MARGIN 1024
#define EDGE_SEEN 0x5432
#define EDGE_NEAR 2000
#define EDGE_CLOSING_MARGIN 200

/* Dodging. */
#define ACT_NOW_GUARD_CHANCE 1200
#define HITS_STANDING_OR_CROUCHING 3
#define NO_GUARD_NEEDED 3
#define THROW_ESCAPE_CHANCE 16384
#define DODGE_SKILL 80
#define DODGE_GUARD_CHANCE 5000
#define USES_SHIFT 9
#define DISTANCE_SHARE 8
#define HALF_TURN_12 2048
#define RARE_TIMER_VALUE 23
#define RUN_BACK_ROLL_BIT 8
#define DUCK_SKILL 75
#define DUCK_GUARD_CHANCE 6000

/* Guarding, guard impacts and striking back. */
#define PEAK_LEAD 10000
#define IMPACT_CHANCE_LOW 4500
#define IMPACT_CHANCE_HIGH 20000
#define CROUCHING_OR_LYING 6 /* SC_HITS_CROUCHING and SC_HITS_LYING */
#define STANDING_OR_AIRBORNE 65 /* SC_HITS_STANDING and SC_HITS_AIRBORNE */
#define LAST_MOMENT_FRAMES 3.0f
#define JUMP_GUARDING 0x2040 /* SC_PAD_UP and SC_BTN_GUARD */
#define STRIKE_BACK_FRAMES 12
#define STRIKE_BACK_RANGE 1500
#define FULL_LIST_SKILL 160
#define STRIKE_BACK_HEIGHTS 7555
#define GUARD_LOW 0x1040 /* SC_PAD_DOWN and SC_BTN_GUARD */
#define USES_SCALE 0x300
#define LET_GO_GUARD_CHANCE 1000

/* How long the buttons are held, in frames. */
#define GUARD_AND_SIDES 0xC40 /* SC_BTN_GUARD, SC_PAD_LEFT and SC_PAD_RIGHT */
#define SKILL_TOP 255
#define GUARD_SKILL_SHARE 16
#define GUARD_FRAMES 23
#define GUARD_FRAMES_LEAST 23.0f
#define MOVE_SKILL_SHARE 32
#define MOVE_FRAMES 18
#define MOVE_FRAMES_LEAST 18.0f
#define LYING_FRAMES 30.0f
#define LAUNCHED_FRAMES 15.0f
#define REACTING_FRAMES 6.0f

/* Chooses what the computer player does next: starts a move, or sets how to walk and for how long. */
int ai_think_defense(Body *body, Entry *cpu)
{
    Body *enemy = body->opponent;
    int held = cpu->last_held;
    unsigned int state = cpu->threat_flags;
    int kind = 0;
    unsigned int power = ai_get_aggression(cpu);
    unsigned int bonus = cpu->opponent_move_uses;
    int act;
    power += power >> 1;
    cpu->decision_source = 0;
    if (cpu->taunting && cpu->side)
        return 0;
    /* Keep guarding, or change the guard when it does not fit the attack. */
    if ((cpu->hold_buttons & SC_BTN_GUARD) && cpu->hold_time > 0.0f) {
        int number = enemy->move_header->attack_index;
        int bank = enemy->move_bank;
        int skill = cpu->skill;
        if (skill > SWITCH_GUARD_SKILL) {
            if (number != NO_ATTACK && number < FIRST_NO_HEIGHT) {
                int flags = (unsigned char)enemy->attack_tables[bank][number].flags;
                if (0) /* SHC regalloc barrier */
                    body->buttons_held = kind;
                kind = 0;
                for (;;) {
                    break;
                }
                if (body->crouching) {
                    if (0) /* SHC regalloc barrier */
                        body->buttons_held = bonus;
                    if (!(flags & SC_HITS_GUARD_CROUCHING))
                        kind = 1;
                } else {
                    if (!(flags & SC_HITS_GUARD_STANDING))
                        kind = 1;
                }
                if (kind != 0 &&
                    (skill > SURE_SWITCH_SKILL || rand_lfsr() > cpu->react_threshold)) {
                    if ((rand_lfsr() & SC_ROLL_4096) < cpu->unk_94) {
                        cpu->hold_time = 0.0f;
                        if (!(cpu->hold_time > 0.0f)) {
                            kind = flags;
                            cpu->hold_time = 0.0f;
                            goto choose;
                        }
                    }
                }
            } else {
                if (rand_lfsr() > cpu->react_threshold)
                    cpu->hold_time -= body->motion_rate;
            }
        }
        body->buttons_held = cpu->hold_buttons;
        return 0;
    }
choose:
    /* Thrown into the air: try to steer away from the edge. */
    if (body->reaction && body->airborne) {
        if (cpu->skill > STEER_SKILL && power + (int)(body->incoming_damage * STEER_DAMAGE_SCALE) >
                                            (rand_lfsr() & SC_ROLL_4096) + STEER_ROLL_MARGIN) {
            float *root = body->root_matrix;
            int edge_distance = -(ring_edge_distance(root[12], root[14]) * SC_MILLI);
            int last;
            int move;
            if (cpu->edge_seen != EDGE_SEEN) {
                cpu->edge_seen = EDGE_SEEN;
                last = edge_distance;
                move = 0;
            } else {
                last = cpu->last_edge_distance;
                move = cpu->hold_buttons;
            }
            switch (cpu->opponent_facing) {
            case 0:
            case 4:
                if (edge_distance < EDGE_NEAR) {
                    if (edge_distance - last < EDGE_CLOSING_MARGIN) {
                        if (move & SC_PAD_UP)
                            move = SC_PAD_DOWN_LEFT;
                        else
                            move = SC_PAD_UP_LEFT;
                    }
                } else {
                    if (enemy->opponent_angle < 0.5f)
                        move = SC_PAD_UP;
                    else
                        move = SC_PAD_DOWN;
                    if ((rand_lfsr() & SC_ROLL_8192) < cpu->guard_rate)
                        move |= SC_PAD_RIGHT;
                }
                break;
            case 1:
            case 2:
            case 3:
                if (edge_distance < EDGE_NEAR) {
                    move = SC_PAD_DOWN;
                    if ((rand_lfsr() & SC_ROLL_8192) < cpu->guard_rate)
                        move = SC_PAD_DOWN_LEFT;
                } else {
                    move = SC_PAD_UP;
                    if ((rand_lfsr() & SC_ROLL_8192) < cpu->guard_rate)
                        move = SC_PAD_UP_RIGHT;
                }
                break;
            case 5:
            case 6:
            case 7:
                if (edge_distance < EDGE_NEAR) {
                    move = SC_PAD_UP;
                    if ((rand_lfsr() & SC_ROLL_8192) < cpu->guard_rate)
                        move = SC_PAD_UP_LEFT;
                } else {
                    move = SC_PAD_DOWN;
                    if ((rand_lfsr() & SC_ROLL_8192) < cpu->guard_rate)
                        move = SC_PAD_DOWN_RIGHT;
                }
                break;
            }
            cpu->last_edge_distance = edge_distance;
            if (0) /* SHC regalloc barrier */
                body->buttons_held = kind;
            act = move;
            goto done;
        }
    } else
        cpu->edge_seen = 0;
    if (cpu->mode == 0 && cpu->guard_chance < ACT_NOW_GUARD_CHANCE) {
        cpu->pause_frames = 0;
        return 2;
    }
    if (((state & HITS_STANDING_OR_CROUCHING) == 1 && body->crouching) ||
        (!(state & 1) && body->airborne))
        return NO_GUARD_NEEDED;
    /* Escape from a throw. */
    if ((cpu->threat_flags & SC_HITS_ACTIVE_ONLY) && !mission_has_guardable_immunity(body)) {
        if (rand_lfsr() / 2 > cpu->react_threshold || !(syTmrGenGetCount() & SC_ROLL_512))
            ai_start_move_script(body, cpu, g_ai_script_a_slash);
        else if (rand() > THROW_ESCAPE_CHANCE)
            ai_start_move_script(body, cpu, g_ai_script_a_nage);
        else
            ai_start_move_script(body, cpu, g_ai_script_b_nage);
        return 0;
    }
    /* Sidestep, or duck under a high attack. */
    if ((cpu->mode == 1 && cpu->skill > DODGE_SKILL) ||
        (!cpu->opponent_direction_signed && !(enemy->attack_swing & SC_SWING_HORIZONTAL) &&
         cpu->guard_chance < DODGE_GUARD_CHANCE)) {
        int busy = body->is_running != 0;
        if ((busy || !body->crouching) &&
            (rand_lfsr() & SC_ROLL_4096) <
                cpu->guard_rate + ((bonus + busy) << USES_SHIFT) + cpu->distance / DISTANCE_SHARE) {
            char *move;
            if (enemy->on_right_side)
                ;
            if (cpu->opponent_angle < HALF_TURN_12 ||
                (syTmrGenGetCount() & SC_ROLL_32) == RARE_TIMER_VALUE) {
                if (rand_lfsr() & RUN_BACK_ROLL_BIT)
                    move = g_ai_script_run_temae_yoke;
                else
                    move = g_ai_script_run_back_temae_yoke;
            } else {
                if (rand_lfsr() & RUN_BACK_ROLL_BIT)
                    move = g_ai_script_run_oku_yoke;
                else
                    move = g_ai_script_run_back_oku_yoke;
            }
            ai_start_move_script(body, cpu, move);
            return 0;
        }
    } else if ((cpu->mode == 1 && cpu->skill > DODGE_SKILL) ||
               (cpu->skill > DUCK_SKILL && (enemy->attack_swing & SC_SWING_HORIZONTAL) &&
                cpu->guard_chance < DUCK_GUARD_CHANCE &&
                (cpu->threat_flags & HITS_STANDING_OR_CROUCHING) == 1)) {
        int busy = body->is_running != 0;
        if (body->crouching) {
            act = SC_PAD_DOWN;
            goto done;
        }
        if (busy && (rand_lfsr() & SC_ROLL_4096) < cpu->guard_rate +
                                                       ((bonus + busy) << USES_SHIFT) +
                                                       cpu->distance / DISTANCE_SHARE) {
            if (cpu->threat_flags & SC_HITS_ACTIVE_ONLY)
                ai_start_move_script(body, cpu, g_ai_script_nage_nuke);
            else
                ai_start_move_script(body, cpu, g_ai_script_sit_down);
            return 0;
        }
    }
    /* Guard an attack that comes from the front. */
    if (abs(cpu->opponent_direction_signed) <= 2) {
        int time = cpu->guard_chance;
        int look;
        int guard;
        Hit *hit;
        int fresh;
        if (cpu->peak_guard_chance - time > PEAK_LEAD && kind) {
            time = cpu->peak_guard_chance;
            look = kind;
        } else
            look = cpu->threat_flags;
        hit = enemy->attack;
        fresh = 0;
        if (cpu->limb_reach_checked)
            if (time > IMPACT_CHANCE_LOW && time < IMPACT_CHANCE_HIGH)
                fresh = 1;
        guard = body->reaction;
        if (cpu->guard_chosen) {
            if (cpu->react_threshold >= rand())
                return 2;
            if (!(look & CROUCHING_OR_LYING)) {
                cpu->mode = 1;
                act = SC_PAD_DOWN;
                goto done;
            }
            for (;;) {
                break;
            }
            if ((look & STANDING_OR_AIRBORNE) ||
                !((float)hit->start_frame - enemy->last_frame < LAST_MOMENT_FRAMES))
                return 2;
            if (cpu->react_threshold >= rand() || (rand_lfsr() & SC_ROLL_256) >= cpu->skill)
                return 2;
            cpu->script_input = act = JUMP_GUARDING;
        } else {
            int extra = bonus << USES_SHIFT;
            int low = look & SC_HITS_GUARD_CROUCHING;
            int root;
            int roll;
            if (!body->lying && !body->guard && !guard && fresh &&
                (rand_lfsr() & SC_ROLL_4096) < cpu->impact_rate &&
                cpu->distance < cpu->opponent_reach) {
                char *move;
                roll = rand_lfsr();
                roll += roll / 2 + extra;
                if ((rand_lfsr() & SC_ROLL_4096) > cpu->guard_rate) {
                    move = g_ai_script_impact_up;
                    if (!body->crouching) {
                        if (low && !(look & SC_HITS_GUARD_STANDING))
                            if (roll > cpu->react_threshold)
                                move = g_ai_script_impact_down;
                    } else {
                        move = g_ai_script_impact_down;
                        if (!low && (look & SC_HITS_GUARD_STANDING))
                            if (roll > cpu->react_threshold)
                                move = g_ai_script_impact_up;
                    }
                } else {
                    move = g_ai_script_inashi_up;
                    if (!body->crouching) {
                        if (low && !(look & SC_HITS_GUARD_STANDING))
                            if (roll > cpu->react_threshold)
                                move = g_ai_script_inashi_down;
                    } else {
                        move = g_ai_script_impact_down;
                        if (!low && (look & SC_HITS_GUARD_STANDING))
                            if (roll > cpu->react_threshold)
                                move = g_ai_script_inashi_up;
                    }
                }
                ai_start_move_script(body, cpu, move);
                return 0;
            }
            if (!body->lying && (guard == SC_REACTION_GUARD || guard == 1) &&
                enemy->early_end_frame - (int)enemy->last_frame > STRIKE_BACK_FRAMES) {
                int number = enemy->move_header->attack_index;
                if (number == NO_ATTACK || number >= FIRST_NO_HEIGHT) {
                attack : {
                    unsigned short **list = g_ai_character_choice_tables[cpu->character];
                    unsigned short *first = *list;
                    int range = STRIKE_BACK_RANGE;
                    if (cpu->skill < FULL_LIST_SKILL)
                        roll = ai_collect_quick_attacks(cpu, first, 0);
                    else
                        roll = ai_collect_attacks(cpu, first, cpu->distance, STRIKE_BACK_HEIGHTS,
                                                  range);
                    if (roll > 0) {
                        Choice *choice;
                        roll = rand_lfsr() % roll;
                        choice = g_ai_attack_candidates[roll];
                        ai_start_move_script(body, cpu, choice->move);
                        cpu->last_choice = 0;
                        choice->frame = g_match_fight_time + choice->cooldown;
                        return 0;
                    }
                }
                } else if (cpu->distance > cpu->opponent_reach)
                    goto attack;
            }
            if (!body->crouching || body->lying) {
                act = SC_BTN_GUARD;
                if (low && !(look & SC_HITS_GUARD_STANDING)) {
                    if (!(held & SC_PAD_DOWN)) {
                        roll = rand_lfsr();
                        root = roll;
                        roll += roll / 2 + extra;
                        if (roll > cpu->react_threshold) {
                            root += extra;
                            if (!body->guard || root > cpu->unk_94)
                                act = GUARD_LOW;
                        }
                    } else
                        act = GUARD_LOW;
                }
            } else {
                act = GUARD_LOW;
                if (!low && (look & SC_HITS_GUARD_STANDING)) {
                    if (held & SC_PAD_DOWN) {
                        int more;
                        int stand_roll;
                        int guard_roll;
                        stand_roll = rand_lfsr();
                        guard_roll = stand_roll;
                        more = bonus * USES_SCALE;
                        stand_roll += more + stand_roll;
                        if (stand_roll > cpu->react_threshold) {
                            guard_roll += more;
                            if (!body->guard || guard_roll > cpu->unk_94)
                                act = SC_BTN_GUARD;
                        }
                    } else
                        act = SC_BTN_GUARD;
                }
            }
        }
    } else
        return ai_start_move_script(body, cpu, g_ai_script_run_forward);
/* How long to hold what was chosen. */
done:
    if (cpu->guard_chance < LET_GO_GUARD_CHANCE) {
        cpu->pause_frames = 0;
        cpu->hold_time = 0.0f;
        cpu->hold_buttons = 0;
        return 2;
    }
    cpu->pause_frames = cpu->base_hold_time / 2;
    if ((act & GUARD_AND_SIDES) == SC_BTN_GUARD) {
        cpu->hold_time = (SKILL_TOP - cpu->skill) / GUARD_SKILL_SHARE + GUARD_FRAMES;
        if (cpu->hold_time < GUARD_FRAMES_LEAST)
            cpu->hold_time = GUARD_FRAMES_LEAST;
    } else {
        cpu->hold_time = (SKILL_TOP - cpu->skill) / MOVE_SKILL_SHARE + MOVE_FRAMES;
        if (cpu->hold_time < MOVE_FRAMES_LEAST)
            cpu->hold_time = MOVE_FRAMES_LEAST;
    }
    if (body->lying)
        cpu->hold_time += LYING_FRAMES;
    else if (body->reaction == SC_REACTION_LAUNCHED)
        cpu->hold_time += LAUNCHED_FRAMES;
    else if (body->reaction)
        cpu->hold_time += REACTING_FRAMES;
    cpu->hold_buttons = act;
    body->buttons_held = act;
    return 0;
}
