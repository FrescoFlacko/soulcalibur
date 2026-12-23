/* @unit 8c094820-8c0957e0 @fill NOP:00 -round=zero -speed */

typedef struct {
    int unk_00;
    char *name;
    char unk_08[108 - 8];
} FighterInfo;

typedef struct {
    char unk_000[0x118];
    int unk_118;
    char unk_11C[0x1AC - 0x11C];
    int id;
    unsigned int stage;
    unsigned int variant;
} StageState;

typedef struct Body Body;
struct Body {
    char unk_0000[0x5C0C];
    int side;                       /* 0x5C0C */
    char unk_5C10[0x5C14 - 0x5C10];
    int is_cpu;
    char unk_5C18[0x5C30 - 0x5C18];
    int fighter;                    /* 0x5C30 */
    char unk_5C34[0x5C38 - 0x5C34];
    int costume;                    /* 0x5C38 */
    char unk_5C3C[0x5CC4 - 0x5C3C];
    int character;                  /* 0x5CC4 */
    int shown_character;
    char unk_5CCC[0x5D38 - 0x5CCC];
    Body *opponent;                 /* 0x5D38 */
    char unk_5D3C[0x5D44 - 0x5D3C];
    int weapon_index;
};

extern int stage_get_variant_id(int stage, int variant);
extern int stage_find_variant_slot(void);
extern int stage_is_unlocked(int id);
extern int character_get_rival(int fighter);
extern int character_get_rival_stage(int fighter);
extern int rand_lfsr(void);
extern unsigned int syTmrGenGetCount(void);
extern unsigned int syTmrGetCount(void);
extern int rand(void);
extern int abs(int value);
extern int sprintf(char *text, char *format, ...);
extern int character_is_unlocked_for_ai(int fighter);
extern void debug_text_print_stub(char *format, ...);
extern int debug_log_stub(char *format, ...);

extern char g_opponent_table_error_msg[];
extern char g_opponent_released_debug_fmt[];
extern char g_opponent_debug_cell_fmt[];
extern char g_opponent_debug_name_left_fmt[];
extern char g_opponent_debug_name_right_fmt[];
extern char g_opponent_debug_summary_fmt[];
extern signed char g_opponent_order[];     /* fighter shown at each place, negative when hidden */
extern FighterInfo g_character_info_table[];
extern short g_opponent_last_number;
extern short g_opponent_last_fighter;
extern short g_opponent_last_costume;
extern char g_stage_variant_error_msg[], g_opponent_locked_status_fmt[], g_opponent_locked_warning_fmt[], g_edgemaster_style_debug_fmt[];
extern signed char g_recent_random_stages[];
extern signed char g_opponent_preferred_places[];
extern unsigned int g_opponent_random_seed;
extern unsigned char g_opponent_recent_styles[2][32];
extern signed char g_character_info_home_stage[][40];
extern int g_forced_boss_opponent;
extern StageState g_match;

/* Number of fighters that can be chosen. */
int opponent_count_released(int plain)
{
    int count = 0;
    int i;

    for (i = 1; i < 21; i++) {
        if (!(plain && (i == 16 || i == 19))) if (character_is_unlocked_for_ai(i)) count++;
    }
    return count;
}

/* The fighter at a position in the list; 0 past the end. */
int opponent_get_table_character(int position)
{
    if (position > opponent_count_released(0)) {
        debug_log_stub(g_opponent_table_error_msg, position, opponent_count_released(0));
        return 0;
    }
    return g_opponent_order[position + 1];
}

/* The fighter at a position among those that can be chosen; 0 past the end. */
unsigned int opponent_get_released_character(unsigned int position)
{
    unsigned int list[32];
    unsigned int *next = list;
    unsigned int count = 0;
    unsigned int i;

    for (i = 1; i < 32; i++)
        if (character_is_unlocked_for_ai(i)) {
            count++; *next++ = i;
        }
    if (position >= count)
        return 0;
    debug_log_stub(g_opponent_released_debug_fmt, position, list[position]);
    return list[position];
}

/* Prints the table of fighters. */
void opponent_debug_print_table(void)
{
    int i;
    int c;
    int color;

    for (i = 0; i < 32; i++) {
        debug_text_print_stub(g_opponent_debug_cell_fmt, (i & 7) * 3 + 1, i / 8 + 5, c < 0 ? 2 : 0, c = g_opponent_order[i]);
        if (i > 0) {
            debug_text_print_stub(g_opponent_debug_name_left_fmt, i, 1 - (character_is_unlocked_for_ai(i) != 0), g_character_info_table[i].name);
            c = g_opponent_order[i];
            color = 0;
            if (c < 0) {
                c = -c;
                color = 2;
            }
            if (!character_is_unlocked_for_ai(c))
                color = 1;
            debug_text_print_stub(g_opponent_debug_name_right_fmt, i, color, g_character_info_table[c].name);
        }
    }
    debug_text_print_stub(g_opponent_debug_summary_fmt, g_opponent_last_number, g_opponent_last_fighter, g_opponent_last_costume, opponent_count_released(2));
}

/* Next number of a 16 bit shift register; the upper half of the seed holds its feedback. */
unsigned int opponent_shift_random(unsigned int *seed)
{
    int n;
    unsigned int hi;
    unsigned int lo;

    hi = *seed;
    lo = hi & 0xFFFF;
    hi >>= 16;
    n = ((lo >> 8) ^ (lo & 0xFF)) & 7;

    for (; n > 0; n--) {
        if (lo & 1)
            lo = (lo >> 1) ^ hi;
        else
            lo >>= 1;
    }
    *seed = (hi << 16) | lo;
    return lo;
}

/* Number of stages that can be chosen. */
int stage_count_released(void)
{
    int count = 0;
    int i;

    for (i = 1; i < 19; i++)
        if (stage_is_unlocked(stage_get_variant_id(i, 0)))
            count++;
    return count;
}

/* The stage at a position among those that can be chosen; 0 past the end. */
unsigned int stage_get_released(unsigned int position)
{
    unsigned int list[19];
    unsigned int count = 0; unsigned int *next = list;
    unsigned int i;

    for (i = 1; i < 19; i++)
        if (stage_is_unlocked(stage_get_variant_id(i, 0))) {
            *next++ = i; count++;
        }
    if (position >= count)
        return 0;
    return list[position];
}

unsigned int stage_pick_random_released(void)
{
    unsigned int n = stage_count_released();
    int tries = 32;
    int dup;
    unsigned int stage;
    unsigned int i;
    signed char *p;
    unsigned int mask, var;
    StageState *state = &g_match;

    do {
        dup = 0;
        stage = stage_get_released(rand_lfsr() % n);
        for (i = 0; i < 8; i++) {
            if (state->stage == stage || (unsigned int)(int)g_recent_random_stages[i] == stage) {
                dup = 1;
                i = 8;
            }
        }
        tries--;
    } while (dup && tries > 0);

    for (i = 0; i < 7; i++)
        g_recent_random_stages[i] = g_recent_random_stages[i + 1];
    g_recent_random_stages[7] = (signed char)stage;

    mask = stage_is_unlocked(stage_get_variant_id(stage, 0));
    mask |= stage_is_unlocked(stage_get_variant_id(stage, 1)) << 1;
    switch (mask) {
    case 1:
        var = 0;
        break;
    case 2:
        var = 1;
        break;
    case 3:
        var = (syTmrGenGetCount() + (rand() >> 4)) & 1;
        break;
    default:
        debug_log_stub(g_stage_variant_error_msg);
        break;
    }
    state->variant = var;
    state->stage = stage;
    state->id = stage_get_variant_id(stage, var);
    while (0) { var = stage_get_variant_id(1, var); } /* SHC regalloc barrier */
    return (var << 16) | stage;
}

/*
 * Chooses the opponent of a stage. A negative number deals the fighters out to
 * the places of the list again. Returns the fighter chosen.
 *
 * The loop that draws one of three costumes is in the original, where nothing
 * reaches it, so a constant condition leaves it out. The other "if (0)" and
 * "while (0)" statements are a guess at more code left out that way. They emit
 * nothing, but the original's registers and stack places need uses like them.
 */
int opponent_select_next(Body *body, int number)
{
    int changed = 0, moved = 0;
    int pick, index, old, shown, wild, c, partner, who, stage;
    unsigned int seed;
    signed char *p, *found;
    Body *opponent;

again:
    stage = 0;
    opponent = body->opponent;
    who = body->fighter;
    seed = g_opponent_random_seed;
    if (number < 0) {
        int order[32];
        int i, place, count, last, k, usable, tries, fixed, want;
        int last1, last2;
        int *q, *end;
        signed char *head, *tab;

        tab = (head = g_opponent_order) + 1;
        partner = character_get_rival(who);
        if (0) /* SHC regalloc barrier */
            head++;
        for (i = 0; i < 32; i++) {
            g_opponent_order[i] = 0;
            order[i] = i;
        }
        count = last = opponent_count_released(2);
        *head = count;
        last -= 2;
        c = rand_lfsr() % 32;
        end = &order[31];
        last1 = last - 1;
        last2 = last - 2;
        for (k = 31; k; k--) {
            usable = character_is_unlocked_for_ai(c);
            if (0) /* SHC regalloc barrier */
                c = g_forced_boss_opponent;
            if (c == 20)
                usable = 0;
            if (c != 0 && usable != 0) {
                want = g_opponent_preferred_places[c];
                if (number == -99)
                    want = -1;
                if (c == partner) {
                    want = last;
                    tries = 5;
                } else if (c == 19) {
                    want = last1;
                    tries = 5;
                } else if (c == who) {
                    want = last2;
                    tries = 5;
                } else
                    tries = 3;
                fixed = want & 128;
                do {
                    i = rand_lfsr() % count;
                    place = order[i];
                    if (fixed || abs(place - want) <= 1)
                        break;
                } while (--tries > 0);
                for (q = &order[i]; q < end; q++)
                    *q = q[1];
                *(tab + place) = c;
                --count;
                if (0) { /* SHC regalloc barrier */
                    c = i;
                    last2 = c;
                }
            }
            if (++c >= 32) {
                c = 1;
                continue;
            }
        }
        g_opponent_last_number = -1;
        g_opponent_last_fighter = 0;
        g_opponent_last_costume = -1;
        g_opponent_random_seed = 0x9C005E71;
        for (i = syTmrGenGetCount() & 0xFF; i > 0; i--)
            opponent_shift_random(&g_opponent_random_seed);
        return 0;
    } else {
        partner = character_get_rival(who);
        p = g_opponent_order + 1;
        found = 0;
        for (; *p < 0 || *p == who || *p == partner || *p == 19; p++)
            ;
        old = g_opponent_last_fighter;
        if (old && *p != old && old != who && old != partner && old != 19) {
            found = p;
            while (*p != old)
                p++;
        }
        old = g_opponent_last_number;
        if (old != number) {
            moved = 1;
            if (old >= 0) {
                *p = -*p;
                if (found)
                    p = found;
                else
                    do
                        p++;
                    while (*p < 0 || *p == who || *p == partner || *p == 19);
            }
            g_opponent_last_number = number;
            changed = 1;
        }
        c = *p;
        wild = g_forced_boss_opponent;
        if (wild == 1) {
            g_forced_boss_opponent = -1;
            c = *p = 20;
        }
        if (number == 6) {
            c = character_get_rival(who);
            stage = character_get_rival_stage(who);
        } else if (number == 7)
            c = 19;
        else if (c == who || (!character_is_unlocked_for_ai(c) && !(c == 20 && wild))) {
            char text[64];

            sprintf(text, g_opponent_locked_status_fmt, c, who, character_is_unlocked_for_ai(c));
            debug_log_stub(g_opponent_locked_warning_fmt, c, character_is_unlocked_for_ai(c));
            opponent_select_next(body, -1);
            goto again;
        }
        g_opponent_last_fighter = c;
        opponent->fighter = c;
        while (0) { /* SHC regalloc barrier */
            opponent = opponent->opponent;
        }
        if (changed) {
            while (0) { /* SHC regalloc barrier */
                body++;
            }
            if (c != body->fighter) {
                if ((short)opponent_shift_random(&seed) < 0x4000U) {
                    if (0) /* SHC regalloc barrier */
                        opponent->costume = body->costume;
                    else
                        opponent->costume = body->costume & 1;
                } else {
                    pick = body->costume;
                    if (0) { /* SHC regalloc barrier */
                        do {
                            opponent->costume = (short)opponent_shift_random(&seed) % 3U;
                        } while (opponent->costume == pick);
                    } else
                        opponent->costume = (body->costume ^ 1) & 1;
                }
            } else {
                if (body->costume >= 2)
                    opponent->costume = rand_lfsr() & 1;
                else
                    opponent->costume = (body->costume ^ 1) & 1;
            }
            if (c == 19)
                opponent->costume = 0;
            g_opponent_last_costume = opponent->costume;
        } else {
            if (g_opponent_last_costume >= 2)
                g_opponent_last_costume = 1;
            opponent->costume = g_opponent_last_costume;
        }
        if (opponent->is_cpu) {
            if (c == 16)
                opponent->weapon_index = 3;
            else if (c == 19)
                opponent->weapon_index = 0;
            else {
                opponent->weapon_index = opponent->costume;
                if (opponent->weapon_index == 2)
                    opponent->weapon_index = 0;
            }
        }
        shown = c;
        index = c;
        if (shown != 19 && !character_is_unlocked_for_ai(c))
            shown = 0;
        opponent->shown_character = shown;
        if (!stage)
            stage = g_character_info_home_stage[index][0];
        g_match.id = stage;
        stage_find_variant_slot();
        if (moved)
            g_opponent_random_seed = seed;
        return c;
    }
}

/* Forgets the fighters chosen lately by either side. */
void opponent_clear_style_history(void)
{
    int i, j;

    for (i = 0; i < 2; i++)
        for (j = 0; j < 32; j++)
            g_opponent_recent_styles[i][j] = 0;
}

/* A random fighter that was not chosen lately. */
unsigned int edgemaster_pick_style(Body *body)
{
    char unused[64];
    int limit = opponent_count_released(1) * 0.75f;
    int count = opponent_count_released(0);
    int n, i, last, tries, found, kind;
    unsigned int c;
    unsigned char *list;

    if (limit > 32)
        limit = 32;
    n = syTmrGenGetCount() + syTmrGetCount() & 63;
    for (; n > 0; n--)
        rand_lfsr();
    debug_log_stub(g_edgemaster_style_debug_fmt, limit);
again:
        tries = 4;
        last = -1;
        list = g_opponent_recent_styles[body->side];
        do {
            found = 0;
            do
                c = opponent_get_released_character((rand() + (rand_lfsr() >> 8) ^ syTmrGenGetCount()) % count);
            while (c == 16 || c == 19);
            if (c == 7)
                kind = 17;
            else if (c == 8)
                kind = 18;
            else
                kind = c;
            for (i = 0; i < limit; i++) {
                if (last < i)
                    last = i;
                if (list[i] == kind) {
                    found = 1;
                    i = limit;
                }
            }
        } while (found && tries-- > 0);
    if (found) {
        c = list[last];
        if (c == body->character)
            goto again;
    }
    for (i = 31; i > 0; i--)
        list[i] = list[i - 1];
    if (c == 7)
        kind = 17;
    else if (c == 8)
        kind = 18;
    else
        kind = c;
    *list = kind;
    return c;
}
