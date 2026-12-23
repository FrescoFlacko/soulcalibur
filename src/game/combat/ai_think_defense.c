/* @unit 8c098a40-8c0997e0 -round=zero -speed */
#include "game/stage_task.h"
typedef struct { unsigned short *move; unsigned short level; short cooldown; short frame; unsigned short stance; } Choice;
typedef struct {
    short side, level, unk_04;
    unsigned short base_hold_time;
    unsigned short unk_08, unk_0A, unk_0C;
    unsigned short mode;          /* 0x0E */
    char unk_10[0x2A - 0x10];
    short edge_seen, last_edge_distance, last_choice;
    char unk_30[0x42 - 0x30];
    short character;                /* 0x42 */
    unsigned short threat_flags;
    short guard_chosen, unk_48, opponent_angle;
    char unk_4C[0x50 - 0x4C];
    short opponent_direction_signed;
    unsigned short opponent_facing;
    char unk_54[0x66 - 0x54];
    unsigned short skill, react_threshold, unk_6A;
    short pause_frames;
    unsigned short guard_rate, unk_70, impact_rate, unk_74, opponent_reach, guard_chance, peak_guard_chance, opponent_move_uses, unk_7E;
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
typedef struct { char unk_00[16]; unsigned short attack_index; } Anim;
typedef struct { char unk_00[30]; short flags; char unk_20[4]; } Frame;
typedef struct { char unk_00[6]; signed char start_frame; } Hit;
typedef struct Body Body;
struct Body {
    char unk_0000[0x5CE4];
    int on_right;
    char unk_5CE8[0x5D38 - 0x5CE8];
    Body *opponent;                 /* 0x5D38 */
    char unk_5D3C[0x5DB0 - 0x5D3C];
    float *position;
    char unk_5DB4[0x7888 - 0x5DB4];
    int buttons_held;
    char unk_788C[0x7918 - 0x788C];
    float opponent_angle;
    char unk_791C[0x7AA0 - 0x791C];
    int early_end_frame;
    char unk_7AA4[0x7AC4 - 0x7AA4];
    float next_frame;
    char unk_7AC8[0x7B8C - 0x7AC8];
    Frame *attack_tables[17];
    Anim *move_head;
    char unk_7BD4[0x7C04 - 0x7BD4];
    Hit *attack;
    char unk_7C08[0x7C40 - 0x7C08];
    int move_bank;
    char unk_7C44[0x7C54 - 0x7C44];
    int busy;
    int reaction;
    char unk_7C5C[0x7C64 - 0x7C5C];
    int crouching;
    int down;
    int airborne;
    char unk_7C70[0x7C80 - 0x7C70];
    int guarding;
    char unk_7C84[0x7DD4 - 0x7C84];
    float taken_damage;
    char unk_7DD8[0x7DEC - 0x7DD8];
    int attack_kind;
    char unk_7DF0[0x86B8 - 0x7DF0];
    float time_scale;
    char unk_86BC[0x86DC - 0x86BC];
};
extern Choice *g_ai_attack_candidates[];
extern unsigned short **g_ai_character_choice_tables[];
extern short g_match_fight_time;
extern char g_ai_script_a_slash[], g_ai_script_a_nage[], g_ai_script_b_nage[], g_ai_script_run_temae_yoke[], g_ai_script_run_back_temae_yoke[], g_ai_script_run_oku_yoke[], g_ai_script_run_back_oku_yoke[];
extern char g_ai_script_nage_nuke[], g_ai_script_sit_down[], g_ai_script_impact_up[], g_ai_script_impact_down[], g_ai_script_inashi_up[], g_ai_script_inashi_down[], g_ai_script_run_forward[];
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

/* Chooses what the computer player does next: starts a move, or sets how to walk and for how long. */
int ai_think_defense(Body *body, Entry *ai)
{
    Body *enemy = body->opponent;
    int held = ai->last_held;
    unsigned int state = ai->threat_flags;
    int kind = 0;
    unsigned int power = ai_get_aggression(ai);
    unsigned int bonus = ai->opponent_move_uses;
    int act;
    power += power >> 1;
    ai->decision_source = 0;
    if (ai->taunting && ai->side)
        return 0;
    if ((ai->hold_buttons & 64) && ai->hold_time > 0.0f) {
        int number = enemy->move_head->attack_index;
        int bank = enemy->move_bank;
        int skill = ai->skill;
        if (skill > 80) {
            if (number != 0xFFFF && number < 0xC000) {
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
                    if (!(flags & 16))
                        kind = 1;
                } else {
                    if (!(flags & 8))
                        kind = 1;
                }
                if (kind != 0 && (skill > 120 || rand_lfsr() > ai->react_threshold)) {
                    if ((rand_lfsr() & 4095) < ai->unk_94) {
                        ai->hold_time = 0.0f;
                        if (!(ai->hold_time > 0.0f)) {
                            kind = flags;
                            ai->hold_time = 0.0f;
                            goto choose;
                        }
                    }
                }
            } else {
                if (rand_lfsr() > ai->react_threshold)
                    ai->hold_time -= body->time_scale;
            }
        }
        body->buttons_held = ai->hold_buttons;
        return 0;
    }
choose:
    if (body->reaction && body->airborne) {
        if (ai->skill > 50 && power + (int)(body->taken_damage * 2048.0f) > (rand_lfsr() & 4095) + 1024) {
            float *m = body->position;
            int d = -(ring_edge_distance(m[12], m[14]) * 1000.0f);
            int last;
            int move;
            if (ai->edge_seen != 0x5432) {
                ai->edge_seen = 0x5432;
                last = d;
                move = 0;
            } else {
                last = ai->last_edge_distance;
                move = ai->hold_buttons;
            }
            switch (ai->opponent_facing) {
            case 0:
            case 4:
                if (d < 2000) {
                    if (d - last < 200) {
                        if (move & 0x2000)
                            move = 0x1800;
                        else
                            move = 0x2800;
                    }
                } else {
                    if (enemy->opponent_angle < 0.5f)
                        move = 0x2000;
                    else
                        move = 0x1000;
                    if ((rand_lfsr() & 8191) < ai->guard_rate)
                        move |= 0x400;
                }
                break;
            case 1:
            case 2:
            case 3:
                if (d < 2000) {
                    move = 0x1000;
                    if ((rand_lfsr() & 8191) < ai->guard_rate)
                        move = 0x1800;
                } else {
                    move = 0x2000;
                    if ((rand_lfsr() & 8191) < ai->guard_rate)
                        move = 0x2400;
                }
                break;
            case 5:
            case 6:
            case 7:
                if (d < 2000) {
                    move = 0x2000;
                    if ((rand_lfsr() & 8191) < ai->guard_rate)
                        move = 0x2800;
                } else {
                    move = 0x1000;
                    if ((rand_lfsr() & 8191) < ai->guard_rate)
                        move = 0x1400;
                }
                break;
            }
            ai->last_edge_distance = d;
            if (0) /* SHC regalloc barrier */
                body->buttons_held = kind;
            act = move;
            goto done;
        }
    } else
        ai->edge_seen = 0;
    if (ai->mode == 0 && ai->guard_chance < 1200) {
        ai->pause_frames = 0;
        return 2;
    }
    if (((state & 3) == 1 && body->crouching) || (!(state & 1) && body->airborne))
        return 3;
    if ((ai->threat_flags & 128) && !mission_has_guardable_immunity(body)) {
        if (rand_lfsr() / 2 > ai->react_threshold || !(syTmrGenGetCount() & 511))
            ai_start_move_script(body, ai, g_ai_script_a_slash);
        else if (rand() > 16384)
            ai_start_move_script(body, ai, g_ai_script_a_nage);
        else
            ai_start_move_script(body, ai, g_ai_script_b_nage);
        return 0;
    }
    if ((ai->mode == 1 && ai->skill > 80) || (!ai->opponent_direction_signed && !(enemy->attack_kind & 3) && ai->guard_chance < 5000)) {
        int busy = body->busy != 0;
        if ((busy || !body->crouching) && (rand_lfsr() & 4095) < ai->guard_rate + ((bonus + busy) << 9) + ai->distance / 8) {
            char *move;
            if (enemy->on_right)
                ;
            if (ai->opponent_angle < 2048 || (syTmrGenGetCount() & 31) == 23) {
                if (rand_lfsr() & 8)
                    move = g_ai_script_run_temae_yoke;
                else
                    move = g_ai_script_run_back_temae_yoke;
            } else {
                if (rand_lfsr() & 8)
                    move = g_ai_script_run_oku_yoke;
                else
                    move = g_ai_script_run_back_oku_yoke;
            }
            ai_start_move_script(body, ai, move);
            return 0;
        }
    } else if ((ai->mode == 1 && ai->skill > 80) || (ai->skill > 75 && (enemy->attack_kind & 3)
        && ai->guard_chance < 6000 && (ai->threat_flags & 3) == 1)) {
        int busy = body->busy != 0;
        if (body->crouching) {
            act = 0x1000;
            goto done;
        }
        if (busy && (rand_lfsr() & 4095) < ai->guard_rate + ((bonus + busy) << 9) + ai->distance / 8) {
            if (ai->threat_flags & 128)
                ai_start_move_script(body, ai, g_ai_script_nage_nuke);
            else
                ai_start_move_script(body, ai, g_ai_script_sit_down);
            return 0;
        }
    }
    if (abs(ai->opponent_direction_signed) <= 2) {
        int time = ai->guard_chance;
        int look;
        int guard;
        Hit *hit;
        int fresh;
        if (ai->peak_guard_chance - time > 10000 && kind) {
            time = ai->peak_guard_chance;
            look = kind;
        } else
            look = ai->threat_flags;
        hit = enemy->attack;
        fresh = 0;
        if (ai->limb_reach_checked)
            if (time > 4500 && time < 20000)
                fresh = 1;
        guard = body->reaction;
        if (ai->guard_chosen) {
            if (ai->react_threshold >= rand())
                return 2;
            if (!(look & 6)) {
                ai->mode = 1;
                act = 0x1000;
                goto done;
            }
            for (;;) {
                break;
            }
            if ((look & 65) || !((float)hit->start_frame - enemy->next_frame < 3.0f))
                return 2;
            if (ai->react_threshold >= rand() || (rand_lfsr() & 255) >= ai->skill)
                return 2;
            ai->script_input = act = 0x2040;
        } else {
            int extra = bonus << 9;
            int low = look & 16;
            int m;
            int n;
            if (!body->down && !body->guarding && !guard && fresh
                && (rand_lfsr() & 4095) < ai->impact_rate && ai->distance < ai->opponent_reach) {
                char *move;
                n = rand_lfsr();
                n += n / 2 + extra;
                if ((rand_lfsr() & 4095) > ai->guard_rate) {
                    move = g_ai_script_impact_up;
                    if (!body->crouching) {
                        if (low && !(look & 8))
                            if (n > ai->react_threshold)
                                move = g_ai_script_impact_down;
                    } else {
                        move = g_ai_script_impact_down;
                        if (!low && (look & 8))
                            if (n > ai->react_threshold)
                                move = g_ai_script_impact_up;
                    }
                } else {
                    move = g_ai_script_inashi_up;
                    if (!body->crouching) {
                        if (low && !(look & 8))
                            if (n > ai->react_threshold)
                                move = g_ai_script_inashi_down;
                    } else {
                        move = g_ai_script_impact_down;
                        if (!low && (look & 8))
                            if (n > ai->react_threshold)
                                move = g_ai_script_inashi_up;
                    }
                }
                ai_start_move_script(body, ai, move);
                return 0;
            }
            if (!body->down && (guard == 2 || guard == 1) && enemy->early_end_frame - (int)enemy->next_frame > 12) {
                int number = enemy->move_head->attack_index;
                if (number == 0xFFFF || number >= 0xC000) {
                attack:
                    {
                        unsigned short **list = g_ai_character_choice_tables[ai->character];
                        unsigned short *first = *list;
                        int range = 1500;
                        if (ai->skill < 160)
                            n = ai_collect_quick_attacks(ai, first, 0);
                        else
                            n = ai_collect_attacks(ai, first, ai->distance, 7555, range);
                        if (n > 0) {
                            Choice *choice;
                            n = rand_lfsr() % n;
                            choice = g_ai_attack_candidates[n];
                            ai_start_move_script(body, ai, choice->move);
                            ai->last_choice = 0;
                            choice->frame = g_match_fight_time + choice->cooldown;
                            return 0;
                        }
                    }
                } else if (ai->distance > ai->opponent_reach)
                    goto attack;
            }
            if (!body->crouching || body->down) {
                act = 64;
                if (low && !(look & 8)) {
                    if (!(held & 0x1000)) {
                        n = rand_lfsr();
                        m = n;
                        n += n / 2 + extra;
                        if (n > ai->react_threshold) {
                            m += extra;
                            if (!body->guarding || m > ai->unk_94)
                                act = 0x1040;
                        }
                    } else
                        act = 0x1040;
                }
            } else {
                act = 0x1040;
                if (!low && (look & 8)) {
                    if (held & 0x1000) {
                        int more;
                        int a;
                        int b;
                        a = rand_lfsr();
                        b = a;
                        more = bonus * 0x300;
                        a += more + a;
                        if (a > ai->react_threshold) {
                            b += more;
                            if (!body->guarding || b > ai->unk_94)
                                act = 64;
                        }
                    } else
                        act = 64;
                }
            }
        }
    } else
        return ai_start_move_script(body, ai, g_ai_script_run_forward);
done:
    if (ai->guard_chance < 1000) {
        ai->pause_frames = 0;
        ai->hold_time = 0.0f;
        ai->hold_buttons = 0;
        return 2;
    }
    ai->pause_frames = ai->base_hold_time / 2;
    if ((act & 0xC40) == 64) {
        ai->hold_time = (255 - ai->skill) / 16 + 23;
        if (ai->hold_time < 23.0f)
            ai->hold_time = 23.0f;
    } else {
        ai->hold_time = (255 - ai->skill) / 32 + 18;
        if (ai->hold_time < 18.0f)
            ai->hold_time = 18.0f;
    }
    if (body->down)
        ai->hold_time += 30.0f;
    else if (body->reaction == -1)
        ai->hold_time += 15.0f;
    else if (body->reaction)
        ai->hold_time += 6.0f;
    ai->hold_buttons = act;
    body->buttons_held = act;
    return 0;
}
