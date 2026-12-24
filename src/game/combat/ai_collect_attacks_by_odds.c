/* @unit 8c09a360-8c09a880 -round=zero -speed */
/* Computer player: lists fitting attacks, leaving some out by chance. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"
typedef struct {
    unsigned short *move;
    unsigned short level, unk_06, frame, character;
} Choice;
typedef struct {
    unsigned short player;
    char unk_002[66];
    unsigned short state; /* 0x44 */
    char unk_046[30];
    unsigned short guard_chance_high, level, react_threshold;
    char unk_06A[14];
    unsigned short guard_chance;
    char unk_07A[8];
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
    int crouching, lying, airborne;
    char unk_7C70[0x86DC - 0x7C70];
} Body;
typedef struct {
    char unk_00[128];
    int round_time;
} Stage;
extern Body g_fighters[];
extern Stage g_match;
extern Choice *g_ai_attack_candidates[];
extern Choice g_ai_choice_baka;
extern int rand_lfsr(void);
extern int ai_get_aggression(Attack *attack);

/* Heights and distances are tested in thousandths of a unit. The high bits of `heights` are heights, the low ones directions. */
#define HEIGHT_BITS 0x1F00
#define CLOSE_DISTANCE 1250
#define DIRECTION_BITS 255
#define DIRECTIONS_BUT_FRONT 254

/* An expected attack makes the heights that answer it more likely. */
#define ANSWER_HEIGHTS 0x600
#define CROUCHING_OR_LYING 6
#define STANDING_OR_CROUCHING 3
#define ANSWER_BONUS 888
#define SKILL_BONUS 33
#define RECENT_FRAMES 30
#define MAX_CANDIDATES 128

/* A move script starts with its kind; the word 0xC008 after it is followed by the level, the reach, the facing and the heights. */
#define KIND_WORD 7
#define HEIGHTS_WORD 4
#define FIRST_ATTACK_KIND 4
#define KIND_CATCH 5
#define AI_WORD_SET_ATTACK 0xC008
#define BEGINNER_SKILL 30
#define LEARNER_SKILL 50
#define HARD_LEVEL 4
#define MEDIUM_LEVEL 3
#define NEAR_DISTANCE 3000
#define REACH_MARGIN 300
#define BASE_RANGE_SHIFT 4

/* Lists the attacks from a choice table that fit the moment. An attack must be for this character, not the one used
 * last, within the skill level and the time left, hit at one of the wanted heights and reach the distance. Special
 * kinds pass only by chance ("rate" in 4096), and weaker players skip the hard ones. Fills g_ai_attack_candidates and
 * returns how many there are; a list of one or two gets a filler that does nothing. */
int ai_collect_attacks_by_odds(Attack *attack, Choice *choice, unsigned int start, int heights,
                               int range, int skill, int rate)
{
    int zero;
    int count;
    Choice **out;
    int wanted;
    Attack *self;
    unsigned int odds;
    int soon;
    int mask;
    unsigned short *last;
    int state;
    Body *body;
    Body *enemy;
    int hit;
    int back;
    int enemyBusy;
    int busy;
    int guard;
    int limit;
    unsigned short *code;
    Stage *stage;
    int ok;
    int type;
    int level;
    zero = 0;
    count = zero;
    out = g_ai_attack_candidates;
    wanted = heights & HEIGHT_BITS;
    self = attack;
    odds = self->react_threshold;
    soon = start < CLOSE_DISTANCE;
    mask = DIRECTION_BITS;
    last = self->last;
    state = self->state;
    body = &g_fighters[self->player];
    enemy = (Body *)body->opponent;
    hit = self->hits[0] | self->hits[1] | self->hits[2];
    back = 0;
    enemyBusy = enemy->crouching | enemy->airborne;
    busy = body->crouching || body->lying;
    /* In some states attacks with one of the 0x600 flags become more likely. */
    if ((rand_lfsr() & SC_ROLL_512) < skill) {
        if (0)
            choice++; /* SHC regalloc barrier */
        while (0)
            ; /* SHC regalloc barrier */
        if (busy) {
            if (0)
                zero++; /* SHC regalloc barrier */
            if (0)
                self->level = zero; /* SHC regalloc barrier */
            ok = ai_get_aggression(attack);
            ok += ok >> 1;
            if ((state & CROUCHING_OR_LYING) == 0)
                guard = ANSWER_HEIGHTS;
            else if ((rand_lfsr() & SC_ROLL_4096) < (ok += ANSWER_BONUS))
                guard = ANSWER_HEIGHTS;
            else
                guard = zero;
        } else if ((state & STANDING_OR_CROUCHING) == 1)
            guard = ANSWER_HEIGHTS;
        else
            guard = zero;
    } else
        guard = zero;
    stage = &g_match;
    if (range < 0) {
        range = -range;
        if (0)
            mask = 0; /* SHC regalloc barrier */
        back = 1;
        limit = stage->round_time - RECENT_FRAMES;
    } else
        limit = stage->round_time;
    heights &= mask;
    if (!back && soon)
        mask = DIRECTIONS_BUT_FRONT;
    code = choice->move;
    if (0)
        attack->level = choice->level; /* SHC regalloc barrier */
    if (0)
        skill = rate; /* SHC regalloc barrier */
    skill = skill + SKILL_BONUS;
    /* Go through the table. */
    for (; code != 0 && count < MAX_CANDIDATES; choice++, code = choice->move) {
        unsigned short character = choice->character;
        unsigned short *kinds;
        if (character && character != body->character)
            continue;
        if (0)
            guard = rate; /* SHC regalloc barrier */
        if (code == last)
            continue;
        if (choice->level > skill)
            continue;
        code += KIND_WORD;
        if (0)
            ok++; /* SHC regalloc barrier */
        if (0)
            attack->level = choice->level; /* SHC regalloc barrier */
        type = *code;
        if (0)
            attack->level = type; /* SHC regalloc barrier */
        if (0)
            type = 1; /* SHC regalloc barrier */
        code += 2;
        if (choice->frame > limit)
            continue;
        while (0)
            ; /* SHC regalloc barrier */
        kinds = code + HEIGHTS_WORD;
        if (type >= FIRST_ATTACK_KIND) {
            if ((type == KIND_CATCH || type == 1) && hit)
                ok = zero;
            else if (!guard)
                ok = (rand_lfsr() & SC_ROLL_4096) <= rate;
            else {
                int flags = *kinds;
                if (flags & guard) {
                    int most;
                    while (0)
                        ; /* SHC regalloc barrier */
                    most = busy ? rate << 2 : rate << 1;
                    if (0)
                        most = 0; /* SHC regalloc barrier */
                    if (0)
                        body->character = zero; /* SHC regalloc barrier */
                    ok = (rand_lfsr() & SC_ROLL_4096) <= most;
                } else
                    ok = (rand_lfsr() & SC_ROLL_4096) <= rate;
            }
        }
        if (!(type < FIRST_ATTACK_KIND || ok))
            continue;
        if (0)
            character++; /* SHC regalloc barrier */
        /* A normal attack: check the level, the height and the reach. */
        if (*code == AI_WORD_SET_ATTACK) {
            int bits;
            int fine;
            int high;
            ok = code[2];
            level = code[1];
            high = *kinds;
            bits = high & HEIGHT_BITS;
            high &= mask;
            if (skill < BEGINNER_SKILL) {
                if (0)
                    bits++; /* SHC regalloc barrier */
                if (0)
                    bits++; /* SHC regalloc barrier */
                if (level == HARD_LEVEL)
                    fine = zero;
                else if (level == MEDIUM_LEVEL && rand_lfsr() > odds)
                    fine = zero;
                else
                    fine = 1;
                if (0)
                    fine++; /* SHC regalloc barrier */
                if (0)
                    fine++; /* SHC regalloc barrier */
                if (0)
                    fine++; /* SHC regalloc barrier */
                if (0)
                    bits++; /* SHC regalloc barrier */
            } else if (skill < LEARNER_SKILL) {
                if (level == HARD_LEVEL)
                    fine = zero;
                else
                    fine = 1;
            } else
                fine = 1;
            if (!fine)
                continue;
            if (!((unsigned int)high & heights))
                continue;
            if (0)
                bits++; /* SHC regalloc barrier */
            if (0)
                bits++; /* SHC regalloc barrier */
            while (0)
                ; /* SHC regalloc barrier */
            if (!(bits & wanted))
                continue;
            if (ok < NEAR_DISTANCE && start < NEAR_DISTANCE) {
                if ((bits & 0x1E00) || (rand_lfsr() & 2047) > skill)
                    goto add;
            }
            {
                ok -= REACH_MARGIN;
                ok -= start;
                if (!((ok >= 0 && ok < (range >> 2) + range) ||
                      (ok < 0 && -ok < range >> (attack->range_shift + BASE_RANGE_SHIFT))))
                    continue;
                while (0)
                    ; /* SHC regalloc barrier */
                if (!(enemyBusy || (bits & 0xE00) || (rand_lfsr() & SC_ROLL_512) > skill))
                    continue;
            }
        } else if ((type == 2 || type == 3) && attack->guard_chance < attack->guard_chance_high)
            continue;
    add:
        while (0)
            ; /* SHC regalloc barrier */
        *out++ = choice;
        count++;
        if (0)
            range = rate = skill; /* SHC regalloc barrier */
    }
    if (count > 0 && count <= 2) {
        *out = &g_ai_choice_baka;
        count++;
    }
    return count;
}
