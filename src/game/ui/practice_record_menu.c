/* @unit 8c032800-8c0329a0 -round=zero -speed */
#include "game/fighter.h"

typedef struct { int unk_00[4]; int first_enabled; int unk_14[5]; int second_enabled; int unk_2C[7]; } Panel;
typedef struct { Panel first; Panel second; Panel third; } PanelSet;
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
    if (g_opening_cast_type == 2)
        opening_cast_store_saved();
}

void menu_opening_apply_type(void)
{
    switch (g_opening_cast_type) {
    case 0:
        opening_cast_set_default();
        break;
    case 1:
        opening_cast_clear();
        break;
    case 2:
        opening_cast_load_saved();
        break;
    }
}

void menu_opening_reset_to_default(void)
{
    sound_play_se(3, 37, 0, 5);
    opening_cast_set_default();
}

void practice_record_menu_reset(int sound)
{
    int *p;

    for (p = g_practice_reset_option_ids; *p != -1; p++)
        option_reset_item(*p);
    ai_set_difficulty(&g_fighters[0]);
    ai_set_difficulty(&g_fighters[1]);
    practice_record_menu_setup(0);
    if (sound)
        sound_play_se(3, 37, 0, 5);
}

extern Panel g_practice_record_menu_replay_row;
void practice_record_menu_update_replay_item(void)
{
    Panel *p = &g_practice_record_menu_replay_row;

    if (g_replay_recorded_frames < 120.0f)
        p->first_enabled = 0;
    else
        p->first_enabled = 1;
}

void practice_record_menu_noop_stub(void)
{
}

void practice_record_menu_setup(int a)
{
    int v2;
    int v0;
    Select *sel = &g_battle_mode_work;
    PanelSet *p = &g_practice_record_menu_rows;
    Panel *q = &p->second;
    switch (sel->unk_0000) {
        case 0:
            q->first_enabled = 1;
            p->second.second_enabled = 0;
            break;
        case 1:
            if (!p->second.second_enabled)
            ai_set_difficulty(g_rival_fighter);
            p->second.first_enabled = 0;
            p->second.second_enabled = 1;
            break;
            v2 = 2;
            v0 = v2;
        case 2:
            q->first_enabled = 0;
            p->second.second_enabled = 0;
            break;
    }
    practice_record_menu_update_replay_item();
    sel->practice_menu_state = 1;
    sel->unk_0020 = 0;
}
