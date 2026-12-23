/* @unit 8c09a880-8c09abe0 -round=zero -speed */
#include "game/stage_task.h"
typedef struct {
    unsigned short number;
    char unk_02[12];
    unsigned short type;            /* 0x0E */
    char unk_10[2];
    unsigned short code, reach, start, kind, height;    /* 0x12 */
} Move;
typedef struct {
    unsigned short *move;
    unsigned short level, unk_06, frame, stance;
} Choice;
typedef struct {
    unsigned short player;
    char unk_002[66];
    unsigned short state;           /* 0x44 */
    char unk_046[10];
    short opponent_direction_signed;
    char unk_052[20];
    unsigned short level, react_threshold;  /* 0x66 */
    char unk_06A[24];
    unsigned short hits[3];         /* 0x82 */
    char unk_088[40];
    unsigned short *last;                   /* 0xB0 */
    char unk_0B4[760 - 180];
    int range_shift;
} Attack;
typedef struct {
    char unk_0000[23600];
    int stance;                     /* 0x5C30 */
    char unk_5C34[23864 - 23604];
    int opponent;
    char unk_5D3C[31844 - 23868];
    int crouching, down;
    char unk_7C6C[0x86DC - 0x7C6C];
} Body;
extern Body g_fighters[];
extern Choice *g_ai_attack_candidates[];
extern int g_match_fight_time;
extern int rand_lfsr();
extern int ai_get_aggression(Attack *attack);
extern int abs(int number);
/* Collect the attack choices that pass the level, frame, reach and height tests; returns how many. */
int ai_collect_attacks(Attack *attack, Choice *choice, unsigned int start, int heights, int range)
{
    int zero = 0;
    Choice **out = g_ai_attack_candidates;
    unsigned int wanted = heights & 0x1F00;
    int soon = start < 1250;
    int mask = 255;
    unsigned int level = attack->level;
    unsigned short *last = attack->last;
    int state = attack->state;
    Body *body = &g_fighters[attack->player];
    Body *enemy = (Body *)body->opponent;
    int hit = attack->hits[0] | attack->hits[1] | attack->hits[2];
    int count = zero;
    int busy = body->crouching || body->down;
    int enemyBusy = enemy->crouching || enemy->down;
    int chance;
    unsigned short *code;
    int frame; int high; int bits;
    int reach;
    int ok; int kind; int type;
    if ((rand_lfsr() & 511) < attack->level) {
        if (busy) {
            chance = ai_get_aggression(attack);
            chance += chance >> 1;
            if ((state & 6) == 0)
                chance = 0x600;
            else if ((rand_lfsr() & 4095) < chance + 888)
                chance = 0x600;
            else
                chance = zero;
        } else if ((state & 3) == 1)
            chance = 0x600;
        else
            chance = zero;
    } else
        chance = zero;
    if (chance && (rand_lfsr() & 255) < attack->level + 33)
        wanted &= chance;
    heights &= mask;
    if (range >= 0) {
        busy = 2;
        if (abs(attack->opponent_direction_signed) > 2 && soon)
            mask = 254;
    } else {
        range = -range;
        busy = 3;
    }
    if (attack->level < 50)
        chance = 3 - (rand_lfsr() < attack->react_threshold);
    else
        chance = 4;
    soon = g_match_fight_time - 20;
    if (0) count = 0; /* SHC regalloc barrier */
    if (0) attack->level = 0;
    for (; (code = choice->move) != 0 && count < 128; choice++) {
        if (choice->stance && choice->stance != body->stance)
            goto next;
        else if (code == last)
            goto next;
        if (choice->level > level)
            goto next;
        code += 7;
        type = *code;
        if ((type == 5 || type == 1) && hit)
            goto next;
        code += 2;
        if (choice->frame > soon)
            goto next;
        if (*code == 0xC008) {
            frame = code[2];
            reach = code[1];
            if (0) reach++; /* SHC regalloc barrier */
            high = code[4];
            bits = high & 0x1F00;
            high &= mask;
            ok = reach > (unsigned int)chance ? zero : 1;
            if (!ok)
                goto next;
            if (!(high & heights))
                goto next;
            if (!(bits & wanted))
                goto next;
            frame -= 500;
            frame -= start;
            if ((frame >= 0 && frame < range + range / 4)
                || (frame < 0 && -frame < range >> (attack->range_shift + 4))) {
                kind = code[3];
                if (kind <= (unsigned int)busy) {
                    *out++ = choice;
                    count++;
                }
            }
        } else if (type == 2 || type == 3) {
            *out++ = choice;
            count++;
        }
next: ;
        if (0) rand_lfsr(); /* SHC regalloc barrier */
        if (0) range = zero;
    }
    return count;
}
