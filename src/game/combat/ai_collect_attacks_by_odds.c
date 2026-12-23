/* @unit 8c09a360-8c09a880 -round=zero -speed */
#include "game/stage_task.h"
typedef struct {
    unsigned short *move;
    unsigned short level, unk_06, frame, stance;
} Choice;
typedef struct {
    unsigned short player;
    char unk_002[66];
    unsigned short state;           /* 0x44 */
    char unk_046[30];
    unsigned short guard_chance_high, level, react_threshold;
    char unk_06A[14];
    unsigned short guard_chance;
    char unk_07A[8];
    unsigned short hits[3];         /* 0x82 */
    char unk_088[40];
    unsigned short *last;           /* 0xB0 */
    char unk_0B4[760 - 180];
    int range_shift;
} Attack;
typedef struct {
    char unk_0000[23600];
    int stance;                     /* 0x5C30 */
    char unk_5C34[23864 - 23604];
    int opponent;
    char unk_5D3C[31844 - 23868];
    int crouching, down, airborne;
    char unk_7C70[0x86DC - 0x7C70];
} Body;
typedef struct { char unk_00[128]; int frames; } Stage;
extern Body g_fighters[];
extern Stage g_match;
extern Choice *g_ai_attack_candidates[];
extern Choice g_ai_choice_baka;
extern int rand_lfsr(void);
extern int ai_get_aggression(Attack *attack);
int ai_collect_attacks_by_odds(Attack *attack, Choice *choice, unsigned int start, int heights, int range, int skill, int rate)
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
    wanted = heights & 0x1F00;
    self = attack;
    odds = self->react_threshold;
    soon = start < 1250;
    mask = 255;
    last = self->last;
    state = self->state;
    body = &g_fighters[self->player];
    enemy = (Body *)body->opponent;
    hit = self->hits[0] | self->hits[1] | self->hits[2];
    back = 0;
    enemyBusy = enemy->crouching | enemy->airborne;
    busy = body->crouching || body->down;
    if ((rand_lfsr() & 511) < skill) {
        if (0) choice++; /* SHC regalloc barrier */
        while (0) ;
        if (busy) {
            if (0) zero++; /* SHC regalloc barrier */
            if (0) self->level = zero;
            ok = ai_get_aggression(attack);
            ok += ok >> 1;
            if ((state & 6) == 0)
                guard = 0x600;
            else if ((rand_lfsr() & 4095) < (ok += 888))
                guard = 0x600;
            else
                guard = zero;
        } else if ((state & 3) == 1)
            guard = 0x600;
        else
            guard = zero;
    } else
        guard = zero;
    stage = &g_match;
    if (range < 0) {
        range = -range;
        if (0) mask = 0; /* SHC regalloc barrier */
        back = 1;
        limit = stage->frames - 30;
    } else
        limit = stage->frames;
    heights &= mask;
    if (!back && soon)
        mask = 254;
    code = choice->move;
    if (0) attack->level = choice->level; /* SHC regalloc barrier */
    if (0) skill = rate;
    skill = skill + 33;
    for (; code != 0 && count < 128; choice++, code = choice->move) {
        unsigned short stance = choice->stance;
        unsigned short *kinds;
        if (stance && stance != body->stance)
            continue;
        if (0) guard = rate; /* SHC regalloc barrier */
        if (code == last)
            continue;
        if (choice->level > skill)
            continue;
        code += 7;
        if (0) ok++; /* SHC regalloc barrier */
        if (0) attack->level = choice->level;
        type = *code;
        if (0) attack->level = type; /* SHC regalloc barrier */
        if (0) type = 1;
        code += 2;
        if (choice->frame > limit)
            continue;
        while (0) ; /* SHC regalloc barrier */
        kinds = code + 4;
        if (type >= 4) {
            if ((type == 5 || type == 1) && hit)
                ok = zero;
            else if (!guard)
                ok = (rand_lfsr() & 4095) <= rate;
            else {
                int flags = *kinds;
                if (flags & guard) {
                    int most;
                    while (0) ; /* SHC regalloc barrier */
                    most = busy ? rate << 2 : rate << 1;
                    if (0) most = 0; /* SHC regalloc barrier */
                    if (0) body->stance = zero;
                    ok = (rand_lfsr() & 4095) <= most;
                } else
                    ok = (rand_lfsr() & 4095) <= rate;
            }
        }
        if (!(type < 4 || ok))
            continue;
        if (0) stance++; /* SHC regalloc barrier */
        if (*code == 0xC008) {
            int bits;
            int fine;
            int high;
            ok = code[2];
            level = code[1];
            high = *kinds;
            bits = high & 0x1F00;
            high &= mask;
            if (skill < 30) {
                if (0) bits++; /* SHC regalloc barrier */
                if (0) bits++;
                if (level == 4)
                    fine = zero;
                else if (level == 3 && rand_lfsr() > odds)
                    fine = zero;
                else
                    fine = 1;
                if (0) fine++; /* SHC regalloc barrier */
                if (0) fine++;
                if (0) fine++;
                if (0) bits++;
            } else if (skill < 50) {
                if (level == 4)
                    fine = zero;
                else
                    fine = 1;
            } else
                fine = 1;
            if (!fine)
                continue;
            if (!((unsigned int)high & heights))
                continue;
            if (0) bits++; /* SHC regalloc barrier */
            if (0) bits++;
            while (0) ;
            if (!(bits & wanted))
                continue;
            if (ok < 3000 && start < 3000) {
                if ((bits & 0x1E00) || (rand_lfsr() & 2047) > skill)
                    goto add;
            }
            {
                ok -= 300;
                ok -= start;
                if (!((ok >= 0 && ok < (range >> 2) + range)
                    || (ok < 0 && -ok < range >> (attack->range_shift + 4))))
                    continue;
                while (0) ; /* SHC regalloc barrier */
                if (!(enemyBusy || (bits & 0xE00) || (rand_lfsr() & 511) > skill))
                    continue;
            }
        } else if ((type == 2 || type == 3) && attack->guard_chance < attack->guard_chance_high)
            continue;
    add:
        while (0) ; /* SHC regalloc barrier */
        *out++ = choice;
        count++;
        if (0) range = rate = skill; /* SHC regalloc barrier */
    }
    if (count > 0 && count <= 2) {
        *out = &g_ai_choice_baka;
        count++;
    }
    return count;
}
