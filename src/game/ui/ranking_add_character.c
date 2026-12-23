/* @unit 8c0e2d00-8c0e2f00 @fill nop:00 -round=zero -speed */
#include "game/save.h"

void ranking_add_character(int id)
{
    int found;
    int i;
    int n;
    int m;

    if (id < 0 || id > 21 || id == 10)
        return;
    m = character_count_unlocked();
    n = m - 1;
    found = 0;
    for (i = 0; i < n; i++) {
        if (g_save_records.arcade_ranking[i].id == id)
            found = 1;
    }
    if (!found) {
        g_save_records.arcade_ranking[n].score = n * 0x1770000 + 0x1D7BD000;
        g_save_records.arcade_ranking[n].id = id;
        strcpy(g_save_records.arcade_ranking[n].name, g_character_initials[id]);
    }
    found = 0;
    for (i = 0; i < n; i++) {
        if (g_save_records.time_attack_ranking[i].id == id)
            found = 1;
    }
    if (!found) {
        g_save_records.time_attack_ranking[n].score = n * 0x1770000 + 0x1D7BD000;
        g_save_records.time_attack_ranking[n].id = id;
        strcpy(g_save_records.time_attack_ranking[n].name, g_character_initials[id]);
    }
    found = 0;
    for (i = 0; i < n; i++) {
        if (g_save_records.survival_ranking[i].id == id)
            found = 1;
    }
    if (!found) {
        g_save_records.survival_ranking[n].score = 3;
        g_save_records.survival_ranking[n].id = id;
        strcpy(g_save_records.survival_ranking[n].name, g_character_initials[id]);
    }
    found = 0;
    for (i = 0; i < n; i++) {
        if (g_save_records.extra_survival_ranking[i].id == id)
            found = 1;
    }
    if (!found) {
        g_save_records.extra_survival_ranking[n].score = 3;
        g_save_records.extra_survival_ranking[n].id = id;
        strcpy(g_save_records.extra_survival_ranking[n].name, g_character_initials[id]);
    }
}
