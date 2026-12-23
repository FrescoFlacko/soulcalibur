/* @unit 8c0e21a0-8c0e2500 -round=zero -speed */
#include "game/save.h"

int ranking_find_rank(register int id, unsigned int score, int board)
{
    register int rank;
    register int n;
    register int i;
    RankEntry *list;
    RankEntry *e;
    register int key;
    key = id;
    rank = -1;
    n = character_count_unlocked();
    switch (board) {
    case 0:
        list = g_save_records.arcade_ranking;
        for (e = list, i = 0; i < n; i++, e++) {
            if (e->score > score) {
                rank = i;
                break;
            }
        }
        break;
    case 1:
        list = g_save_records.unk_108;
        for (e = list, i = 0; i < n; i++, e++) {
            if (e->score > score) {
                rank = i;
                break;
            }
        }
        break;
    case 3:
        list = g_save_records.survival_ranking;
        for (e = list, i = 0; i < n; i++, e++) {
            if (e->score < score) {
                rank = i;
                break;
            }
        }
        break;
    case 4:
        list = g_save_records.extra_survival_ranking;
        for (e = list, i = 0; i < n; i++, e++) {
            if (e->score < score) {
                rank = i;
                break;
            }
        }
        break;
    case 2:
        list = g_save_records.time_attack_ranking;
        for (e = list, i = 0; i < n; i++, e++) {
            if (e->score > score) {
                rank = i;
                break;
            }
        }
        break;
    default:
        return -1;
    }
    for (i = 0; i < rank; i++) {
        if (list->id == key)
            rank = -1;
        list++;
    }
    return rank;
}

int ranking_insert_score(char *name, int id, int score, int mode)
{
    RankEntry saved[21];
    CountPair pair[21];
    int unused[21];
    int list[21];
    register RankEntry *t;
    register RankEntry *e;
    RankEntry *g;
    CountPair *p3;
    RankEntry *s3;
    int i;
    register int ii;
    int found;
    register int n;
    register int desc;
    int *q;
    RankEntry *s;
    RankEntry *f;
    CountPair *p;
    register CountPair *b;
    int k;
    register int one;
    register char *(*cpy)(char *, char *);

    found = 0;
    for (i = 0; i < 21; i++)
        list[i] = 0;
    q = &list[0];
    for (i = 0; i < 19; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *q = g_ranking_character_order[i];
            q++;
        }
        if (0) *q = 0; /* SHC regalloc barrier */
    }
    if (0) *q = score; /* SHC regalloc barrier */
    if (0) *q = 0; /* SHC regalloc barrier */
    n = character_count_unlocked();
    one = 1;
    switch (mode) {
    case 0:
        t = g_save_records.arcade_ranking;
        desc = one;
        break;
    case 1:
        t = g_save_records.unk_108;
        desc = 0;
        break;
    case 3:
        t = g_save_records.survival_ranking;
        desc = 0;
        break;
    case 4:
        t = g_save_records.extra_survival_ranking;
        desc = 0;
        break;
    case 2:
        t = g_save_records.time_attack_ranking;
        desc = one;
        break;
    default:
        return -1;
    }
    f = t;
    cpy = strcpy;
    for (i = 0; i < n; i++) {
        if (f->id == id) {
            cpy(f->name, name);
            f->score = score;
            if (0) f->id = id; /* SHC regalloc barrier */
            f->id = id;
            found = one;
            break;
        }
        f++;
    }
    if (found == 0)
        return -1;
    e = t;
    s = saved;
    b = pair;
    p = b;
    for (ii = 0; ii < n; ii++) {
        k = ii;
        s->score = e->score;
        s->id = e->id;
        cpy(s->name, e->name);
        p->id = k;
        p->count = e->score;
        e++;
        s++;
        p++;
        if (0) *(int *)ii = ii; /* SHC regalloc barrier */
        if (0) b->id = b->count; /* SHC regalloc barrier */
        if (0) b->id = b->count; /* SHC regalloc barrier */
    }
    if (0) *(int *)ii = ii; /* SHC regalloc barrier */
    math_sort_int_pairs(b, n, desc);
    p3 = b;
    s3 = saved;
    for (ii = 0; ii < n; ii++) {
        g = &s3[p3->id];
        t[ii].id = g->id;
        t[ii].score = g->score;
        t[ii].unk_5 = g->unk_5;
        cpy(t[ii].name, g->name);
        p3++;
        if (0) s3->id = s3->score; /* SHC regalloc barrier */
        if (0) s3->id = s3->score; /* SHC regalloc barrier */
    }
    return 0;
}
