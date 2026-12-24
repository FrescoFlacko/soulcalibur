/* @unit 8c0e53c0-8c0e5720 -round=zero -speed */
/* Character select: the steps of practice, own character, opponent, then stage. */
#include "game/select.h"
#include "game/sc_ui_defs.h"

extern Fighter g_fighters[];
extern int select_is_pick_usable(void);
extern void select_store_pick_to_fighter(Pick *p, Fighter *f);
extern int select_input_cancel(void);
extern int select_input_stage(void);
extern int select_input_weapon(void);
extern int select_input_confirm(void);
extern void select_input_move_cursor(void);

void select_practice_choose_self(void);
void select_practice_choose_opponent(void);
void select_practice_choose_stage(void);
void select_practice_done(void);
void select_practice_idle(void);

void select_practice_wait_join(void)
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
        pick->func = select_practice_choose_self;
        pick->state = 3;
        other->func = select_practice_idle;
        other->flags = 0;
        other->unk_8C = 0;
        other->unk_88 = 0;
        other->unk_90 = 0;
        other->stage_step = 0;
        pick->unk_98 = 20;
    }
}

void select_practice_choose_self(void)
{
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;

    pick->state = 3;
    pick->unk_88 = 1;
    pick->unk_8C = 1;
    pick->stage_step = 0;
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        select_input_weapon();
        return;
    }
    select_store_pick_to_fighter(pick, &g_fighters[pick->side]);
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->stage_step = 0;
    pick->func = select_practice_idle;
    other->func = select_practice_choose_opponent;
    other->state = 3;
    other->flags |= 4;
    pick->pad->trigger = 0;
    other->unk_98 = 0;
    if (select_is_pick_usable() == 0)
        other->costume = 1 - other->costume;
}

void select_practice_choose_opponent(void)
{
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;

    pick->state = 3;
    pick->unk_88 = 1;
    pick->unk_8C = 1;
    pick->stage_step = 0;
    pick->pad = other->pad;
    if (select_input_cancel()) {
        pick->unk_88 = 0;
        pick->unk_8C = 0;
        pick->stage_step = 0;
        pick->func = select_practice_idle;
        other->func = select_practice_choose_self;
        pick->flags = 0;
        return;
    }
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        select_input_weapon();
        return;
    }
    select_store_pick_to_fighter(pick, &g_fighters[pick->side]);
    if (g_match.unk_154) {
        g_mode_work.stage = 0;
        g_mode_work.unk_050 = 0;
        other->func = select_practice_choose_stage;
    } else {
        other->func = select_practice_idle;
        stage_pick_random_released();
        g_mode_work.wait_time = 1;
        other->stage_step = 0;
    }
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->stage_step = 0;
    pick->func = select_practice_idle;
}

void select_practice_choose_stage(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;

    pick->state = 6;
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->stage_step = 1;
    if (select_input_stage()) {
        pick->func = select_practice_done;
        select->wait_time = 1;
        pick->stage_step = 2;
    }
}

void select_practice_done(void)
{
    Pick *pick = g_mode_work.cur;

    pick->state = 0;
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->stage_step = 2;
}

void select_practice_idle(void)
{
    Pick *pick = g_mode_work.cur;

    pick->state = 0;
}
