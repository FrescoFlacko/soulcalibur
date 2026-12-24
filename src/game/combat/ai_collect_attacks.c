/* @unit 8c09a880-8c09abe0 -round=zero -speed */
/* Computer player: lists the attacks that fit the distance, height and level. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"
typedef struct {
    unsigned short number;
    char unk_02[12];
    unsigned short type; /* 0x0E */
    char unk_10[2];
    unsigned short code, reach, start, kind, height; /* 0x12 */
} Move;
typedef struct {
    unsigned short *move;
    unsigned short level, unk_06, frame, character;
} Choice;
typedef struct {
    unsigned short player;
    char unk_002[66];
    unsigned short state; /* 0x44 */
    char unk_046[10];
    short opponent_direction_signed;
    char unk_052[20];
    unsigned short level, react_threshold; /* 0x66 */
    char unk_06A[24];
    unsigned short hits[3]; /* 0x82 */
    char unk_088[40];
    unsigned short *last; /* 0xB0 */
    char unk_0B4[760 - 180];
    int range_shift;
} Attack;
typedef struct {
    char unk_0000[23600];
    int character; /* 0x5C30 */
    char unk_5C34[23864 - 23604];
    int opponent;
    char unk_5D3C[31844 - 23868];
    int crouching, lying;
    char unk_7C6C[0x86DC - 0x7C6C];
} Body;
extern Body g_fighters[];
extern Choice *g_ai_attack_candidates[];
extern int g_match_fight_time;
extern int rand_lfsr();
extern int ai_get_aggression(Attack *attack);
extern int abs(int number);

/* Heights and distances are tested in thousandths of a unit. The high bits of `heights` are heights, the low ones directions. */
#define HEIGHT_BITS 0x1F00
#define CLOSE_DISTANCE 1250
#define DIRECTION_BITS 255
#define DIRECTIONS_BUT_FRONT 254

/* An expected attack narrows the choice to the heights that answer it. */
#define ANSWER_HEIGHTS 0x600
#define CROUCHING_OR_LYING 6
#define STANDING_OR_CROUCHING 3
#define ANSWER_BONUS 888
#define SKILL_BONUS 33
#define BEGINNER_LEVEL 50
#define MOST_LEVELS 4
#define RECENT_FRAMES 20
#define MAX_CANDIDATES 128

/* A move script starts with its kind; the word 0xC008 after it is followed by the level, the reach, the facing and the heights. */
#define KIND_WORD 7
#define KIND_CATCH 5
#define AI_WORD_SET_ATTACK 0xC008
#define REACH_MARGIN 500
#define RANGE_SHARE 4
#define BASE_RANGE_SHIFT 4

/* Collect the attack choices that pass the level, frame, reach and height tests; returns how many. */
int ai_collect_attacks(Attack *attack, Choice *choice, unsigned int start, int heights, int range)
{
    int zero = 0;
    Choice **out = g_ai_attack_candidates;
    unsigned int wanted = heights & HEIGHT_BITS;
    int soon = start < CLOSE_DISTANCE;
    int mask = DIRECTION_BITS;
    unsigned int level = attack->level;
    unsigned short *last = attack->last;
    int state = attack->state;
    Body *body = &g_fighters[attack->player];
    Body *enemy = (Body *)body->opponent;
    int hit = attack->hits[0] | attack->hits[1] | attack->hits[2];
    int count = zero;
    int busy = body->crouching || body->lying;
    int enemyBusy = enemy->crouching || enemy->lying;
    int chance;
    unsigned short *code;
    int frame;
    int high;
    int bits;
    int reach;
    int ok;
    int kind;
    int type;
    if ((rand_lfsr() & SC_ROLL_512) < attack->level) {
        if (busy) {
            chance = ai_get_aggression(attack);
            chance += chance >> 1;
            if ((state & CROUCHING_OR_LYING) == 0)
                chance = ANSWER_HEIGHTS;
            else if ((rand_lfsr() & SC_ROLL_4096) < chance + ANSWER_BONUS)
                chance = ANSWER_HEIGHTS;
            else
                chance = zero;
        } else if ((state & STANDING_OR_CROUCHING) == 1)
            chance = ANSWER_HEIGHTS;
        else
            chance = zero;
    } else
        chance = zero;
    if (chance && (rand_lfsr() & SC_ROLL_256) < attack->level + SKILL_BONUS)
        wanted &= chance;
    heights &= mask;
    if (range >= 0) {
        busy = 2;
        if (abs(attack->opponent_direction_signed) > 2 && soon)
            mask = DIRECTIONS_BUT_FRONT;
    } else {
        range = -range;
        busy = 3;
    }
    if (attack->level < BEGINNER_LEVEL)
        chance = 3 - (rand_lfsr() < attack->react_threshold);
    else
        chance = MOST_LEVELS;
    soon = g_match_fight_time - RECENT_FRAMES;
    if (0)
        count = 0; /* SHC regalloc barrier */
    if (0)
        attack->level = 0; /* SHC regalloc barrier */
    for (; (code = choice->move) != 0 && count < MAX_CANDIDATES; choice++) {
        if (choice->character && choice->character != body->character)
            goto next;
        else if (code == last)
            goto next;
        if (choice->level > level)
            goto next;
        code += KIND_WORD;
        type = *code;
        if ((type == KIND_CATCH || type == 1) && hit)
            goto next;
        code += 2;
        if (choice->frame > soon)
            goto next;
        if (*code == AI_WORD_SET_ATTACK) {
            frame = code[2];
            reach = code[1];
            if (0)
                reach++; /* SHC regalloc barrier */
            high = code[4];
            bits = high & HEIGHT_BITS;
            high &= mask;
            ok = reach > (unsigned int)chance ? zero : 1;
            if (!ok)
                goto next;
            if (!(high & heights))
                goto next;
            if (!(bits & wanted))
                goto next;
            frame -= REACH_MARGIN;
            frame -= start;
            if ((frame >= 0 && frame < range + range / RANGE_SHARE) ||
                (frame < 0 && -frame < range >> (attack->range_shift + BASE_RANGE_SHIFT))) {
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
    next:;
        if (0)
            rand_lfsr(); /* SHC regalloc barrier */
        if (0)
            range = zero; /* SHC regalloc barrier */
    }
    return count;
}
