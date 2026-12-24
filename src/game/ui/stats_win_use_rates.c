/* @unit 8c0e2500-8c0e2b60 -round=zero -speed */
/* Win and use rates of the characters, from the saved counts. */
#include "game/save.h"
#include "game/sc_ui_defs.h"

#define CHARACTER_LIMIT 21 /* character ids are 1 to 20 */
#define RANKING_ROWS 19

extern char g_stats_table_over_msg[];
extern char g_stats_id_over_msg[];
extern char g_stats_character_use_debug_fmt[];
extern void debug_print_stub(char *fmt, ...);
extern void debug_log_stub(char *fmt, ...);

float math_ratio_clamped(unsigned int part, unsigned int whole)
{
    float ratio;

    if (part > whole)
        return 1.0f;
    if (whole == 0)
        return 0.0f;
    ratio = (float)part / (float)whole;
    return ratio;
}

int save_add_character_win(int id)
{
    if (id < 1 || id >= CHARACTER_LIMIT || id == SC_CHAR_ARTHUR)
        return 1;
    g_save_records.battle_records[id].wins++;
    g_save_records.battle_records[id].wins = g_save_records.battle_records[id].wins < SC_RECORD_MAX
                                                 ? g_save_records.battle_records[id].wins
                                                 : SC_RECORD_MAX;
    return 0;
}

int save_add_character_loss(int id)
{
    if (id < 1 || id >= CHARACTER_LIMIT || id == SC_CHAR_ARTHUR)
        return 1;
    g_save_records.battle_records[id].losses++;
    g_save_records.battle_records[id].losses =
        g_save_records.battle_records[id].losses < SC_RECORD_MAX
            ? g_save_records.battle_records[id].losses
            : SC_RECORD_MAX;
    return 0;
}

int save_add_character_draw(int id)
{
    if (id < 1 || id >= CHARACTER_LIMIT || id == SC_CHAR_ARTHUR)
        return 1;
    g_save_records.battle_records[id].draws++;
    g_save_records.battle_records[id].draws =
        g_save_records.battle_records[id].draws < SC_RECORD_MAX
            ? g_save_records.battle_records[id].draws
            : SC_RECORD_MAX;
    return 0;
}

/* Total uses recorded for a character, or -1 for one that is not in the ranking. */
int save_get_character_battle_count(int id)
{
    if (id < 1 || id >= CHARACTER_LIMIT || id == SC_CHAR_ARTHUR)
        return -1;
    id = g_save_records.battle_records[id].wins + g_save_records.battle_records[id].losses +
         g_save_records.battle_records[id].draws;
    return id;
}

void stats_build_win_rates(void)
{
    int ranked[21];
    char list[24];
    RatePair pairs[21];
    int i;
    int count = 0;
    char *next_id;
    int id;
    int total;
    int win;
    int j;
    float rate;
    SaveState *save_state;
    RatePair *rate_pair;

    for (i = 0; i < RANKING_ROWS; i++)
        ranked[i] = g_ranking_character_order[i];
    for (i = 0; i < RANKING_ROWS; i++) {
        if (ranked[i] <= 0 || ranked[i] >= CHARACTER_LIMIT)
            debug_print_stub(g_stats_table_over_msg, ranked[i]);
        if (character_is_unlocked(g_ranking_character_order[i])) {
            list[count] = ranked[i];
            count++;
        }
    }
    rate_pair = pairs;
    next_id = list;
    j = 0;
    save_state = &g_save_records;
    for (; j < count; j++) {
        id = *next_id++;
        total = save_get_character_battle_count(id);
        win = save_state->battle_records[id].wins;
        if (win == 0 || total == 0)
            rate = 0.0f;
        else
            rate = (math_ratio_clamped(win, total) + 0.00005f) * 100.0f;
        rate_pair->id = id;
        rate_pair->rate = rate;
        rate_pair++;
        if (0) /* SHC regalloc barrier */
            rate_pair->id = id;
        if (0) /* SHC regalloc barrier */
            *(int *)id = id;
    }
    math_sort_float_pairs(pairs, count, 0);
    for (i = 0; i < count; i++) {
        g_character_stats.win_rates[i].id = pairs[i].id;
        g_character_stats.win_rates[i].rate = pairs[i].rate;
    }
}

void stats_get_win_rate_entry(RatePair *out, int i)
{
    out->id = g_character_stats.win_rates[i].id;
    out->rate = g_character_stats.win_rates[i].rate;
}

/* Builds the list of characters by how often they were used, with the share of each in percent. */
void stats_build_use_rates(void)
{
    CountPair pairs[21];
    int unlocked[21];
    register int order[21];
    int i;
    int first_id, second_id;
    int list_end;
    register int unlocked_count = 0;
    int sum = 0;
    register int id;
    register int count;
    CountPair *sorted;
    int *next_id;
    CountPair *pair;
    register int j;
    register int k;

    for (i = 0; i < CHARACTER_LIMIT; i++)
        order[i] = g_ranking_character_order[i];
    for (i = 0; i < RANKING_ROWS; i++) {
        if (character_is_unlocked(g_ranking_character_order[i])) {
            unlocked[unlocked_count] = order[i];
            unlocked_count++;
        }
    }
    j = 0;
    pair = pairs;
    next_id = unlocked;
    for (; j < unlocked_count; j++) {
        id = *next_id++;
        if (id <= 0 || id >= CHARACTER_LIMIT)
            debug_log_stub(g_stats_id_over_msg, id);
        count = g_save_records.character_counts[id].use_count;
        if (0) /* SHC regalloc barrier */
            id = 21;
        pair->id = id;
        if (count < 0)
            count = 0;
        pair->count = count;
        sum += pair->count;
        pair++;
        if (0) { /* SHC regalloc barrier */
            first_id = pair->id;
            *next_id = first_id;
        }
        if (0) { /* SHC regalloc barrier */
            second_id = pair->id;
            *next_id = second_id;
        }
        if (0) /* SHC regalloc barrier */
            unlocked_count = 100.0f;
    }
    math_sort_int_pairs(pairs, unlocked_count, 0);
    if (0) /* SHC regalloc barrier */
        k = 1;
    for (k = 0; k < unlocked_count; k++) {
        if (0) /* SHC regalloc barrier */
            pair = pairs;
        sorted = &pairs[k];
        g_character_stats.use_rates[k].id = sorted->id;
        g_character_stats.use_rates[k].rate =
            (math_ratio_clamped(sorted->count, sum) + 0.00005f) * 100.0f;
        if (0) /* SHC regalloc barrier */
            debug_log_stub(g_stats_character_use_debug_fmt, g_character_stats.use_rates[k].id,
                           g_character_stats.use_rates[k].rate);
    }
    if (0) { /* SHC regalloc barrier */
        list_end = unlocked_count;
        *(int *)list_end = sum;
    }
}
