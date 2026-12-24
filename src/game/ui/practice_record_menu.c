/* @unit 8c032800-8c0329a0 -round=zero -speed */
/* The practice menu with its playback item; also items of the opening direction menu. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

typedef struct {
    int unk_00[4];
    int first_enabled;
    int unk_14[5];
    int second_enabled;
    int unk_2C[7];
} Panel;
typedef struct {
    Panel first;
    Panel second;
    Panel third;
} PanelSet;
extern int g_opening_cast_type;
extern int g_practice_reset_option_ids[];
extern Fighter g_fighters[2];
extern float g_replay_recorded_frames;
extern PanelSet g_practice_record_menu_rows;
extern int g_rival_fighter;
extern Select g_battle_mode_work;
extern void opening_cast_store_saved(void);
extern void opening_cast_set_default(void);
extern void opening_cast_clear(void);
extern void opening_cast_load_saved(void);
extern void sound_play_se(int a, int b, int c, int d);
extern void option_reset_item(int a);
extern void ai_set_difficulty();
void practice_record_menu_setup(int a);

void menu_opening_custom_keep_cast(void)
{
    if (g_opening_cast_type == SC_OPENING_CAST_SAVED)
        opening_cast_store_saved();
}

void menu_opening_apply_type(void)
{
    switch (g_opening_cast_type) {
    case SC_OPENING_CAST_DEFAULT:
        opening_cast_set_default();
        break;
    case SC_OPENING_CAST_EMPTY:
        opening_cast_clear();
        break;
    case SC_OPENING_CAST_SAVED:
        opening_cast_load_saved();
        break;
    }
}

void menu_opening_reset_to_default(void)
{
    sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
    opening_cast_set_default();
}

void practice_record_menu_reset(int sound)
{
    int *option_id;

    for (option_id = g_practice_reset_option_ids; *option_id != -1; option_id++)
        option_reset_item(*option_id);
    ai_set_difficulty(&g_fighters[0]);
    ai_set_difficulty(&g_fighters[1]);
    practice_record_menu_setup(0);
    if (sound)
        sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
}

extern Panel g_practice_record_menu_replay_row;
void practice_record_menu_update_replay_item(void)
{
    Panel *panel = &g_practice_record_menu_replay_row;

    if (g_replay_recorded_frames < 120.0f)
        panel->first_enabled = 0;
    else
        panel->first_enabled = 1;
}

void practice_record_menu_noop_stub(void)
{
}

void practice_record_menu_setup(int unused)
{
    int unused_two;
    int unused_copy;
    Select *sel = &g_battle_mode_work;
    PanelSet *panel_set = &g_practice_record_menu_rows;
    Panel *panel = &panel_set->second;
    switch (sel->unk_0000) {
    case 0:
        panel->first_enabled = 1;
        panel_set->second.second_enabled = 0;
        break;
    case 1:
        if (!panel_set->second.second_enabled)
            ai_set_difficulty(g_rival_fighter);
        panel_set->second.first_enabled = 0;
        panel_set->second.second_enabled = 1;
        break;
        unused_two = 2;
        unused_copy = unused_two;
    case 2:
        panel->first_enabled = 0;
        panel_set->second.second_enabled = 0;
        break;
    }
    practice_record_menu_update_replay_item();
    sel->practice_menu_state = 1;
    sel->unk_0020 = 0;
}
