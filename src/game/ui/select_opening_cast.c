/* @unit 8c0e5720-8c0e5a60 -round=zero -speed */
/* Character select: the steps of a player who casts the opening movie. */
#include "game/select.h"
#include "game/sc_ui_defs.h"

extern Fighter g_fighters[];
extern void select_apply_costume(void);
extern int select_input_cancel(void);
extern int select_input_confirm(void);
extern void select_input_move_cursor(void);

typedef struct {
    char unk_000[0x64C];
    char fighter[0x20];
    char costume[0x20];
} SaveWork;

extern signed char g_opening_group_neighbours[8][4];
extern int g_opening_group_sizes[8];
extern int g_opening_group_first_slots[8];
extern SaveWork g_save_records;
extern void opening_cast_save_custom(void);

void select_opening_choose_group(void);
void select_opening_choose_member(void);
void select_opening_done(void);

void select_opening_wait_join(void)
{
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;

    pick->state = 4;
    pick->unk_8C = 0;
    pick->unk_88 = 0;
    pick->unk_90 = 0;
    pick->stage_step = 0;
    if (g_fighters[pick->side].control_type == SC_CONTROL_HUMAN &&
        g_mode_work.last_control_type[pick->side]) {
        pick->flags |= 4;
        pick->flags |= 1;
        pick->func = select_opening_choose_group;
        pick->state = 3;
        pick->team_cursor = 0;
        other->func = select_opening_done;
        other->unk_8C = 0;
        other->unk_88 = 0;
        other->unk_90 = 0;
        other->stage_step = 0;
    }
}

void select_opening_choose_group(void)
{
    Pick *pick = g_mode_work.cur;
    Pad *pad = pick->pad;
    int direction = -1;

    g_mode_work.last_side = pick->side;
    pick->unk_8C = 0;
    pick->unk_88 = 1;
    pick->unk_90 = 0;
    pick->stage_step = 0;
    pick->state = 2;
    if (g_system_paused)
        return;
    if (pad->repeat & SC_PAD_UP)
        direction = 0;
    else if (pad->repeat & SC_PAD_DOWN)
        direction = 1;
    if (direction != -1) {
        pick->team_cursor = g_opening_group_neighbours[pick->team_cursor][direction];
        sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                      pick->side + SC_SE_VOICE_CURSOR_1P);
    }
    if (pad->trigger & SC_PAD_DECIDE) {
        sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_DECIDE_1P, 0,
                      pick->side + SC_SE_VOICE_DECIDE_1P);
        if (pick->team_cursor == 7) {
            g_mode_work.wait_time = 1;
            pick->func = select_opening_done;
            return;
        }
        pick->func = select_opening_choose_member;
        pick->count = 0;
    }
}

void select_opening_choose_member(void)
{
    Pick *pick = g_mode_work.cur;

    pick->unk_8C = 1;
    pick->unk_88 = 1;
    pick->unk_90 = 1;
    pick->stage_step = 0;
    pick->state = 2;
    if (select_input_cancel()) {
        pick->func = select_opening_choose_group;
        return;
    }
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        if (pick->pad->trigger & SC_PAD_PAGE_LEFT)
            pick->count--;
        if (pick->pad->trigger & SC_PAD_PAGE_RIGHT)
            pick->count++;
        if (pick->count < 0)
            pick->count = g_opening_group_sizes[pick->team_cursor] - 1;
        if (pick->count >= g_opening_group_sizes[pick->team_cursor])
            pick->count = 0;
        return;
    }
    if (pick->team_cursor == 4 || pick->team_cursor == 5) {
        pick->costume = 0;
        pick->locked_costume = 0;
        select_apply_costume();
    }
    g_save_records.fighter[g_opening_group_first_slots[pick->team_cursor] + pick->count] =
        pick->fighter;
    g_save_records.costume[g_opening_group_first_slots[pick->team_cursor] + pick->count] =
        pick->costume;
    opening_cast_save_custom();
    pick->count++;
    if (pick->costume == SC_COSTUME_EXTRA)
        pick->costume = 0;
    if (pick->count == g_opening_group_sizes[pick->team_cursor]) {
        pick->team_cursor = g_opening_group_neighbours[pick->team_cursor][1];
        pick->func = select_opening_choose_group;
    }
}

void select_opening_done(void)
{
}
