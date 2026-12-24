/* @unit 8c0e21a0-8c0e2500 -round=zero -speed */
/* Rankings: finds the rank of a score and enters it. */
#include "game/save.h"
#include "game/sc_ui_defs.h"

#define CHARACTER_LIMIT 21 /* character ids are 1 to 20 */
#define RANKING_ROWS 19

/* Returns the place, from 0, that a score would take on a board, or -1 if it is not ranked. Every character has
 * one place, so a score is not ranked either when the character already has a better one. In the survival modes
 * more wins are better; on the other boards less time is. */
int ranking_find_rank(register int id, unsigned int score, int board)
{
    register int rank;
    register int row_count;
    register int i;
    RankEntry *list;
    RankEntry *entry;
    register int character;
    character = id;
    rank = -1;
    row_count = character_count_unlocked();
    switch (board) {
    case SC_RANKING_ARCADE:
        list = g_save_records.arcade_ranking;
        for (entry = list, i = 0; i < row_count; i++, entry++) {
            if (entry->score > score) {
                rank = i;
                break;
            }
        }
        break;
    case SC_RANKING_UNUSED:
        list = g_save_records.unk_108;
        for (entry = list, i = 0; i < row_count; i++, entry++) {
            if (entry->score > score) {
                rank = i;
                break;
            }
        }
        break;
    case SC_RANKING_SURVIVAL:
        list = g_save_records.survival_ranking;
        for (entry = list, i = 0; i < row_count; i++, entry++) {
            if (entry->score < score) {
                rank = i;
                break;
            }
        }
        break;
    case SC_RANKING_EXTRA_SURVIVAL:
        list = g_save_records.extra_survival_ranking;
        for (entry = list, i = 0; i < row_count; i++, entry++) {
            if (entry->score < score) {
                rank = i;
                break;
            }
        }
        break;
    case SC_RANKING_TIME_ATTACK:
        list = g_save_records.time_attack_ranking;
        for (entry = list, i = 0; i < row_count; i++, entry++) {
            if (entry->score > score) {
                rank = i;
                break;
            }
        }
        break;
    default:
        return -1;
    }
    /* Does the character already have a place above this one? */
    for (i = 0; i < rank; i++) {
        if (list->id == character)
            rank = -1;
        list++;
    }
    return rank;
}

/* Puts a score on a board in place of the old one of the character, and sorts the board again. Returns 0, or -1 if
 * the character has no place on the board. The caller has checked with ranking_find_rank() that the score is
 * better. */
int ranking_insert_score(char *name, int id, int score, int mode)
{
    RankEntry saved[21];
    CountPair pair[21];
    int unused[21];
    int list[21];
    register RankEntry *table;
    register RankEntry *from;
    RankEntry *source;
    CountPair *order;
    RankEntry *copies;
    int i;
    register int row;
    int found;
    register int row_count;
    register int ascending;
    int *q;
    RankEntry *target;
    RankEntry *entry;
    CountPair *pair_out;
    register CountPair *pairs;
    int k;
    register int one;
    register char *(*cpy)(char *, char *);

    found = 0;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        list[i] = 0;
    q = &list[0];
    for (i = 0; i < RANKING_ROWS; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *q = g_ranking_character_order[i];
            q++;
        }
        if (0)
            *q = 0; /* SHC regalloc barrier */
    }
    if (0)
        *q = score; /* SHC regalloc barrier */
    if (0)
        *q = 0; /* SHC regalloc barrier */
    row_count = character_count_unlocked();
    one = 1;
    switch (mode) {
    case SC_RANKING_ARCADE:
        table = g_save_records.arcade_ranking;
        ascending = one;
        break;
    case SC_RANKING_UNUSED:
        table = g_save_records.unk_108;
        ascending = 0;
        break;
    case SC_RANKING_SURVIVAL:
        table = g_save_records.survival_ranking;
        ascending = 0;
        break;
    case SC_RANKING_EXTRA_SURVIVAL:
        table = g_save_records.extra_survival_ranking;
        ascending = 0;
        break;
    case SC_RANKING_TIME_ATTACK:
        table = g_save_records.time_attack_ranking;
        ascending = one;
        break;
    default:
        return -1;
    }
    entry = table;
    cpy = strcpy;
    for (i = 0; i < row_count; i++) {
        if (entry->id == id) {
            cpy(entry->name, name);
            entry->score = score;
            if (0)
                entry->id = id; /* SHC regalloc barrier */
            entry->id = id;
            found = one;
            break;
        }
        entry++;
    }
    if (found == 0)
        return -1;
    from = table;
    target = saved;
    pairs = pair;
    pair_out = pairs;
    for (row = 0; row < row_count; row++) {
        k = row;
        target->score = from->score;
        target->id = from->id;
        cpy(target->name, from->name);
        pair_out->id = k;
        pair_out->count = from->score;
        from++;
        target++;
        pair_out++;
        if (0)
            *(int *)row = row; /* SHC regalloc barrier */
        if (0)
            pairs->id = pairs->count; /* SHC regalloc barrier */
        if (0)
            pairs->id = pairs->count; /* SHC regalloc barrier */
    }
    /* Sort pairs of place and score, then put the rows in that order. */
    if (0)
        *(int *)row = row; /* SHC regalloc barrier */
    math_sort_int_pairs(pairs, row_count, ascending);
    order = pairs;
    copies = saved;
    for (row = 0; row < row_count; row++) {
        source = &copies[order->id];
        table[row].id = source->id;
        table[row].score = source->score;
        table[row].unk_5 = source->unk_5;
        cpy(table[row].name, source->name);
        order++;
        if (0)
            copies->id = copies->score; /* SHC regalloc barrier */
        if (0)
            copies->id = copies->score; /* SHC regalloc barrier */
    }
    return 0;
}
