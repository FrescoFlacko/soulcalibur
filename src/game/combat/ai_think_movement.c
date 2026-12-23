/* @unit 8c0997e0-8c09a360 -round=zero -speed */
#include "game/stage_task.h"
typedef struct {
    short side;
    unsigned short level;
    unsigned short personality;
    unsigned short base_hold_time, unk_08, unk_0A, unk_0C;
    unsigned short mode;          /* 0x0E */
    char unk_10[0x42 - 0x10];
    short character;                /* 0x42 */
    char unk_44[0x4E - 0x44];
    unsigned short opponent_direction;
    char unk_50[0x5E - 0x50];
    short distance_speed;
    char unk_60[0x64 - 0x60];
    unsigned short guard_chance_high, skill, react_threshold, guard_threshold;
    short pause_frames;
    char unk_6E[0x78 - 0x6E];
    unsigned short guard_chance;
    char unk_7A[0x7E - 0x7A];
    short confidence;
    char unk_80[0x96 - 0x80];
    short last_move;
    char unk_98[0xA4 - 0x98];
    short taunting, decision_source;
    char unk_A8[0xB0 - 0xA8];
    void *script_start;
    int script;
    char unk_B8[0xC4 - 0xB8];
    float script_wait;
    char unk_C8[0xE4 - 0xC8];
    short victory_delay;
    char unk_E6[0xF8 - 0xE6];
    int hold_buttons;
    float hold_time;
} Entry;
typedef struct Body Body;
struct Body {
    char unk_0000[0x5C30];
    int selected_character;
    char unk_5C34[0x5CE4 - 0x5C34];
    int on_right;
    char unk_5CE8[0x5D38 - 0x5CE8];
    Body *opponent;                 /* 0x5D38 */
    char unk_5D3C[0x7888 - 0x5D3C];
    int buttons_held;
    char unk_788C[0x78B8 - 0x788C];
    int input_locked;
    char unk_78BC[0x7918 - 0x78BC];
    float opponent_angle;
    char unk_791C[0x7C04 - 0x791C];
    int attack;
    char unk_7C08[0x7C3C - 0x7C08];
    int move;
    char unk_7C40[0x7C54 - 0x7C40];
    int busy;
    int reaction;
    char unk_7C5C[0x7C64 - 0x7C5C];
    int crouching;
    int down;
    char unk_7C6C[0x7C7C - 0x7C6C];
    int throw_role;
    int guarding;
    char unk_7C84[0x7CA0 - 0x7C84];
    int unk_7CA0;
    char unk_7CA4[0x86DC - 0x7CA4];
};
typedef union { int all[2]; unsigned short v[4]; } Masks;
typedef struct { void *v[8]; } Moves;
extern Masks g_ai_random_direction_masks;
extern Moves g_ai_motion_input_scripts;
extern int g_match_scene;
extern int g_match_fight_time;
extern float g_fighter_distance;
extern char g_ai_script_no_yarare_ukemi[], g_ai_script_baka[], g_ai_script_run_temae_mawari[], g_ai_script_run_oku_mawari[];
extern int rand_lfsr(void);
extern unsigned int syTmrGenGetCount(void);
extern int rand(void);
extern int abs(int number);
typedef int Start(Body *body, Entry *ai, void *move);
extern volatile Start ai_start_move_script;
extern void ai_react_to_opponent(Body *body, Entry *ai, int a);

int ai_get_default_command_mask(void)
{
    return 0x8000400;
}

/* Sets how the computer player walks and guards next, or starts a move when the fighters are at the right distance. */
int ai_think_movement(Body *body, Entry *ai)
{
    int part;
    Body *enemy = body->opponent;
    int skill = ai->react_threshold;
    int wait = ((skill * 3 + 2048) >> 13) + 3;
    int theirs = enemy->buttons_held;
    int cmd;
    int odds;
    if (body->move == 440 || body->move == 455 || body->move == 457) {
        if (((rand() >> 2) & 63) < ai->skill && rand_lfsr() << 1 > ai->react_threshold) {
            ai_start_move_script(body, ai, g_ai_script_no_yarare_ukemi);
            return 0;
        }
    }
    ai->script_start = g_ai_script_baka;
    ai->script = 0;
    ai->script_wait = 0.0f;
    ai->decision_source = 1;
    ai->last_move = -1;
    if (!body->input_locked && ai->victory_delay <= 0)
        return 0;
    if (g_match_scene == 22 && g_match_fight_time > 3)
        return 0;
    if (ai->mode == 2 || (!(ai->hold_time > 0.0f) && ai->pause_frames <= 0 && (rand_lfsr() ^ rand()) % wait == 0)) {
        if (ai->mode == 2)
            ;
        if (body->selected_character == 5 || rand() > ai->guard_threshold + 1024 || ai->opponent_direction == 7 || ai->opponent_direction <= 1) {
            int before = body->buttons_held;
            int dist;
            int chance;
            cmd = rand_lfsr() << 1;
            cmd |= rand() & 1;
            cmd = (unsigned short)cmd;
            cmd |= ((rand() << 1) | (rand_lfsr() & 1)) << 16;
            cmd &= 0x3FC0;
            if (ai->opponent_direction && (cmd & 256)) {
                cmd &= ~256;
                cmd |= ~512;
            }
            if ((rand() & 4095) < 2457)
                cmd &= ~128;
            chance = skill * 32768 / 4;
            if (!enemy->reaction && (syTmrGenGetCount() & 32767) >= chance)
                cmd &= 0x3C00;
            else if (!(rand_lfsr() & 7) || (enemy->reaction && rand_lfsr() < 20000))
                cmd &= 896;
            if (enemy->unk_7CA0 || body->reaction == 2) {
                cmd &= ~8192;
                if (!(cmd & 896) && rand_lfsr() > ai->react_threshold + 1999) {
                    Masks masks;
                    masks = g_ai_random_direction_masks;
                    cmd |= masks.v[rand() & 3];
                }
            } while ((cmd & 896) == 896)
                cmd &= rand_lfsr() & 896;
            if ((cmd & 768) == 768 && body->selected_character == 3 && (!body->move || body->busy)) {
                if (rand_lfsr() & 8)
                    cmd &= ~512;
                else
                    cmd &= ~256;
            }
            if (g_fighter_distance > 1.6f || enemy->down || ai->opponent_direction) {
                if ((cmd & 896) && (cmd & 64))
                    cmd &= 0x3C40;
                if (body->on_right)
                    part = 0x3800;
                else
                    part = 0x3400;
                dist = (rand_lfsr() & 1023) - ((theirs & part) ? 2000 : 0) + 1488;
                if (!body->down && (int)(g_fighter_distance * 1000.0f) > dist) {
                    if (!body->move) {
                        if (!ai->taunting && body->selected_character == 3 && !(rand_lfsr() & 63)
                            && g_fighter_distance < 3.0f && !(theirs & 0x3000))
                            cmd = 768;
                        else if (((rand_lfsr() >> 6) & 15) < ai->skill + 16) {
                            if ((int)(g_fighter_distance * 1000.0f) > dist && ai->guard_chance > ai->guard_chance_high) {
                                ai_react_to_opponent(body, ai, 1);
                                return 0;
                            }
                            if (rand() % (7 - ai->level) == 0) {
                                if (rand_lfsr() < 16384)
                                    ai_start_move_script(body, ai, g_ai_script_run_temae_mawari);
                                else
                                    ai_start_move_script(body, ai, g_ai_script_run_oku_mawari);
                                return 0;
                            }
                        }
                    }
                } else if (body->busy) {
                    if (!(rand_lfsr() & 3))
                        cmd &= 128;
                } else if (!ai->opponent_direction && ai->guard_chance < 2000 && !((rand() + 999) & 23)) {
                    Moves moves;
                    moves = g_ai_motion_input_scripts;
                    ai_start_move_script(body, ai, moves.v[(rand_lfsr() >> 3) & 7]);
                    return 0;
                }
                if ((unsigned)part & theirs) {
                    while (0) { /* SHC regalloc barrier */
                        cmd = 0;
                    }
                    for (;;) {
                        break;
                    }
                    cmd &= ~256;
                }
            }
            if (g_fighter_distance < 4.0f && ai->distance_speed < -50 && (ai->confidence < 3000 || ai->guard_chance > 1500
                || ai->personality == 1)) {
                if (!(rand_lfsr() & 16)) {
                    ai_react_to_opponent(body, ai, 1);
                    return 0;
                }
            }
            if (enemy->down && (cmd & 896)) {
                cmd &= ~0x2200;
                if (syTmrGenGetCount() & 1234)
                    cmd |= 0x1000;
            }
            if (g_fighter_distance < 2.5f && !body->busy && !body->guarding && !body->throw_role) {
                if (rand_lfsr() + rand() / 2 > ai->react_threshold / 2) {
                    if (!enemy->crouching)
                        cmd |= rand() & 0x1000;
                    else if (rand() & 0x1000)
                        cmd &= ~0x1000;
                }
            }
            if ((syTmrGenGetCount() & 32767) < skill / 8) {
                ai->hold_buttons = 0;
                cmd = 0;
            }
            if (body->attack && (cmd & 64)) {
                if ((rand_lfsr() & 1023) > ai->skill)
                    cmd &= ~64;
            }
            if (body->down && g_fighter_distance < 3.0f
                && abs(((int)(enemy->opponent_angle * 4096.0f) & 4095) - 2048) < 1000) {
                cmd |= rand_lfsr();
                cmd &= 0x3000;
                odds = ai->skill / 4 + 1;
                if (rand_lfsr() % odds == 0)
                    cmd |= rand();
            }
            if ((before & 896) == (cmd & 896)) {
                if ((rand_lfsr() & 511) < ai->skill)
                    cmd &= ~896;
            }
            if ((cmd & 0x2040) == 0x2040)
                cmd &= ~64;
            goto store;
        } else {
            cmd = rand_lfsr() << 1;
            cmd |= rand() & 1;
            cmd = (unsigned short)cmd;
            cmd |= ((rand() << 1) | (rand_lfsr() & 1)) << 16;
            if (body->down || body->reaction) {
                cmd &= 0x3FC0;
                if (body->reaction && !body->down) {
                    if (body->reaction != 2 && (rand() & 1))
                        cmd &= 0x3000;
                    else
                        cmd |= rand_lfsr() & 768;
                }
                if (body->down && g_fighter_distance < 4.5f
                    && abs(((int)(enemy->opponent_angle * 4096.0f) & 4095) - 2048) < 1600) {
                    cmd |= rand_lfsr();
                    cmd &= 0x3000;
                    odds = ai->skill / 4 + 1;
                    if (syTmrGenGetCount() % odds == 0)
                        cmd |= rand();
                }
            } else {
                if (ai->opponent_direction >= 6 || ai->opponent_direction <= 3)
                    cmd &= 0x3E40;
                else
                    cmd &= 0x3C40;
                if ((syTmrGenGetCount() & 1) || (ai->hold_buttons & 64))
                    cmd &= 0xE40;
                else
                    cmd &= 0x2C00;
                if (ai->skill < 128 || (rand() & 255) >= ai->skill) {
                    if (rand_lfsr() > ai->react_threshold / 2)
                        cmd &= ~64;
                }
                if ((cmd & 576) == 576)
                    cmd &= ~64;
                if (g_fighter_distance < 4.0f && ai->distance_speed < -45 && (ai->confidence < 3500 || ai->guard_chance > 900
                    || ai->personality == 1)) {
                    if (!(rand_lfsr() & 16)) {
                        ai_react_to_opponent(body, ai, 1);
                        return 0;
                    }
                }
            }
            if (ai->character == 3 && (cmd & 768) == 768)
                cmd &= ~256;
        }
    store:
        ai->hold_buttons = cmd;
        body->buttons_held = cmd;
        cmd = (255 - ai->skill) / 64;
        if (cmd <= 0)
            cmd = 1;
        ai->hold_time = ai->base_hold_time + rand() % cmd + ai->guard_chance / 1024;
        if (ai->pause_frames < wait >> ai->level)
            ai->pause_frames = wait >> ai->level;
    } else {
        int last = ai->hold_buttons;
        body->buttons_held = last;
    }
    body->buttons_held &= 0x3FC0;
    ai->hold_buttons &= 0x3FC0;
    return 0;
}
