/* @unit 8c0e2d00-8c0e2f00 @fill nop:00 -round=zero -speed */
/* Gives a new character a first entry in each ranking. */
#include "game/save.h"
#include "game/sc_ui_defs.h"

void ranking_add_character(int id)
{
    int found;
    int i;
    int last;
    int unlocked;

    if (id < 0 || id > 21 || id == SC_CHAR_ARTHUR)
        return;
    unlocked = character_count_unlocked();
    last = unlocked - 1;
    found = 0;
    for (i = 0; i < last; i++) {
        if (g_save_records.arcade_ranking[i].id == id)
            found = 1;
    }
    if (!found) {
        g_save_records.arcade_ranking[last].score = last * 0x1770000 + 0x1D7BD000;
        g_save_records.arcade_ranking[last].id = id;
        strcpy(g_save_records.arcade_ranking[last].name, g_character_initials[id]);
    }
    found = 0;
    for (i = 0; i < last; i++) {
        if (g_save_records.time_attack_ranking[i].id == id)
            found = 1;
    }
    if (!found) {
        g_save_records.time_attack_ranking[last].score = last * 0x1770000 + 0x1D7BD000;
        g_save_records.time_attack_ranking[last].id = id;
        strcpy(g_save_records.time_attack_ranking[last].name, g_character_initials[id]);
    }
    found = 0;
    for (i = 0; i < last; i++) {
        if (g_save_records.survival_ranking[i].id == id)
            found = 1;
    }
    if (!found) {
        g_save_records.survival_ranking[last].score = 3;
        g_save_records.survival_ranking[last].id = id;
        strcpy(g_save_records.survival_ranking[last].name, g_character_initials[id]);
    }
    found = 0;
    for (i = 0; i < last; i++) {
        if (g_save_records.extra_survival_ranking[i].id == id)
            found = 1;
    }
    if (!found) {
        g_save_records.extra_survival_ranking[last].score = 3;
        g_save_records.extra_survival_ranking[last].id = id;
        strcpy(g_save_records.extra_survival_ranking[last].name, g_character_initials[id]);
    }
}
