/* @unit 8c0e0660-8c0e1140 @fill nop:00 -round=zero -speed */
/* Opening: which character plays in which scene, chosen by the player, at random or as shipped. */
#include "game/save.h"
#include "game/sc_ui_defs.h"

#define CAST_SCENES 18 /* scenes with a chosen character */
#define SAVED_SCENES 17
#define COSTUME_DIVIDER 10922 /* turns a random number into 0 to 2 */
#define CHARACTER_LIMIT 21 /* ids from here on cannot be chosen */

extern char g_opening_cast_invalid_character_msg[];
extern int save_has_extra_costume(int n);

void opening_cast_load_saved(void)
{
    int i;

    for (i = 0; i < SAVED_SCENES; i++) {
        g_save_records.cast[i] = g_save_records.saved_cast[i];
        g_save_records.cast_costumes[i] = g_save_records.saved_cast_costumes[i];
    }
}

void opening_cast_store_saved(void)
{
    int i;

    for (i = 0; i < SAVED_SCENES; i++) {
        g_save_records.saved_cast[i] = g_save_records.cast[i];
        g_save_records.saved_cast_costumes[i] = g_save_records.cast_costumes[i];
    }
}

void opening_cast_clear(void)
{
    int i;

    for (i = 0; i < SAVED_SCENES; i++) {
        g_save_records.cast[i] = 0;
        g_save_records.cast_costumes[i] = 0;
    }
}

void opening_cast_set_default(void)
{
    int i;

    for (i = 0; i < SAVED_SCENES; i++) {
        g_save_records.cast[i] = g_opening_default_cast[i];
        g_save_records.cast_costumes[i] = 0;
    }
}

void opening_cast_save_custom(void)
{
    g_opening_cast_type = SC_OPENING_CAST_SAVED;
    g_option_item_opening_type->value = 2;
    opening_cast_store_saved();
}

void opening_cast_apply_type(void)
{
    if (g_save_records.cast_type == 0)
        opening_cast_set_default();
    if (g_save_records.cast_type == 1) {
        opening_cast_clear();
        g_option_item_opening_type->value = 1;
    }
    if (g_save_records.cast_type == 2)
        opening_cast_load_saved();
}

void opening_cast_reset(void)
{
    opening_cast_set_default();
}

void opening_init_character_scene_map(void)
{
    g_opening_scene_by_character[SC_CHAR_MITSURUGI] = 10;
    g_opening_scene_by_character[SC_CHAR_SEUNG_MINA] = 28;
    g_opening_scene_by_character[SC_CHAR_TAKI] = 24;
    g_opening_scene_by_character[SC_CHAR_MAXI] = 25;
    g_opening_scene_by_character[SC_CHAR_VOLDO] = 23;
    g_opening_scene_by_character[SC_CHAR_SOPHITIA] = 9;
    g_opening_scene_by_character[SC_CHAR_SIEGFRIED] = 26;
    g_opening_scene_by_character[SC_CHAR_ROCK] = 27;
    g_opening_scene_by_character[SC_CHAR_HWANG] = 29;
    ((unsigned int *)g_opening_scene_by_character)[SC_CHAR_IVY] = 8;
    g_opening_scene_by_character[SC_CHAR_KILIK] = 15;
    g_opening_scene_by_character[SC_CHAR_XIANGHUA] = 13;
    g_opening_scene_by_character[SC_CHAR_LIZARDMAN] = 31;
    g_opening_scene_by_character[SC_CHAR_YOSHIMITSU] = 32;
    g_opening_scene_by_character[SC_CHAR_EDGE_MASTER] = 14;
    g_opening_scene_by_character[SC_CHAR_NIGHTMARE] = 11;
    g_opening_scene_by_character[SC_CHAR_ASTAROTH] = 12;
    g_opening_scene_by_character[SC_CHAR_CERVANTES] = 30;
    g_opening_scene_characters[1] = 1;
    g_opening_scene_characters[2] = 2;
    g_opening_scene_characters[3] = 3;
    g_opening_scene_characters[4] = 4;
    g_opening_scene_characters[5] = 5;
    g_opening_scene_characters[6] = 6;
    g_opening_scene_characters[7] = 7;
    g_opening_scene_characters[8] = 8;
    g_opening_scene_characters[9] = 9;
    g_opening_scene_characters[11] = 11;
    ((unsigned int *)g_opening_scene_characters)[12] = 12;
    g_opening_scene_characters[13] = 13;
    g_opening_scene_characters[14] = 14;
    g_opening_scene_characters[15] = 15;
    g_opening_scene_characters[16] = 16;
    g_opening_scene_characters[17] = 17;
    g_opening_scene_characters[18] = 18;
    g_opening_scene_characters[20] = 35;
}

void opening_cast_randomize_basic(void)
{
    int i;
    Fighter *fighter;
    int valid;
    int id;

    opening_cast_clear();
    fighter_clear_character_history(fighter = g_fighters);
    for (i = 0; i < CAST_SCENES; i++) {
        g_save_records.cast_costumes[i] = rand() / COSTUME_DIVIDER;
        if (g_save_records.cast_costumes[i] > 2 || g_save_records.cast_costumes[i] < 0)
            g_save_records.cast_costumes[i] = 0;
        valid = 0;
        while (!valid) {
            id = character_pick_random_no_repeat(fighter, 0x3000);
            g_save_records.cast[i] = id;
            valid = 1;
            if (g_save_records.cast[i] == 0)
                valid = 0;
            if (g_save_records.cast[i] == SC_CHAR_ARTHUR)
                valid = 0;
            if (g_save_records.cast[i] == SC_CHAR_INFERNO)
                valid = 0;
            if (g_save_records.cast[i] >= CHARACTER_LIMIT || g_save_records.cast[i] < 0)
                valid = 0;
        }
        if (g_save_records.cast_costumes[i] == SC_COSTUME_EXTRA &&
            save_has_extra_costume(g_save_records.cast[i]) == 0)
            g_save_records.cast_costumes[i] = 0;
    }
}

void opening_cast_randomize(void)
{
    int i;
    Fighter *fighter;
    register int valid;
    register int one;
    int id;

    opening_cast_clear();
    fighter_clear_character_history(fighter = g_fighters);
    for (i = 0; i < CAST_SCENES; i++) {
        g_save_records.cast_costumes[i] = rand() / COSTUME_DIVIDER;
        if (g_save_records.cast_costumes[i] > 2 || g_save_records.cast_costumes[i] < 0)
            g_save_records.cast_costumes[i] = 0;
        valid = 0;
        while (!valid) {
            if (i != 5)
                id = character_pick_random_no_repeat(fighter, 0x3000);
            else
                id = character_pick_random_no_repeat(fighter, 0x3040);
            g_save_records.cast[i] = id;
            one = 1;
            valid = one;
            if (g_save_records.cast[i] == 0)
                valid = 0;
            if (g_save_records.cast[i] == SC_CHAR_ARTHUR)
                valid = 0;
            if (g_save_records.cast[i] == SC_CHAR_INFERNO)
                valid = 0;
            if (g_save_records.cast[i] >= CHARACTER_LIMIT || g_save_records.cast[i] < 0)
                valid = 0;
        }
        if (g_save_records.cast_costumes[i] == SC_COSTUME_EXTRA &&
            save_has_extra_costume(g_save_records.cast[i]) == 0)
            g_save_records.cast_costumes[i] = 0;
    }
}

/* Fills in the 21 scenes of the opening movie from the cast in the save data. A scene is either fixed or the one
 * that belongs to a chosen character; then come the six faces, the costume for each scene, and the characters of
 * scenes that anybody can play. */
void opening_build_scene_order(void)
{
    int rival;

    g_opening_scene_order[0] = 0;
    g_opening_scene_order[1] = 1;
    g_opening_scene_order[2] = 2;
    g_opening_scene_order[3] = 3;
    g_opening_scene_order[4] = 4;
    g_opening_scene_order[5] = 5;
    g_opening_scene_order[6] = 7;
    g_opening_scene_order[7] = g_opening_scene_by_character[g_save_records.cast[1]];
    g_opening_scene_order[8] = g_opening_scene_by_character[g_save_records.cast[2]];
    g_opening_scene_order[9] = g_opening_scene_by_character[g_save_records.cast[3]];
    g_opening_scene_order[10] = g_opening_scene_by_character[g_save_records.cast[4]];
    g_opening_scene_order[11] = 16;
    g_opening_scene_order[12] = 17;
    g_opening_scene_order[13] = g_opening_scene_by_character[g_save_records.cast[6]];
    g_opening_scene_order[14] = g_opening_scene_by_character[g_save_records.cast[7]];
    g_opening_scene_order[15] = g_opening_scene_by_character[g_save_records.cast[8]];
    g_opening_scene_order[16] = g_opening_scene_by_character[g_save_records.cast[9]];
    g_opening_scene_order[17] = 18;
    g_opening_scene_order[18] = 19;
    g_opening_scene_order[19] = 20;
    g_opening_scene_order[20] = 21;
    /* The characters whose faces slide past. */
    g_opening_face_characters[0] = g_save_records.cast[10];
    g_opening_face_characters[1] = g_save_records.cast[11];
    g_opening_face_characters[2] = g_save_records.cast[12];
    g_opening_face_characters[3] = g_save_records.cast[13];
    g_opening_face_characters[4] = g_save_records.cast[14];
    g_opening_face_characters[5] = g_save_records.cast[15];
    /* Costumes. */
    g_opening_scene_costumes[0] = 0;
    g_opening_scene_costumes[1] = 0;
    g_opening_scene_costumes[2] = 0;
    g_opening_scene_costumes[3] = 0;
    g_opening_scene_costumes[4] = 0;
    g_opening_scene_costumes[5] = SC_COSTUME_EXTRA;
    g_opening_scene_costumes[6] = 0;
    g_opening_scene_costumes[7] = g_save_records.cast_costumes[1];
    g_opening_scene_costumes[8] = g_save_records.cast_costumes[2];
    g_opening_scene_costumes[9] = g_save_records.cast_costumes[3];
    g_opening_scene_costumes[10] = g_save_records.cast_costumes[4];
    g_opening_scene_costumes[11] = g_save_records.cast_costumes[5];
    g_opening_scene_costumes[12] = 0;
    g_opening_scene_costumes[13] = g_save_records.cast_costumes[6];
    g_opening_scene_costumes[14] = g_save_records.cast_costumes[7];
    g_opening_scene_costumes[15] = g_save_records.cast_costumes[8];
    g_opening_scene_costumes[16] = g_save_records.cast_costumes[9];
    g_opening_scene_costumes[17] = 0;
    g_opening_scene_costumes[18] = 0;
    g_opening_scene_costumes[19] = 0;
    g_opening_scene_costumes[20] = 0;
    /* Scenes with a free choice of the character, and the rival of one of them. */
    g_opening_scene_table[22].character = g_save_records.cast[0];
    g_opening_scene_table[22].unk_000C = g_save_records.cast[0];
    g_opening_scene_costumes[2] = g_save_records.cast_costumes[0];
    rival = character_get_rival(g_save_records.cast[9]);
    g_opening_scene_table[30].character = rival;
    g_opening_scene_table[30].unk_000C = rival;
    g_opening_scene_costumes[17] = g_save_records.cast_costumes[9];
    if (save_has_extra_costume(rival) == 0 && g_save_records.cast_costumes[9] == SC_COSTUME_EXTRA)
        g_opening_scene_costumes[17] = 0;
    g_opening_scene_table[28].character = g_save_records.cast[5];
    g_opening_scene_table[28].unk_000C = g_save_records.cast[5];
    g_opening_scene_costumes[11] = g_save_records.cast_costumes[5];
    g_opening_scene_table[32].character = g_save_records.cast[16];
    g_opening_scene_table[32].unk_000C = g_save_records.cast[16];
    g_opening_scene_costumes[19] = g_save_records.cast_costumes[16];
    g_opening_scene_table[35].character = SC_CHAR_CERVANTES;
    g_opening_scene_table[35].unk_000C = SC_CHAR_CERVANTES;
}

void opening_cast_fix_invalid(void)
{
    Fighter *fighter;
    KeyMode *key_mode;
    int i;
    int valid;
    int id;
    int special;

    fighter_clear_character_history(fighter = g_fighters);
    for (i = 0, key_mode = g_option_item_opening_loop; i < CAST_SCENES; i++) {
        special = 0;
        if (g_save_records.cast[i] == 0) {
            g_save_records.cast_costumes[i] = rand() / COSTUME_DIVIDER;
            if (g_save_records.cast_costumes[i] > 2 || g_save_records.cast_costumes[i] < 0)
                g_save_records.cast_costumes[i] = 0;
        }
        valid = 0;
        if (g_save_records.saved_cast[i] == 0 && g_save_records.cast_type == 2 &&
            key_mode->value == 1)
            special = 1;
        if (special == 1 || g_save_records.cast[i] == 0 ||
            character_is_unlocked(g_save_records.cast[i]) == 0 ||
            g_save_records.cast[i] == SC_CHAR_INFERNO) {
            while (!valid) {
                id = character_pick_random_no_repeat(fighter, 0x3013);
                g_save_records.cast[i] = id;
                valid = 1;
                if (g_save_records.cast[i] == 0)
                    valid = 0;
                if (g_save_records.cast[i] == SC_CHAR_ARTHUR)
                    valid = 0;
                if (g_save_records.cast[i] == SC_CHAR_INFERNO)
                    valid = 0;
                if (g_save_records.cast[i] >= CHARACTER_LIMIT || g_save_records.cast[i] < 0)
                    valid = 0;
                if (!valid)
                    debug_print_stub(g_opening_cast_invalid_character_msg, id);
            }
        }
        if (g_save_records.cast_costumes[i] == SC_COSTUME_EXTRA &&
            save_has_extra_costume(g_save_records.cast[i]) == 0)
            g_save_records.cast_costumes[i] = 0;
    }
}

void opening_prepare_cast(void)
{
    if (g_system_mode == SC_MODE_OPENING_INIT) {
        if (g_opening_cast_play_count % 2 == 0) {
            opening_cast_load_saved();
            g_opening_cast_play_count++;
        } else {
            opening_cast_randomize();
            g_opening_cast_play_count++;
        }
    } else {
        opening_cast_apply_type();
    }
    opening_cast_fix_invalid();
    opening_build_scene_order();
}

void opening_build_debug_scene_order(void)
{

    g_opening_scene_table[30].character = SC_CHAR_EDGE_MASTER;
    g_opening_scene_table[30].unk_000C = SC_CHAR_EDGE_MASTER;
    g_opening_scene_order[0] = 22;
    g_opening_scene_order[1] = 26;
    g_opening_scene_order[2] = 18;
    g_opening_scene_order[3] = 17;
    g_opening_scene_order[4] = 10;
    g_opening_scene_order[5] = 10;
    g_opening_scene_order[6] = 10;
    g_opening_scene_order[7] = 24;
    g_opening_scene_order[8] = 4;
    g_opening_scene_order[9] = 7;
    g_opening_scene_order[10] = 4;
    g_opening_scene_order[11] = 16;
    g_opening_scene_order[12] = 17;
    g_opening_scene_order[13] = g_opening_scene_by_character[g_save_records.cast[6]];
    g_opening_scene_order[14] = g_opening_scene_by_character[g_save_records.cast[7]];
    g_opening_scene_order[15] = g_opening_scene_by_character[g_save_records.cast[8]];
    g_opening_scene_order[16] = g_opening_scene_by_character[g_save_records.cast[9]];
    g_opening_scene_order[17] = 18;
    g_opening_scene_order[18] = 19;
    g_opening_scene_order[19] = 20;
    g_opening_scene_order[20] = 21;
    g_opening_face_characters[0] = g_save_records.cast[10];
    g_opening_face_characters[1] = g_save_records.cast[11];
    g_opening_face_characters[2] = g_save_records.cast[12];
    g_opening_face_characters[3] = g_save_records.cast[13];
    g_opening_face_characters[4] = g_save_records.cast[14];
    g_opening_face_characters[5] = g_save_records.cast[15];
    g_opening_scene_table[22].character = g_save_records.cast[0];
    g_opening_scene_table[22].unk_000C = g_save_records.cast[0];
    g_opening_scene_table[28].character = g_save_records.cast[5];
    g_opening_scene_table[28].unk_000C = g_save_records.cast[5];
    g_opening_scene_table[32].character = g_save_records.cast[16];
    g_opening_scene_table[32].unk_000C = g_save_records.cast[16];
}
