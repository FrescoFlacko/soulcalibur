/* @unit 8c09abe0-8c09c620 -round=zero -speed */
#include "game/stage_task.h"
typedef struct {
    unsigned short *move;
    unsigned short level, cooldown, frame, stance;
} Choice;
typedef struct { int v[4]; } Odds;
typedef struct {
    unsigned short player;
    char unk_02[2];
    unsigned short personality;
    char unk_06[8];
    unsigned short mode;          /* 0x0E */
    char unk_10[0x2E - 0x10];
    short last_choice;
    char unk_30[0x3C - 0x30];
    short life, opponent_life;
    char unk_40[2];
    short character;                /* 0x42 */
    unsigned short state;           /* 0x44 */
    char unk_46[0x4E - 0x46];
    unsigned short opponent_direction;
    short opponent_direction_signed, opponent_facing, opponent_facing_signed;
    char unk_56[0x5E - 0x56];
    short distance_speed;
    unsigned short range_margin, guard_chance_low, guard_chance_high, level, react_threshold, guard_threshold;
    short unk_6C;
    unsigned short guard_rate;
    char unk_70[4];
    unsigned short reach, opponent_reach, guard_chance, peak_guard_chance, opponent_move_uses, unk_7E;
    short distance;
    union { unsigned short pairs[4]; char hits[8]; } edge_probe;
    char unk_8A[0xA4 - 0x8A];
    short taunting, decision_source;
    char unk_A8[0xB0 - 0xA8];
    unsigned short *last;           /* 0xB0 */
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
typedef struct { char unk_00[52]; float y; } Weapon;
typedef struct { char unk_00[16]; unsigned short attack_index; } Move;
typedef struct Body Body;
struct Body {
    char unk_0000[0x5C30];
    int stance;                     /* 0x5C30 */
    char unk_5C34[0x5CC4 - 0x5C34];
    int character;
    char unk_5CC8[0x5D38 - 0x5CC8];
    Body *opponent;                 /* 0x5D38 */
    char unk_5D3C[0x5DB8 - 0x5D3C];
    Weapon *body_matrix;
    char unk_5DBC[0x7888 - 0x5DBC];
    int buttons;                    /* 0x7888 */
    char unk_788C[0x78B8 - 0x788C];
    int input_locked;
    char unk_78BC[0x7AA0 - 0x78BC];
    int early_end_frame;
    char unk_7AA4[0x7AC4 - 0x7AA4];
    float next_frame;
    char unk_7AC8[0x7BD0 - 0x7AC8];
    Move *move_head;
    char unk_7BD4[0x7C3C - 0x7BD4];
    int move;
    char unk_7C40[0x7C54 - 0x7C40];
    int busy;
    int reaction;
    char unk_7C5C[0x7C64 - 0x7C5C];
    int crouching, down, airborne;
    char unk_7C70[0x7C7C - 0x7C70];
    int throw_role;
    char unk_7C80[0x7C90 - 0x7C80];
    int attack_phase;
    char unk_7C94[0x7DD4 - 0x7C94];
    float taken_damage;
    char unk_7DD8[0x7DEC - 0x7DD8];
    int attack_kind;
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
extern unsigned short g_ai_script_re_majin[], g_ai_script_a_nuke[], g_ai_script_b_nuke[], g_ai_script_back_back_run[], g_ai_script_run_forward[], g_ai_script_maai_forward[],
    g_ai_script_kamae_kai[], g_ai_script_oki_guard[], g_ai_script_temae_koro_oki[], g_ai_script_oku_koro_oki[], g_ai_script_temae_back_koro_oki[], g_ai_script_oku_back_koro_oki[], g_ai_script_run_guard_forward[], g_ai_script_escape_back_run[];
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
extern int ai_collect_attacks_by_odds(Attack *ai, Choice *choice, unsigned int start, int heights, int range, int skill, int rate);
extern int ai_collect_attacks(Attack *ai, Choice *choice, unsigned int start, int heights, int range);

/* Collect the attack choices that are quick enough; returns how many. */
int ai_collect_quick_attacks(Attack *ai, Choice *choice, int start)
{
    Choice **out = g_ai_attack_candidates;

    Body *body = &g_fighters[ai->player];
    int level = ai->level;
    int count = 0;
    unsigned short *last = ai->last;
    int hit = ai->edge_probe.pairs[0] | ai->edge_probe.pairs[1] | ai->edge_probe.pairs[2];
    int limit;
    unsigned short *code;
    unsigned int reach;
    limit = g_match_fight_time - start;

    code = choice->move;

    reach = ai->distance;

    for (; code != 0 && count < 128; choice++, code = choice->move) {

        unsigned short stance = choice->stance;
        if (!stance || stance == body->stance) {

if (0) if (0) choice++; /* SHC regalloc barrier */
if (0) if (0) choice++;
if (0) if (0) choice++;
            if (code != last && choice->level <= level && choice->frame <= limit) {

                int type;
                unsigned int frame;
                code += 7;

                type = *code;

if (0) if (0) type = code[0]; /* SHC regalloc barrier */
                code += 2;

                if (*code == 0xC008)
                    frame = code[2];
                else
                    frame = 10000;

if (0) if (0) frame++; /* SHC regalloc barrier */
for (;;) { break; }
                if (frame <= reach) {

                    if ((type == 5 || type == 1) && hit)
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

/* Decides what the computer player does next: which attack to start, or how to wait. */
int ai_think_attack(Body *body, Attack *ai)
{
    Body *enemy = body->opponent;
    int state = 0;
    int level = ai->level;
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
    int n;
    int t;
    int tries;
    int mode;
    Choice **list;
    Choice *choice;
    Choice *move;
    chance = ai_get_aggression(ai);
    rate = ai->guard_rate;
    result = taunt = state;

    special = mission_has_charge_bonus(body) && ai->guard_chance < 400 && ai->distance > ai->reach - 200 && !body->busy;

    if (ai->mode == 2)
        chance = 4096, rate = 4096;
    else if (ai->guard_chance > 30000 && ai->threat_phase) {
        ai->decision_cooldown = 0;
        return 2;
    }
    ai->last_choice = 22;
    ai->decision_source = 2;
    if (g_system_demo_kind && (ai->taunting || g_system_mode_time > 690))
        taunt = ai->taunting = 1;
    if (ai->victory_delay <= 0 && (!body->input_locked || (g_match_scene == 22 && g_match_fight_time > 3))) {
        state = 16;
        goto done;
    }
    if (body->attack_phase && body->early_end_frame - (int)body->next_frame > 9) {
        state = 16;
        goto done;
    }
    seed = rand_lfsr() ^ (rand() >> 2);
    dist = (int)(g_fighter_distance * 1000.0f) + ai->distance_speed * 4;
    if (dist < 0)
        dist = 10;
    ai->distance = dist;

    if (body->move == 439) if ((seed & 511) + 33 < level) {

        ai_start_move_script(body, ai, g_ai_script_re_majin);
        return 0;
    }
    if (!mission_has_guardable_immunity(body) && body->throw_role == -1 && (rand_lfsr() & 255) + 60 < level) {
        unsigned short *move;
        if (level > 400 || (seed >> 5 & 511) + 80 < level) {
            if (enemy->buttons & 512)
                goto first;
            else if (enemy->buttons & 256) {
                move = g_ai_script_b_nuke;
                goto go;
            }
        }
        if (rand_lfsr() < 19000)
first:
            move = g_ai_script_a_nuke;
        else
            move = g_ai_script_b_nuke;
go:
        ai_start_move_script(body, ai, move);
        return 0;
    }
    busy = enemy->crouching;
    if (busy) {
        if (ai->last_choice != 1 && ((rand_lfsr() & 511) > level || rand_lfsr() < ai->react_threshold))
            busy = 0;
    } else {
        if (ai->last_choice == 1 && ((rand_lfsr() & 511) > level || rand_lfsr() < ai->react_threshold))
            busy = 1;
    }
    heights = 1 << ai->opponent_direction;
    if (!enemy->airborne)
        heights |= g_ai_attack_height_masks[(busy != 0) * 2 + (enemy->down != 0)];
    else {
        int height = enemy->body_matrix->y * 1000.0f;
        if (height < 700)
            heights |= 0x700;
        else if (height > 900)
            heights |= 0x1300;
        else
            heights |= 0x300;
    }
    list = g_ai_character_choice_tables[ai->character];
    {
        int code = enemy->move_head->attack_index;
        if (code != 0xFFFF && ai->guard_chance < ai->peak_guard_chance) {
            int far = code == 0xFFFF || code >= 0xC000;
            if ((rand_lfsr() & 8191) - (int)(enemy->taken_damage * 32768.0f) - far * 1024 < rate) {
                if (!(enemy->attack_kind & 3)) {
                    ai->last_choice = 13;
                    ai_react_to_opponent(body, ai, 1);
                    return 0;
                }
for (;;) { break; }
                choice = list[9];
                rate += rate;
                state = 9;
if (0) ; /* SHC regalloc barrier */
                goto ready;
            }
        }
    }
    range = ai->range_margin;
    if (body->down)
        state = 2;
    else if (enemy->down)
        state = 7;
    else if (!body->crouching && ai->opponent_direction >= 3 && ai->opponent_direction <= 5)
        state = 4;
    else if (body->busy && dist > ai->reach - 800)
        state = 3;
    else if (body->crouching)
        state = 1;
    choice = list[state];
    if (state == 0) {
        int kind = enemy->reaction;
        t = ai->life - 16 > ai->opponent_life && ai->opponent_life > 16;
        if (kind == 4 || kind == 3 || t) {
            if (dist < ai->reach + 1200 && abs(dist - ai->opponent_reach) > range / 2) {
                if (!t || (rand_lfsr() & 4095) >= 512 - chance / 128) {
for (;;) { break; }
                    choice = list[5];
                    rate += rate >> 1;
                } else
                    goto wait;
            } else if (dist >= ai->reach)
                goto skip;
            else {
                unsigned int reach = ai->reach;
                int part;
                reach -= reach >> 2;
                part = rate >> 2;
                if (dist < reach)
                    rate -= part;
                else if (abs(ai->opponent_direction_signed) <= 1)
                    rate += part;
                if ((rand_lfsr() & 4095) + 555 < rate) {
                    rate += rate >> 2;
                    state = 9;
                } else {
wait:
                    ai_start_move_script(body, ai, g_ai_script_back_back_run);
                    state = 14;
                    goto done;
                }
            }
        } else if (ai->mode == 1) {
            result = 2;
            goto done;
        }
    }
skip:

    if (!body->down && !enemy->down && !body->airborne && enemy->reaction) {
        int v = body->reaction;
        if ((v > 0 && v <= 5) || (dist < 1500 && rand_lfsr() / 2 > ai->react_threshold)) {
            if (enemy->early_end_frame - (int)enemy->next_frame > 20)
                state = 9;
            else if (v) {
                state = 12;
                result = 2;
                goto done;
            }
        }
    }
ready:
    tries = 0;
    {
        int extra = g_match_fight_time >> 4;
        if (extra > 1024)
            extra = 1024;
        if (dist < ai->reach)
            rate += (rate >> 3) + extra;
    }
    if ((state == 1 || state == 4 || state == 7) && dist < ai->reach)
        chance += chance >> 1;
    n = rand_lfsr();
    if (state == 0 && dist < ai->reach + 500 && ((n & 127) > level + 63 || (n >> 5 & 255) >= 252)) {
        unsigned int pick = rand_lfsr();
        if ((pick & 255) < 95)
            pick = 7;
        else if ((pick >> 6 & 255) < 50)
            pick = 6;
        else
            pick = 8;
        choice = list[pick];
        state = 10;
    }
    i = 0;
    switch (state) {
    case 0:
start:
        mode = 0;
        if ((dist > ai->opponent_reach && dist > ai->reach + 500)
            || (ai->distance_speed > 8 && enemy->busy && dist > ai->reach - 500)) {
            if ((rand_lfsr() & 4095) - level - ai->opening_count / 32 < chance) {
                if (dist > ai->reach + 900) {
                    if (dist > ai->opponent_reach + 2500)
                        ai_start_move_script(body, ai, g_ai_script_run_forward);
                    else
                        ai_start_move_script(body, ai, g_ai_script_maai_forward);
                    state = 17;
                } else {
                    ai->last_choice = 13;
                    ai_react_to_opponent(body, ai, 1);
                    return 0;
                }
                result = 0;
                break;
            }
        }
        n = rand_lfsr() & 4095;
        if (n > 3500 - ai->guard_rate / 2) {
            int part = level * 4;
            if (ai->guard_chance < 2000 - part && dist > part + 1000) {
                int a, b;
                if (dist < ai->reach + 400) {
                    if (rand_lfsr() < 10000)
                        goto find;
                    range += ai->reach / 8;
                }
                a = rand_lfsr();
                b = rand_lfsr();
                if (a - 5000 < ai->guard_threshold || (b & 1023) < level) {
                    choice = list[6];
                    mode = 6;
                } else if (taunt || b - 5000 < ai->react_threshold) {
                    choice = list[5];
                    mode = 5;
                }
            }
find:
            range -= 300;
            do {
                n = ai_collect_attacks_by_odds(ai, choice, dist, heights, !i ? range : -range, level, rate);
                i++;
                if (!mode)
                    range += 500;
                else
                    range += 300;
            } while (!n && i <= 3);
            if (n) {
                int j = 0;
                int pick;
                unsigned short *code;
                do {
                    pick = seed % n;
                    move = g_ai_attack_candidates[pick];
                    code = move->move;
                    code += 7;
                } while (j++ < 3 && *code >= 4 && (rand_lfsr() & 4095) > rate);
                if (special && rand_lfsr_unit() < 1.0f)
                    move = &g_ai_choice_mission_tame;
                ai_start_move_script(body, ai, move->move);
                move->frame = g_match_fight_time + move->cooldown;
            } else if (++tries == 0 && dist < 4500 && (rand_lfsr() & 12)) {
                mode = 6;
                choice = list[6];
                range = 5000;

                goto find;
            } else {
for (;;) { break; }
                if (dist > ai->reach || rand_lfsr() < 2048) {
                ai->last_choice = 13;
                ai_react_to_opponent(body, ai, 1);
                return 0;
            } else {
                result = 1;
                mode = 11;
            }
            }
        } else if (special && rand_lfsr_unit() < 1.0f) {
            choice = &g_ai_choice_mission_tame;
            ai_start_move_script(body, ai, choice->move);
        } else {
            ai->last_choice = 13;
            ai_react_to_opponent(body, ai, 1);
            return 0;
        }
        state = mode;
        break;
    case 1:
        if (rand_lfsr() > ai->react_threshold / 2) {
            range -= 500;
            do {
                n = ai_collect_attacks_by_odds(ai, choice, dist, heights, !i ? range : -range, level, rate);
                range += 500;
                i++;
            } while (!n && i <= 3);
            if (n) {
                move = g_ai_attack_candidates[seed % n];
                ai_start_move_script(body, ai, move->move);
                move->frame = g_match_fight_time + move->cooldown;
            } else if (dist < ai->reach && rand_lfsr() < 10000) {
                state = 11;
                result = 1;
            } else
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
        } else {
            body->buttons |= 0x1000;
            state = 21;
        }
        break;
    case 2: {
        int luck = (rand_lfsr() & 4095) - ai->opponent_move_uses * 64;
        int odds[4];
        int kind;
        int luck2;
        *(Odds *)odds = g_ai_wakeup_roll_odds_by_level;

        kind = body->move + 4096;

        if (kind != 4096 && kind != 4097)
            break;
        {
            unsigned short *action;

            if (dist > ai->opponent_reach + 1000) {
                action = g_ai_script_oki_guard;
                goto go2;
            }
            if ((!ai->opponent_facing && rand_lfsr() >> 2 < odds[ai->personality])
                || ((!(enemy->attack_kind & 3) || !(ai->state & 6)) && luck < chance)) {
                if (ai->edge_probe.hits[1] || ai->edge_probe.hits[2]) {
                    if (ai->edge_probe.hits[4] || ai->edge_probe.hits[5]) {
                        if (rand_lfsr() < 20000)
                            action = g_ai_script_temae_back_koro_oki;
                        else
                            action = g_ai_script_oku_back_koro_oki;
                    } else
                        action = g_ai_script_temae_koro_oki;
                } else if (ai->edge_probe.hits[4] || ai->edge_probe.hits[5])
                    action = g_ai_script_oku_koro_oki;
                else if (rand_lfsr() < 20000)
                    action = g_ai_script_oku_back_koro_oki;
                else
                    action = g_ai_script_temae_back_koro_oki;
go2:
                ai_start_move_script(body, ai, action);
                result = 0;
goto done;
break;
            } else if (ai->guard_chance > (ai->guard_chance_low + ai->guard_chance_high) / 2) {
                state = 12;
                result = 2;
            } else {
                range -= 500;
                do {
                    n = ai_collect_attacks_by_odds(ai, choice, dist, heights, !i ? range : -range, level, rate);
                    range += 800;
                    i++;
                } while (!n && i <= 2);
                if (n) {
                    move = g_ai_attack_candidates[seed % n];
                    ai_start_move_script(body, ai, move->move);
                    move->frame = g_match_fight_time + move->cooldown;
                } else if (dist < ai->reach) {
                    state = 11;
                    result = 1;
                } else {
                    if (dist > ai->reach + 1000)
                        ai_start_move_script(body, ai, g_ai_script_maai_forward);
                    else {
                        ai->hold_buttons = ai->script_input = 1024;
                        ai->hold_time = 3.0f;
                    }
                    state = 18;
                }
            }
        }
out:
        break;
    }
    case 3: {
        int k = 4 - abs(ai->opponent_facing_signed);
        if ((rand_lfsr() & 127) < k * 4) {
            choice = list[0];
            goto start;
        }
        do {
            n = ai_collect_quick_attacks(ai, choice, range >> 8);
            range += 500;
            i++;
        } while (!n && i <= 2);
        if (n) {
            n = seed % n;
            move = g_ai_attack_candidates[n];
            if (special && rand_lfsr_unit() < 1.0f)
                move = &g_ai_choice_mission_tame;
            ai_start_move_script(body, ai, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        } else if (dist < ai->reach) {
            choice = list[0];
            goto start;
        } else {
            ai->last_choice = 13;
            ai_react_to_opponent(body, ai, 0);
            return 0;
        }
        break;
    }
    case 4:
        do {
            n = ai_collect_attacks_by_odds(ai, choice, dist, heights, !i ? range : -range, level, rate);
            range += 1500;
            i++;
        } while (!n && i <= 3);
        if (n) {
            move = g_ai_attack_candidates[seed % n];
            ai_start_move_script(body, ai, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        } else if (dist > 3000 && (rand_lfsr() & 2047) < ai->level) {
            ai_start_move_script(body, ai, g_ai_script_run_guard_forward);
            state = 19;
        } else {
            state = 11;
            result = 1;
        }
        break;
    case 7:
        if (enemy->character == 13 && ai->level + ai->opponent_move_uses * 8 > (rand() & 255)
            && ai->distance < (rand() & 255) + 1800) {
            ai_start_move_script(body, ai, g_ai_script_escape_back_run);
            break;
        }
        do {
            n = ai_collect_attacks_by_odds(ai, choice, dist, heights, !i ? range : -range, level, rate);
            range += 250;
            i++;
        } while (!n && i <= 3);
        if (n) {
            move = g_ai_attack_candidates[seed % n];
            ai_start_move_script(body, ai, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        } else if (abs(ai->opponent_direction_signed) <= 1 && !ai->edge_probe.hits[0] && dist > 3500) {
            ai_start_move_script(body, ai, g_ai_script_maai_forward);
            state = 17;
        } else if (dist > 2000 || ai->edge_probe.hits[0] || ai->edge_probe.hits[1] || ai->edge_probe.hits[7] || (rand_lfsr() & 4095) > rate) {
            ai->last_choice = 13;
            ai_react_to_opponent(body, ai, 1);
            return 0;
        } else {
            state = 11;
            result = 1;
        }
        break;
    case 9:
        if ((rand_lfsr() & 4095) > 4096 - (chance + rate) / 8) {
            choice = list[0];
            range -= range >> 2;
            do {
                n = ai_collect_attacks(ai, choice, dist, heights, !i ? range : -range);
                range += 250;
                i++;
            } while (!n && i <= 3);
            if (n) {
                move = g_ai_attack_candidates[seed % n];
                ai_start_move_script(body, ai, move->move);
                move->frame = g_match_fight_time + move->cooldown;
            } else if (++tries == 0 && dist < 4500 && (rand_lfsr() & 12)) {
                choice = list[0];
                range = 3000;

                goto find;
            } else {
for (;;) { break; }
                if (dist > ai->reach || rand_lfsr() < 2000) {
                    ai_start_move_script(body, ai, g_ai_script_escape_back_run);
                    state = 20;
                } else {
                    state = 11;
                    result = 1;
                }
            }
        }
        break;
    case 10:
        range = 0;
        do {
            n = ai_collect_quick_attacks(ai, choice, range);
            range += 12;
            i++;
        } while (!n && i <= 3);
        if (n) {
            n = seed % n;
            move = g_ai_attack_candidates[n];
            if (special && rand_lfsr_unit() < 1.0f)
                move = &g_ai_choice_mission_tame;
            ai_start_move_script(body, ai, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        }
        break;
    default:
        debug_log_stub(g_ai_think_state_error_msg, state);
        break;
    }
done0:
done:
    ai->last_choice = state;
    return result;
}

/* The same choice when the other fighter leaves an opening. */
int ai_think_punish(Body *body, Attack *ai)
{
    Body *enemy = body->opponent;
    int level = ai->level;
    int state = 3;
    int rate, dist;
    ai_get_aggression(ai);
    rate = ai->guard_rate;
    rate += rate;
    if (ai->mode == 2)
        rate = 4096;
    ai->last_choice = 22;
    ai->decision_source = 2;
    if ((!body->input_locked && ai->victory_delay <= 0) || (g_match_scene == 22 && g_match_fight_time > 3))
        state = 16;
    else {
        unsigned int seed = rand_lfsr() ^ (rand() >> 2);
        int dist = (int)(g_fighter_distance * 1000.0f) + (ai->reach - 2300) * 18 / 16 + 1100;
        int heights;
        int skew;
        int range;
        int n;
        Choice **list;
        Choice *choice;
        switch (ai->character) {
        case 5:
            dist -= 300;
            break;
        case 9:
            dist += 600;
            break;
        case 13:
            dist += 765;
            break;
        }
        if (dist < 0)
            dist = 10;
        heights = 1 << ai->opponent_direction;
        if (!enemy->airborne)
            heights |= g_ai_attack_height_masks[(enemy->crouching != 0) * 2 + (enemy->down != 0)];
        else {
            int height = enemy->body_matrix->y * 1000.0f;
            if (height < 700)
                heights |= 0x700;
            else if (height > 900)
                heights |= 0x1300;
            else
                heights |= 0x300;
        }
        list = g_ai_character_choice_tables[ai->character];
        choice = list[3];
        range = skew;
        if ((ai->state & 128) && (rand_lfsr() & 255) < level) {
            n = rate * 2;
            rate = rate + (rate >> 1);
            range += 1234;
        }
        if (range < 777)
            range = 777;
        n = ai_collect_attacks_by_odds(ai, choice, dist, heights, range, level, rate);
        if (n) {
            Choice *move = g_ai_attack_candidates[seed % n];
            ai_set_move_script(body, ai, move->move);
            move->frame = g_match_fight_time + move->cooldown;
        }
    }
    ai->last_choice = state;
    return 0;
}
