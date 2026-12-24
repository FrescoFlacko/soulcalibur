/* @unit 8c0e1160-8c0e21a0 -round=zero -speed */
/* Saved records: rankings, use counts, clears, and what they unlock. */
#include "game/raw_access.h"
#include "game/save.h"
#include "game/sc_ui_defs.h"

#define CHARACTER_LIMIT 21 /* character ids are 1 to 20 */
#define RANKING_ROWS 19
#define EMPTY_SCORE_TIME 0x1D7BD000 /* time of the last place of a new table */
#define EMPTY_SCORE_STEP 0x1770000 /* how much slower each row is */
#define EMPTY_SCORE_WINS 3
#define STAGE_LIMIT 27
#define COUNTS_USABLE 0x8000 /* flag: use counts are being kept */
#define MAX_PLAY_FRAMES 0x80BEFBC4 /* 9999 hours, 59 minutes and 59 seconds */
#define INFERNO_UNLOCKED 16
#define METAL_MODE_UNLOCKED 32
#define WEAPON_SELECT_UNLOCKED 64
#define NAME_LENGTH 3

extern void opening_cast_store_saved(void);
extern void opening_cast_set_default(void);

int text_compare_initials(char *first, char *second)
{
    register int result = 0;
    char *letter1 = first;
    char *letter2 = second;
    char *end = first + NAME_LENGTH;
    register char x, y;

    while (letter1 < end) {
        x = *letter1++;
        y = *letter2++;
        if (x == ' ')
            x = 0;
        if (y == ' ')
            y = 0;
        if (x != y)
            result = 1;
    }
    return result;
}

void ranking_init_arcade(void)
{
    int list[21];
    int unused[21];
    int i;
    int *order;
    register int id;
    int *slot;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        unused[i] = 0;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        list[i] = 0;
    order = &list[0];
    slot = order;
    for (i = 0; i < RANKING_ROWS; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *slot = g_ranking_character_order[i];
            slot++;
        }
        if (0)
            slot = order; /* SHC regalloc barrier */
    }
    if (0)
        *(int *)slot = 0; /* SHC regalloc barrier */
    for (i = 0; i < RANKING_ROWS; i++) {
        g_save_records.arcade_ranking[i].score = EMPTY_SCORE_TIME + i * EMPTY_SCORE_STEP;
        g_save_records.arcade_ranking[i].id = order[i];
        id = order[i];
        strcpy(g_save_records.arcade_ranking[i].name, g_character_initials[id]);
    }
}

void ranking_init_time_attack(void)
{
    int list[21];
    int unused[21];
    int i;
    int *order;
    register int id;
    int *slot;

    for (i = 0; i < CHARACTER_LIMIT; i++)
        unused[i] = 0;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        list[i] = 0;
    order = &list[0];

    slot = order;
    for (i = 0; i < RANKING_ROWS; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *slot = g_ranking_character_order[i];
            slot++;
        }
    }

    for (i = 0; i < CHARACTER_LIMIT; i++) {
        g_save_records.time_attack_ranking[i].score = EMPTY_SCORE_TIME + i * EMPTY_SCORE_STEP;
        g_save_records.time_attack_ranking[i].id = order[i];
        id = order[i];
        strcpy(g_save_records.time_attack_ranking[i].name, g_character_initials[id]);
    }
}

int ranking_get_time_attack_time(int id)
{
    register int score = -1;
    unsigned int i;

    if (id <= 0 || id >= CHARACTER_LIMIT)
        return -1;
    for (i = 0; i < RANKING_ROWS; i++) {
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
    int *order;
    register int id;
    int *slot;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        unused[i] = 0;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        list[i] = 0;
    order = &list[0];
    slot = order;
    for (i = 0; i < RANKING_ROWS; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *slot = g_ranking_character_order[i];
            slot++;
        }
        if (0)
            slot = order; /* SHC regalloc barrier */
    }
    if (0)
        *(int *)slot = 0; /* SHC regalloc barrier */
    for (i = 0; i < RANKING_ROWS; i++) {
        g_save_records.survival_ranking[i].score = EMPTY_SCORE_WINS;
        g_save_records.survival_ranking[i].id = order[i];
        id = order[i];
        strcpy(g_save_records.survival_ranking[i].name, g_character_initials[id]);
    }
}

int ranking_get_survival_wins(int id)
{
    register int score = 0;
    unsigned int i;

    if (id <= 0 || id >= CHARACTER_LIMIT)
        return 0;
    for (i = 0; i < RANKING_ROWS; i++) {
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

    if (id <= 0 || id >= CHARACTER_LIMIT)
        return 0;
    for (i = 0; i < RANKING_ROWS; i++) {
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
    int *order;
    register int id;
    int *slot;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        unused[i] = 0;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        list[i] = 0;
    order = &list[0];
    slot = order;
    for (i = 0; i < RANKING_ROWS; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *slot = g_ranking_character_order[i];
            slot++;
        }
        if (0)
            slot = order; /* SHC regalloc barrier */
    }
    if (0)
        *(int *)slot = 0; /* SHC regalloc barrier */
    for (i = 0; i < RANKING_ROWS; i++) {
        g_save_records.extra_survival_ranking[i].score = EMPTY_SCORE_WINS;
        g_save_records.extra_survival_ranking[i].id = order[i];
        id = order[i];
        strcpy(g_save_records.extra_survival_ranking[i].name, g_character_initials[id]);
    }
}

extern int save_has_extra_costume(int n);

void save_init_use_counts(void)
{
    int i;

    for (i = 0; i < CHARACTER_LIMIT; i++) {
        if (i == SC_CHAR_VOLDO || i == SC_CHAR_IVY || i == SC_CHAR_SOPHITIA ||
            i == SC_CHAR_MITSURUGI || i == SC_CHAR_KILIK || i == SC_CHAR_XIANGHUA ||
            i == SC_CHAR_MAXI || i == SC_CHAR_NIGHTMARE || i == SC_CHAR_TAKI ||
            i == SC_CHAR_ASTAROTH)
            g_save_records.character_counts[i].use_count = 0;
        else
            g_save_records.character_counts[i].use_count = -1;
    }
}

void save_clear_battle_records(void)
{
    int i;

    for (i = 0; i < CHARACTER_LIMIT; i++)
        g_save_records.battle_records[i].wins = g_save_records.battle_records[i].losses =
            g_save_records.battle_records[i].draws = 0;
}

int save_clear_arcade_clear_count(int id)
{
    if (id < 1 || id >= CHARACTER_LIMIT)
        return 1;
    g_save_records.character_counts[id].arcade_clears = 0;
}

int save_add_arcade_clear(int id)
{
    if (id < 1 && id >= CHARACTER_LIMIT)
        return -1;
    g_save_records.character_counts[id].arcade_clears++;
}

void save_add_use_count(int id)
{
    if (id == SC_CHAR_MAXI_TWO_NUNCHAKU) {
        g_save_records.extra_modes_unlocked |= COUNTS_USABLE;
        return;
    }
    if (g_save_records.character_counts[id].use_count == -1)
        g_save_records.character_counts[id].use_count += 2;
    else
        g_save_records.character_counts[id].use_count++;
    g_save_records.character_counts[id].use_count =
        g_save_records.character_counts[id].use_count < SC_RECORD_MAX
            ? g_save_records.character_counts[id].use_count
            : SC_RECORD_MAX;
}

int save_get_use_count(int id)
{
    if (id == SC_CHAR_MAXI_TWO_NUNCHAKU) {
        if (g_save_records.extra_modes_unlocked & COUNTS_USABLE)
            return 1;
        return -1;
    } else {
        if (id < 1 || id >= CHARACTER_LIMIT || id == SC_CHAR_ARTHUR)
            return -100;
        return g_save_records.character_counts[id].use_count;
    }
}

void save_mark_exhibition_seen(int id)
{
    if (id >= 1 && id <= CHARACTER_LIMIT && id != SC_CHAR_ARTHUR) {
        id = 1 << id;
        g_save_records.exhibitions_seen |= id;
    }
}

int save_is_exhibition_seen(int id)
{
    if (id >= 1 && id <= CHARACTER_LIMIT && id != SC_CHAR_ARTHUR) {
        switch (id) {
        case SC_CHAR_MITSURUGI:
        case SC_CHAR_KILIK:
        case SC_CHAR_XIANGHUA:
        case SC_CHAR_MAXI:
        case SC_CHAR_IVY:
            break;
        default:
            id = 1 << id;
            if ((g_save_records.exhibitions_seen & id) == 0)
                return -1;
        }
        return 1;
    }
    return -1;
}

int save_get_arcade_clear_count(int id)
{
    if (id < 1 || id >= CHARACTER_LIMIT || id == SC_CHAR_ARTHUR)
        return -1;
    return g_save_records.character_counts[id].arcade_clears;
}

int save_count_cleared_characters(void)
{
    int i;
    int count = 0;

    for (i = 0; i < CHARACTER_LIMIT; i++) {
        if (save_get_arcade_clear_count(i) > 0)
            count++;
    }
    return count;
}

int save_unlock_stage(int stage)
{
    if (stage < 1 || stage >= STAGE_LIMIT)
        return 0;
    stage = 1 << stage;
    g_save_records.stages_unlocked |= stage;
    return 1;
}

int save_is_stage_unlocked(int stage)
{
    if (stage >= 1 && stage < STAGE_LIMIT) {
        switch (stage) {
        case SC_STAGE_TAKAMATSU_CASTLE:
        case SC_STAGE_HOKO_TEMPLE:
        case SC_STAGE_HARBOR_OF_SOULS:
        case SC_STAGE_MONEY_PIT:
        case SC_STAGE_EURYDICE_SHRINE:
        case SC_STAGE_OSTRHEINSBURG_CASTLE:
        case SC_STAGE_PROVING_GROUNDS:
        case SC_STAGE_PALGAEA_SHRINE:
        case SC_STAGE_EMPERORS_GARDEN:
        case SC_STAGE_VALENTINE_MANSION:
            return 1;
        default:
            stage = 1 << stage;
            if (g_save_records.stages_unlocked & stage)
                return 1;
        }
    }
    return 0;
}

int save_mark_stage_seen(int stage)
{
    if (stage < 1 || stage >= STAGE_LIMIT)
        return 0;
    stage = 1 << stage;
    g_save_records.stages_seen |= stage;
    return 1;
}

int save_is_stage_seen(int stage)
{
    if (stage < 1 || stage >= STAGE_LIMIT)
        return 1;
    switch (stage) {
    case SC_STAGE_TAKAMATSU_CASTLE:
    case SC_STAGE_HOKO_TEMPLE:
    case SC_STAGE_HARBOR_OF_SOULS:
    case SC_STAGE_MONEY_PIT:
    case SC_STAGE_EURYDICE_SHRINE:
    case SC_STAGE_OSTRHEINSBURG_CASTLE:
    case SC_STAGE_PROVING_GROUNDS:
    case SC_STAGE_PALGAEA_SHRINE:
    case SC_STAGE_EMPERORS_GARDEN:
    case SC_STAGE_VALENTINE_MANSION:
        return 1;
    default:
        stage = 1 << stage;
        if (g_save_records.stages_seen & stage)
            return 1;
    }
    return 0;
}

int save_unlock_extra_mode(int mode)
{
    switch (mode) {
    case SC_RULE_EXHIBITION_THEATER:
        mode = 1;
        break;
    case SC_RULE_CHARACTER_PROFILES:
        mode = 2;
        break;
    case SC_RULE_EXTRA_SURVIVAL:
        mode = 4;
        break;
    case SC_RULE_OPENING_DIRECTION:
        mode = 8;
        break;
    default:
        return 0;
    }
    g_save_records.extra_modes_unlocked |= mode;
    return 1;
}

int save_is_extra_mode_unlocked(int mode)
{
    switch (mode) {
    case SC_RULE_EXHIBITION_THEATER:
        mode = 1;
        break;
    case SC_RULE_CHARACTER_PROFILES:
        mode = 2;
        break;
    case SC_RULE_EXTRA_SURVIVAL:
        mode = 4;
        break;
    case SC_RULE_OPENING_DIRECTION:
        mode = 8;
        break;
    default:
        return 1;
    }
    if (g_save_records.extra_modes_unlocked & mode)
        return 1;
    return 0;
}

int save_mark_mode_seen(int mode)
{
    mode = 1 << mode;
    g_save_records.modes_seen |= mode;
    return 1;
}

int save_is_mode_seen(int mode)
{
    mode = 1 << mode;
    if (g_save_records.modes_seen & mode)
        return 1;
    return 0;
}

int save_unlock_extra_costume(int costume)
{
    switch (costume) {
    case SC_CHAR_MAXI:
        costume = 1;
        break;
    case SC_CHAR_SOPHITIA:
        costume = 2;
        break;
    case SC_CHAR_VOLDO:
        costume = 4;
        break;
    case SC_CHAR_XIANGHUA:
        costume = 8;
        break;
    default:
        return 0;
    }
    g_save_records.items_unlocked |= costume;
    return 1;
}

int save_has_extra_costume(int costume)
{
    switch (costume) {
    case SC_CHAR_MAXI:
    case SC_CHAR_MAXI_TWO_NUNCHAKU:
        costume = 1;
        break;
    case SC_CHAR_SOPHITIA:
        costume = 2;
        break;
    case SC_CHAR_VOLDO:
        costume = 4;
        break;
    case SC_CHAR_XIANGHUA:
        costume = 8;
        break;
    case SC_CHAR_SIEGFRIED:
        return 1;
    default:
        return 0;
    }
    if (g_save_records.items_unlocked & costume)
        return 1;
    return 0;
}

void save_unlock_inferno(void)
{
    g_save_records.items_unlocked |= INFERNO_UNLOCKED;
}

int save_is_inferno_unlocked(void)
{
    if (g_save_records.items_unlocked & INFERNO_UNLOCKED)
        return 1;
    return 0;
}

void save_unlock_metal_mode(void)
{
    g_save_records.items_unlocked |= METAL_MODE_UNLOCKED;
}

int save_is_metal_mode_unlocked(void)
{
    if (g_save_records.items_unlocked & METAL_MODE_UNLOCKED)
        return 1;
    return 0;
}

void save_unlock_weapon_select(void)
{
    g_save_records.items_unlocked |= WEAPON_SELECT_UNLOCKED;
}

int save_is_weapon_select_unlocked(void)
{
    if (g_save_records.items_unlocked & WEAPON_SELECT_UNLOCKED)
        return 1;
    return 0;
}

void save_tick_play_time(void)
{
    if (g_save_records.play_time < MAX_PLAY_FRAMES)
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
    int *slot;
    register int j;

    for (i = 0; i < CHARACTER_LIMIT; i++)
        unused[i] = 0;
    for (i = 0; i < CHARACTER_LIMIT; i++)
        list[i] = 0;
    slot = &list[0];
    for (i = 0; i < RANKING_ROWS; i++) {
        if (character_is_unlocked(g_ranking_character_order[i]) != 0) {
            *slot = g_ranking_character_order[i];
            slot++;
        }
    }
    ranking_set_board(SC_BOARD_ARCADE);
    opening_cast_set_default();
    opening_cast_store_saved();
    g_save_records.cast_type = 0;
    ranking_init_arcade();
    ranking_init_time_attack();
    ranking_init_survival();
    ranking_init_extra_survival();
    for (j = 0; j < CHARACTER_LIMIT; j++)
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
