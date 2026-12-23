/* @unit 8c0e2500-8c0e2b60 -round=zero -speed */
#include "game/save.h"

extern char g_stats_table_over_msg[];
extern char g_stats_id_over_msg[];
extern char g_stats_character_use_debug_fmt[];
extern void debug_print_stub(char *fmt, ...);
extern void debug_log_stub(char *fmt, ...);

float math_ratio_clamped(unsigned int a, unsigned int b)
{
    float r;

    if (a > b)
        return 1.0f;
    if (b == 0)
        return 0.0f;
    r = (float)a / (float)b;
    return r;
}

int save_add_character_win(int id)
{
    if (id < 1 || id >= 21 || id == 10)
        return 1;
    g_save_records.battle_records[id].wins++;
    g_save_records.battle_records[id].wins = g_save_records.battle_records[id].wins < 9999 ? g_save_records.battle_records[id].wins : 9999;
    return 0;
}

int save_add_character_loss(int id)
{
    if (id < 1 || id >= 21 || id == 10)
        return 1;
    g_save_records.battle_records[id].losses++;
    g_save_records.battle_records[id].losses = g_save_records.battle_records[id].losses < 9999 ? g_save_records.battle_records[id].losses : 9999;
    return 0;
}

int save_add_character_draw(int id)
{
    if (id < 1 || id >= 21 || id == 10)
        return 1;
    g_save_records.battle_records[id].draws++;
    g_save_records.battle_records[id].draws = g_save_records.battle_records[id].draws < 9999 ? g_save_records.battle_records[id].draws : 9999;
    return 0;
}

/* Total uses recorded for a character, or -1 for one that is not in the ranking. */
int save_get_character_battle_count(int id)
{
    if (id < 1 || id >= 21 || id == 10)
        return -1;
    id = g_save_records.battle_records[id].wins + g_save_records.battle_records[id].losses + g_save_records.battle_records[id].draws;
    return id;
}

void stats_build_win_rates(void)
{
    int a[21];
    char list[24];
    RatePair pairs[21];
    int i;
    int n = 0;
    char *p;
    int id;
    int total;
    int win;
    int j;
    float rate;
    SaveState *s;
    RatePair *q;

    for (i = 0; i < 19; i++)
        a[i] = g_ranking_character_order[i];
    for (i = 0; i < 19; i++) {
        if (a[i] <= 0 || a[i] >= 21)
            debug_print_stub(g_stats_table_over_msg, a[i]);
        if (character_is_unlocked(g_ranking_character_order[i])) {
            list[n] = a[i];
            n++;
        }
    }
    q = pairs;
    p = list;
    j = 0;
    s = &g_save_records;
    for (; j < n; j++) {
        id = *p++;
        total = save_get_character_battle_count(id);
        win = s->battle_records[id].wins;
        if (win == 0 || total == 0)
            rate = 0.0f;
        else
            rate = (math_ratio_clamped(win, total) + 0.00005f) * 100.0f;
        q->id = id;
        q->rate = rate;
        q++;
        if (0) /* SHC regalloc barrier */
            q->id = id;
        if (0) /* SHC regalloc barrier */
            *(int *)id = id;
    }
    math_sort_float_pairs(pairs, n, 0);
    for (i = 0; i < n; i++) {
        g_character_stats.win_rates[i].id = pairs[i].id;
        g_character_stats.win_rates[i].rate = pairs[i].rate;
    }
}

void stats_get_win_rate_entry(RatePair *out, int i)
{
    out->id = g_character_stats.win_rates[i].id;
    out->rate = g_character_stats.win_rates[i].rate;
}

void stats_build_use_rates(void)
{
    CountPair pairs[21];
    int list[21];
    register int a[21];
    int i;
    int t0, t1;
    int u0;
    register int n = 0;
    int sum = 0;
    register int id;
    register int cnt;
    CountPair *r;
    int *p;
    CountPair *q;
    register int j;
    register int k;

    for (i = 0; i < 21; i++)
        a[i] = g_ranking_character_order[i];
    for (i = 0; i < 19; i++) {
        if (character_is_unlocked(g_ranking_character_order[i])) {
            list[n] = a[i];
            n++;
        }
    }
    j = 0;
    q = pairs;
    p = list;
    for (; j < n; j++) {
        id = *p++;
        if (id <= 0 || id >= 21)
            debug_log_stub(g_stats_id_over_msg, id);
        cnt = g_save_records.character_counts[id].use_count;
        if (0) /* SHC regalloc barrier */
            id = 21;
        q->id = id;
        if (cnt < 0)
            cnt = 0;
        q->count = cnt;
        sum += q->count;
        q++;
        if (0) { /* SHC regalloc barrier */
            t0 = q->id;
            *p = t0;
        }
        if (0) { /* SHC regalloc barrier */
            t1 = q->id;
            *p = t1;
        }
        if (0) /* SHC regalloc barrier */
            n = 100.0f;
    }
    math_sort_int_pairs(pairs, n, 0);
    if (0) /* SHC regalloc barrier */
        k = 1;
    for (k = 0; k < n; k++) {
        if (0) /* SHC regalloc barrier */
            q = pairs;
        r = &pairs[k];
        g_character_stats.use_rates[k].id = r->id;
        g_character_stats.use_rates[k].rate = (math_ratio_clamped(r->count, sum) + 0.00005f) * 100.0f;
        if (0) /* SHC regalloc barrier */
            debug_log_stub(g_stats_character_use_debug_fmt, g_character_stats.use_rates[k].id, g_character_stats.use_rates[k].rate);
    }
    if (0) { /* SHC regalloc barrier */
        u0 = n;
        *(int *)u0 = sum;
    }
}
