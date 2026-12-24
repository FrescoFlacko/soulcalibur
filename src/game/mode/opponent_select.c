/* @unit 8c094820-8c0957e0 @fill NOP:00 -round=zero -speed */
/* The order of opponents and stages, and Edge Master's borrowed style. */
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_00;
    char *name;
    char unk_08[108 - 8];
} FighterInfo;

typedef struct {
    char unk_000[0x118];
    int forced_boss_opponent;
    char unk_11C[0x1AC - 0x11C];
    int stage_id;
    unsigned int stage_base_index;
    unsigned int variant;
} StageState;

typedef struct Body Body;
struct Body {
    char unk_0000[0x5C0C];
    int side; /* 0x5C0C */
    char unk_5C10[0x5C14 - 0x5C10];
    int control_type;
    char unk_5C18[0x5C30 - 0x5C18];
    int character; /* 0x5C30 */
    char unk_5C34[0x5C38 - 0x5C34];
    int costume; /* 0x5C38 */
    char unk_5C3C[0x5CC4 - 0x5C3C];
    int move_family; /* 0x5CC4 */
    int announcer_character;
    char unk_5CCC[0x5D38 - 0x5CCC];
    Body *opponent; /* 0x5D38 */
    char unk_5D3C[0x5D44 - 0x5D3C];
    int weapon_variant;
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
extern signed char g_opponent_order[]; /* fighter shown at each place, negative when hidden */
extern FighterInfo g_character_info_table[];
extern short g_opponent_last_number;
extern short g_opponent_last_fighter;
extern short g_opponent_last_costume;
extern char g_stage_variant_error_msg[], g_opponent_locked_status_fmt[],
    g_opponent_locked_warning_fmt[], g_edgemaster_style_debug_fmt[];
extern signed char g_recent_random_stages[];
extern signed char g_opponent_preferred_places[];
extern unsigned int g_opponent_random_seed;
extern unsigned char g_opponent_recent_styles[2][32];
extern signed char g_character_info_home_stage[][40];
extern int g_forced_boss_opponent;
extern StageState g_match;

/* Characters 1 to 20 can be opponents; the order has room for 32. */
#define OPPONENTS_END 21
#define ORDER_SIZE 32
#define ORDER_LAST 31
#define STAGES_END 19

/* Number of fighters that can be chosen. */
int opponent_count_released(int plain)
{
    int count = 0;
    int i;

    for (i = 1; i < OPPONENTS_END; i++) {
        if (!(plain && (i == SC_CHAR_EDGE_MASTER || i == SC_CHAR_INFERNO)))
            if (character_is_unlocked_for_ai(i))
                count++;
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

    for (i = 1; i < ORDER_SIZE; i++)
        if (character_is_unlocked_for_ai(i)) {
            count++;
            *next++ = i;
        }
    if (position >= count)
        return 0;
    debug_log_stub(g_opponent_released_debug_fmt, position, list[position]);
    return list[position];
}

/* The debug table: eight numbers in a row. */
#define TABLE_COLUMN_MASK 7
#define TABLE_ROW 8
#define TABLE_CELL_WIDTH 3
#define TABLE_TOP 5

/* Prints the table of fighters. */
void opponent_debug_print_table(void)
{
    int i;
    int character;
    int color;

    for (i = 0; i < ORDER_SIZE; i++) {
        debug_text_print_stub(
            g_opponent_debug_cell_fmt, (i & TABLE_COLUMN_MASK) * TABLE_CELL_WIDTH + 1,
            i / TABLE_ROW + TABLE_TOP, character < 0 ? 2 : 0, character = g_opponent_order[i]);
        if (i > 0) {
            debug_text_print_stub(g_opponent_debug_name_left_fmt, i,
                                  1 - (character_is_unlocked_for_ai(i) != 0),
                                  g_character_info_table[i].name);
            character = g_opponent_order[i];
            color = 0;
            if (character < 0) {
                character = -character;
                color = 2;
            }
            if (!character_is_unlocked_for_ai(character))
                color = 1;
            debug_text_print_stub(g_opponent_debug_name_right_fmt, i, color,
                                  g_character_info_table[character].name);
        }
    }
    debug_text_print_stub(g_opponent_debug_summary_fmt, g_opponent_last_number,
                          g_opponent_last_fighter, g_opponent_last_costume,
                          opponent_count_released(2));
}

/* A shift register of 32 bits. */
#define LOW_HALF 0xFFFF
#define HALF_BITS 16
#define SEED_BYTE 0xFF
#define SEED_BYTE_BITS 8
#define SEED_BITS 7
#define STAGE_TRIES 32
#define STAGE_HISTORY 8
#define STAGE_HISTORY_LAST 7
#define STAGE_WITH_VARIANTS 3
#define RAND_LOW_BITS 4
#define VARIANT_SHIFT 16
#define IGNORE_PLACES (-99)
#define TRIES_FOR_PLACE 5
#define TRIES 3
#define PLACE_IS_FIXED 128
#define SEED_START 0x9C005E71
#define SHUFFLE_MASK 0xFF
#define RIVAL_NUMBER 6
#define INFERNO_NUMBER 7
#define SAME_COSTUME_CHANCE 0x4000U
#define WEAPON_VARIANT_START 3
#define RECENT_SHARE 0.75f
#define WARM_UP_MASK 63
#define STYLE_TRIES 4

/* Next number of a 16 bit shift register; the upper half of the seed holds its feedback. */
unsigned int opponent_shift_random(unsigned int *seed)
{
    int steps;
    unsigned int high;
    unsigned int low;

    high = *seed;
    low = high & LOW_HALF;
    high >>= HALF_BITS;
    steps = ((low >> SEED_BYTE_BITS) ^ (low & SEED_BYTE)) & SEED_BITS;

    for (; steps > 0; steps--) {
        if (low & 1)
            low = (low >> 1) ^ high;
        else
            low >>= 1;
    }
    *seed = (high << HALF_BITS) | low;
    return low;
}

/* Number of stages that can be chosen. */
int stage_count_released(void)
{
    int count = 0;
    int i;

    for (i = 1; i < STAGES_END; i++)
        if (stage_is_unlocked(stage_get_variant_id(i, 0)))
            count++;
    return count;
}

/* The stage at a position among those that can be chosen; 0 past the end. */
unsigned int stage_get_released(unsigned int position)
{
    unsigned int list[19];
    unsigned int count = 0;
    unsigned int *next = list;
    unsigned int i;

    for (i = 1; i < STAGES_END; i++)
        if (stage_is_unlocked(stage_get_variant_id(i, 0))) {
            *next++ = i;
            count++;
        }
    if (position >= count)
        return 0;
    return list[position];
}

unsigned int stage_pick_random_released(void)
{
    unsigned int released = stage_count_released();
    int tries = STAGE_TRIES;
    int dup;
    unsigned int stage;
    unsigned int i;
    signed char *p;
    unsigned int mask, var;
    StageState *state = &g_match;

    do {
        dup = 0;
        stage = stage_get_released(rand_lfsr() % released);
        for (i = 0; i < STAGE_HISTORY; i++) {
            if (state->stage_base_index == stage ||
                (unsigned int)(int)g_recent_random_stages[i] == stage) {
                dup = 1;
                i = STAGE_HISTORY;
            }
        }
        tries--;
    } while (dup && tries > 0);

    for (i = 0; i < STAGE_HISTORY_LAST; i++)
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
    case STAGE_WITH_VARIANTS:
        var = (syTmrGenGetCount() + (rand() >> RAND_LOW_BITS)) & 1;
        break;
    default:
        debug_log_stub(g_stage_variant_error_msg);
        break;
    }
    state->variant = var;
    state->stage_base_index = stage;
    state->stage_id = stage_get_variant_id(stage, var);
    while (0) {
        var = stage_get_variant_id(1, var);
    } /* SHC regalloc barrier */
    return (var << VARIANT_SHIFT) | stage;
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
    int pick, index, old, shown, wild, character, partner, who, stage;
    unsigned int seed;
    signed char *p, *found;
    Body *opponent;

again:
    stage = 0;
    opponent = body->opponent;
    who = body->character;
    seed = g_opponent_random_seed;
    if (number < 0) {
        int order[32];
        int i, place, count, last, k, usable, tries, fixed, want;
        int last1, last2;
        int *place_left, *end;
        signed char *head, *tab;

        tab = (head = g_opponent_order) + 1;
        partner = character_get_rival(who);
        if (0) /* SHC regalloc barrier */
            head++;
        for (i = 0; i < ORDER_SIZE; i++) {
            g_opponent_order[i] = 0;
            order[i] = i;
        }
        count = last = opponent_count_released(2);
        *head = count;
        last -= 2;
        character = rand_lfsr() % ORDER_SIZE;
        end = &order[ORDER_LAST];
        last1 = last - 1;
        last2 = last - 2;
        for (k = ORDER_LAST; k; k--) {
            usable = character_is_unlocked_for_ai(character);
            if (0) /* SHC regalloc barrier */
                character = g_forced_boss_opponent;
            if (character == SC_CHAR_CERVANTES)
                usable = 0;
            if (character != 0 && usable != 0) {
                want = g_opponent_preferred_places[character];
                if (number == IGNORE_PLACES)
                    want = -1;
                if (character == partner) {
                    want = last;
                    tries = TRIES_FOR_PLACE;
                } else if (character == 19) {
                    want = last1;
                    tries = TRIES_FOR_PLACE;
                } else if (character == who) {
                    want = last2;
                    tries = TRIES_FOR_PLACE;
                } else
                    tries = TRIES;
                fixed = want & PLACE_IS_FIXED;
                do {
                    i = rand_lfsr() % count;
                    place = order[i];
                    if (fixed || abs(place - want) <= 1)
                        break;
                } while (--tries > 0);
                for (place_left = &order[i]; place_left < end; place_left++)
                    *place_left = place_left[1];
                *(tab + place) = character;
                --count;
                if (0) { /* SHC regalloc barrier */
                    character = i;
                    last2 = character;
                }
            }
            if (++character >= ORDER_SIZE) {
                character = 1;
                continue;
            }
        }
        g_opponent_last_number = -1;
        g_opponent_last_fighter = 0;
        g_opponent_last_costume = -1;
        g_opponent_random_seed = SEED_START;
        for (i = syTmrGenGetCount() & SHUFFLE_MASK; i > 0; i--)
            opponent_shift_random(&g_opponent_random_seed);
        return 0;
    } else {
        partner = character_get_rival(who);
        p = g_opponent_order + 1;
        found = 0;
        for (; *p < 0 || *p == who || *p == partner || *p == SC_CHAR_INFERNO; p++)
            ;
        old = g_opponent_last_fighter;
        if (old && *p != old && old != who && old != partner && old != SC_CHAR_INFERNO) {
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
                    while (*p < 0 || *p == who || *p == partner || *p == SC_CHAR_INFERNO);
            }
            g_opponent_last_number = number;
            changed = 1;
        }
        character = *p;
        wild = g_forced_boss_opponent;
        if (wild == 1) {
            g_forced_boss_opponent = -1;
            character = *p = SC_CHAR_CERVANTES;
        }
        if (number == RIVAL_NUMBER) {
            character = character_get_rival(who);
            stage = character_get_rival_stage(who);
        } else if (number == INFERNO_NUMBER)
            character = SC_CHAR_INFERNO;
        else if (character == who || (!character_is_unlocked_for_ai(character) &&
                                      !(character == SC_CHAR_CERVANTES && wild))) {
            char text[64];

            sprintf(text, g_opponent_locked_status_fmt, character, who,
                    character_is_unlocked_for_ai(character));
            debug_log_stub(g_opponent_locked_warning_fmt, character,
                           character_is_unlocked_for_ai(character));
            opponent_select_next(body, -1);
            goto again;
        }
        g_opponent_last_fighter = character;
        opponent->character = character;
        while (0) { /* SHC regalloc barrier */
            opponent = opponent->opponent;
        }
        if (changed) {
            while (0) { /* SHC regalloc barrier */
                body++;
            }
            if (character != body->character) {
                if ((short)opponent_shift_random(&seed) < SAME_COSTUME_CHANCE) {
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
            if (character == SC_CHAR_INFERNO)
                opponent->costume = 0;
            g_opponent_last_costume = opponent->costume;
        } else {
            if (g_opponent_last_costume >= 2)
                g_opponent_last_costume = 1;
            opponent->costume = g_opponent_last_costume;
        }
        if (opponent->control_type) {
            if (character == SC_CHAR_EDGE_MASTER)
                opponent->weapon_variant = WEAPON_VARIANT_START;
            else if (character == SC_CHAR_INFERNO)
                opponent->weapon_variant = 0;
            else {
                opponent->weapon_variant = opponent->costume;
                if (opponent->weapon_variant == 2)
                    opponent->weapon_variant = 0;
            }
        }
        shown = character;
        index = character;
        if (shown != SC_CHAR_INFERNO && !character_is_unlocked_for_ai(character))
            shown = 0;
        opponent->announcer_character = shown;
        if (!stage)
            stage = g_character_info_home_stage[index][0];
        g_match.stage_id = stage;
        stage_find_variant_slot();
        if (moved)
            g_opponent_random_seed = seed;
        return character;
    }
}

/* Forgets the fighters chosen lately by either side. */
void opponent_clear_style_history(void)
{
    int i, j;

    for (i = 0; i < 2; i++)
        for (j = 0; j < ORDER_SIZE; j++)
            g_opponent_recent_styles[i][j] = 0;
}

/* A random fighter that was not chosen lately. */
unsigned int edgemaster_pick_style(Body *body)
{
    char unused[64];
    int limit = opponent_count_released(1) * RECENT_SHARE;
    int count = opponent_count_released(0);
    int warm_up, i, last, tries, found, kind;
    unsigned int pick;
    unsigned char *list;

    if (limit > ORDER_SIZE)
        limit = ORDER_SIZE;
    warm_up = syTmrGenGetCount() + syTmrGetCount() & WARM_UP_MASK;
    for (; warm_up > 0; warm_up--)
        rand_lfsr();
    debug_log_stub(g_edgemaster_style_debug_fmt, limit);
again:
    tries = STYLE_TRIES;
    last = -1;
    list = g_opponent_recent_styles[body->side];
    do {
        found = 0;
        do
            pick = opponent_get_released_character(
                (rand() + (rand_lfsr() >> 8) ^ syTmrGenGetCount()) % count);
        while (pick == SC_CHAR_EDGE_MASTER || pick == SC_CHAR_INFERNO);
        if (pick == SC_CHAR_SIEGFRIED)
            kind = SC_CHAR_NIGHTMARE;
        else if (pick == SC_CHAR_ROCK)
            kind = SC_CHAR_ASTAROTH;
        else
            kind = pick;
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
        pick = list[last];
        if (pick == body->move_family)
            goto again;
    }
    for (i = ORDER_LAST; i > 0; i--)
        list[i] = list[i - 1];
    if (pick == SC_CHAR_SIEGFRIED)
        kind = SC_CHAR_NIGHTMARE;
    else if (pick == SC_CHAR_ROCK)
        kind = SC_CHAR_ASTAROTH;
    else
        kind = pick;
    *list = kind;
    return pick;
}
