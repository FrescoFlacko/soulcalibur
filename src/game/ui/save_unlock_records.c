/* @unit 8c0e1160-8c0e21a0 -round=zero -speed */
#include "game/raw_access.h"
#include "game/save.h"

extern void opening_cast_store_saved(void);
extern void opening_cast_set_default(void);

int text_compare_initials(char *a, char *b)
{
    register int r = 0;
    char *p = a;
    char *q = b;
    char *end = a + 3;
    register char x, y;

    while (p < end) {
        x = *p++;
        y = *q++;
        if (x == ' ')
            x = 0;
        if (y == ' ')
            y = 0;
        if (x != y)
            r = 1;
    }
    return r;
}

void ranking_init_arcade(void)
{
    int list[21];
    int unused[21];
    int i;
    int *l;
    register int n;
    int *q;
    for (i = 0; i < 21; i++)
        unused[i] = 0;
    for (i = 0; i < 21; i++)
        list[i] = 0;
    l = &list[0];
    q = l;
    for (i = 0; i < 19; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *q = g_ranking_character_order[i];
            q++;
        }
        if (0) q = l; /* SHC regalloc barrier */
    }
    if (0) *(int *)q = 0; /* SHC regalloc barrier */
    for (i = 0; i < 19; i++) {
        g_save_records.arcade_ranking[i].score = 0x1D7BD000 + i * 0x1770000;
        g_save_records.arcade_ranking[i].id = l[i];
        n = l[i];
        strcpy(g_save_records.arcade_ranking[i].name, g_character_initials[n]);
    }

}

void ranking_init_time_attack(void)
{
    int list[21];
    int unused[21];
    int i;
    int *l;
    register int n;
    int *q;

    for (i = 0; i < 21; i++)
        unused[i] = 0;
    for (i = 0; i < 21; i++)
        list[i] = 0;
    l = &list[0];

    q = l;
    for (i = 0; i < 19; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *q = g_ranking_character_order[i];
            q++;
        }

    }

    for (i = 0; i < 21; i++) {
        g_save_records.time_attack_ranking[i].score = 0x1D7BD000 + i * 0x1770000;
        g_save_records.time_attack_ranking[i].id = l[i];
        n = l[i];
        strcpy(g_save_records.time_attack_ranking[i].name, g_character_initials[n]);

    }
}

int ranking_get_time_attack_time(int id)
{
    register int score = -1;
    unsigned int i;

    if (id <= 0 || id >= 21)
        return -1;
    for (i = 0; i < 19; i++) {
        if (g_save_records.time_attack_ranking[i].id == id) {
            score = g_save_records.time_attack_ranking[i].score;
            break;
        }
    }
    return score;
}

void ranking_init_survival(void)
{
    int list[21];
    int unused[21];
    int i;
    int *l;
    register int n;
    int *q;
    for (i = 0; i < 21; i++)
        unused[i] = 0;
    for (i = 0; i < 21; i++)
        list[i] = 0;
    l = &list[0];
    q = l;
    for (i = 0; i < 19; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *q = g_ranking_character_order[i];
            q++;
        }
        if (0) q = l; /* SHC regalloc barrier */
    }
    if (0) *(int *)q = 0; /* SHC regalloc barrier */
    for (i = 0; i < 19; i++) {
        g_save_records.survival_ranking[i].score = 3;
        g_save_records.survival_ranking[i].id = l[i];
        n = l[i];
        strcpy(g_save_records.survival_ranking[i].name, g_character_initials[n]);
    }
}

int ranking_get_survival_wins(int id)
{
    register int score = 0;
    unsigned int i;

    if (id <= 0 || id >= 21)
        return 0;
    for (i = 0; i < 19; i++) {
        if (g_save_records.survival_ranking[i].id == id) {
            score = g_save_records.survival_ranking[i].score;
            break;
        }
    }
    return score;
}

int ranking_get_extra_survival_wins(int id)
{
    register int score = 0;
    unsigned int i;

    if (id <= 0 || id >= 21)
        return 0;
    for (i = 0; i < 19; i++) {
        if (g_save_records.extra_survival_ranking[i].id == id) {
            score = g_save_records.extra_survival_ranking[i].score;
            break;
        }
    }
    return score;
}

void ranking_init_extra_survival(void)
{
    int list[21];
    int unused[21];
    int i;
    int *l;
    register int n;
    int *q;
    for (i = 0; i < 21; i++)
        unused[i] = 0;
    for (i = 0; i < 21; i++)
        list[i] = 0;
    l = &list[0];
    q = l;
    for (i = 0; i < 19; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *q = g_ranking_character_order[i];
            q++;
        }
        if (0) q = l; /* SHC regalloc barrier */
    }
    if (0) *(int *)q = 0; /* SHC regalloc barrier */
    for (i = 0; i < 19; i++) {
        g_save_records.extra_survival_ranking[i].score = 3;
        g_save_records.extra_survival_ranking[i].id = l[i];
        n = l[i];
        strcpy(g_save_records.extra_survival_ranking[i].name, g_character_initials[n]);
    }
}

extern int save_has_extra_costume(int n);

void save_init_use_counts(void)
{
    int i;

    for (i = 0; i < 21; i++) {
        if (i == 5 || i == 11 || i == 6 || i == 1 || i == 12 || i == 13 || i == 4 || i == 17 || i == 3 || i == 18)
            g_save_records.character_counts[i].use_count = 0;
        else
            g_save_records.character_counts[i].use_count = -1;
    }
}

void save_clear_battle_records(void)
{
    int i;

    for (i = 0; i < 21; i++)
        g_save_records.battle_records[i].wins = g_save_records.battle_records[i].losses = g_save_records.battle_records[i].draws = 0;
}

int save_clear_arcade_clear_count(int n)
{
    if (n < 1 || n >= 21)
        return 1;
    g_save_records.character_counts[n].arcade_clears = 0;
}

int save_add_arcade_clear(int n)
{
    if (n < 1 && n >= 21)
        return -1;
    g_save_records.character_counts[n].arcade_clears++;
}

void save_add_use_count(int n)
{
    if (n == 21) {
        g_save_records.extra_modes_unlocked |= 0x8000;
        return;
    }
    if (g_save_records.character_counts[n].use_count == -1)
        g_save_records.character_counts[n].use_count += 2;
    else
        g_save_records.character_counts[n].use_count++;
    g_save_records.character_counts[n].use_count = g_save_records.character_counts[n].use_count < 9999 ? g_save_records.character_counts[n].use_count : 9999;
}

int save_get_use_count(int n)
{
    if (n == 21) {
        if (g_save_records.extra_modes_unlocked & 0x8000)
            return 1;
        return -1;
    } else {
        if (n < 1 || n >= 21 || n == 10)
            return -100;
        return g_save_records.character_counts[n].use_count;
    }
}

void save_mark_exhibition_seen(int n)
{
    if (n >= 1 && n <= 21 && n != 10) {
        n = 1 << n;
        g_save_records.exhibitions_seen |= n;
    }
}

int save_is_exhibition_seen(int n)
{
    if (n >= 1 && n <= 21 && n != 10) {
        switch (n) {
        case 1: case 12: case 13: case 4: case 11:
            break;
        default:
            n = 1 << n;
            if ((g_save_records.exhibitions_seen & n) == 0)
                return -1;
        }
        return 1;
    }
    return -1;
}

int save_get_arcade_clear_count(int n)
{
    if (n < 1 || n >= 21 || n == 10)
        return -1;
    return g_save_records.character_counts[n].arcade_clears;
}

int save_count_cleared_characters(void)
{
    int i;
    int n = 0;

    for (i = 0; i < 21; i++) {
        if (save_get_arcade_clear_count(i) > 0)
            n++;
    }
    return n;
}

int save_unlock_stage(int n)
{
    if (n < 1 || n >= 27)
        return 0;
    n = 1 << n;
    g_save_records.stages_unlocked |= n;
    return 1;
}

int save_is_stage_unlocked(int n)
{
    if (n >= 1 && n < 27) {
        switch (n) {
        case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        case 10: case 11: case 15:
            return 1;
        default:
            n = 1 << n;
            if (g_save_records.stages_unlocked & n)
                return 1;
        }
    }
    return 0;
}

int save_mark_stage_seen(int n)
{
    if (n < 1 || n >= 27)
        return 0;
    n = 1 << n;
    g_save_records.stages_seen |= n;
    return 1;
}

int save_is_stage_seen(int n)
{
    if (n < 1 || n >= 27)
        return 1;
    switch (n) {
    case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 10: case 11: case 15:
        return 1;
    default:
        n = 1 << n;
        if (g_save_records.stages_seen & n)
            return 1;
    }
    return 0;
}

int save_unlock_extra_mode(int n)
{
    switch (n) {
    case 11:
        n = 1;
        break;
    case 13:
        n = 2;
        break;
    case 5:
        n = 4;
        break;
    case 15:
        n = 8;
        break;
    default:
        return 0;
    }
    g_save_records.extra_modes_unlocked |= n;
    return 1;
}

int save_is_extra_mode_unlocked(int n)
{
    switch (n) {
    case 11:
        n = 1;
        break;
    case 13:
        n = 2;
        break;
    case 5:
        n = 4;
        break;
    case 15:
        n = 8;
        break;
    default:
        return 1;
    }
    if (g_save_records.extra_modes_unlocked & n)
        return 1;
    return 0;
}

int save_mark_mode_seen(int n)
{
    n = 1 << n;
    g_save_records.modes_seen |= n;
    return 1;
}

int save_is_mode_seen(int n)
{
    n = 1 << n;
    if (g_save_records.modes_seen & n)
        return 1;
    return 0;
}

int save_unlock_extra_costume(int n)
{
    switch (n) {
    case 4:
        n = 1;
        break;
    case 6:
        n = 2;
        break;
    case 5:
        n = 4;
        break;
    case 13:
        n = 8;
        break;
    default:
        return 0;
    }
    g_save_records.items_unlocked |= n;
    return 1;
}

int save_has_extra_costume(int n)
{
    switch (n) {
    case 4:
    case 21:
        n = 1;
        break;
    case 6:
        n = 2;
        break;
    case 5:
        n = 4;
        break;
    case 13:
        n = 8;
        break;
    case 7:
        return 1;
    default:
        return 0;
    }
    if (g_save_records.items_unlocked & n)
        return 1;
    return 0;
}

void save_unlock_inferno(void)
{
    g_save_records.items_unlocked |= 16;
}

int save_is_inferno_unlocked(void)
{
    if (g_save_records.items_unlocked & 16)
        return 1;
    return 0;
}

void save_unlock_metal_mode(void)
{
    g_save_records.items_unlocked |= 32;
}

int save_is_metal_mode_unlocked(void)
{
    if (g_save_records.items_unlocked & 32)
        return 1;
    return 0;
}

void save_unlock_weapon_select(void)
{
    g_save_records.items_unlocked |= 64;
}

int save_is_weapon_select_unlocked(void)
{
    if (g_save_records.items_unlocked & 64)
        return 1;
    return 0;
}

void save_tick_play_time(void)
{
    if (g_save_records.play_time < 0x80BEFBC4)
        g_save_records.play_time++;
}

unsigned int save_get_play_time(void)
{
    return g_save_records.play_time;
}

void save_reset_records(void)
{
    int unused[21];
    int list[21];
    int i;
    int *q;
    register int j;

    for (i = 0; i < 21; i++)
        unused[i] = 0;
    for (i = 0; i < 21; i++)
        list[i] = 0;
    q = &list[0];
    for (i = 0; i < 19; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *q = g_ranking_character_order[i];
            q++;
        }
    }
    ranking_set_board(2);
    opening_cast_set_default();
    opening_cast_store_saved();
    g_save_records.cast_type = 0;
    ranking_init_arcade();
    ranking_init_time_attack();
    ranking_init_survival();
    ranking_init_extra_survival();
    for (j = 0; j < 21; j++)
        save_clear_arcade_clear_count(j);
    save_init_use_counts();
    g_save_records.extra_modes_unlocked = 0;
    g_save_records.stages_unlocked = 0;
    g_save_records.modes_seen = 0;
    g_save_records.items_unlocked = 0;
    g_save_records.stages_seen = 0;
    g_save_records.exhibitions_seen = 0;
    g_save_records.play_time = 0;
}
