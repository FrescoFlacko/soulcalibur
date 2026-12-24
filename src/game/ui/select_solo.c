/* @unit 8c0e5260-8c0e53c0 -round=zero -speed */
/* Character select: the steps of modes with one player and no opponent to pick. */
#include "game/select.h"
#include "game/sc_ui_defs.h"

extern Fighter g_fighters[];
extern void select_store_pick_to_fighter(Pick *p, Fighter *f);
extern int select_input_weapon(void);
extern int select_input_confirm(void);
extern void select_input_move_cursor(void);

void select_solo_choose(void);
void select_solo_done(void);
void select_solo_other_idle(void);

void select_solo_wait_join(void)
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
        pick->func = select_solo_choose;
        pick->state = 3;
        other->func = select_solo_other_idle;
        pick->unk_98 = 20;
        other->unk_98 = 20;
    }
}

void select_solo_choose(void)
{
    Pick *pick = g_mode_work.cur;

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
    stage_pick_random_released();
    g_mode_work.wait_time = 1;
    pick->func = select_solo_done;
}

void select_solo_done(void)
{
    Pick *pick = g_mode_work.cur;

    pick->state = 0;
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->stage_step = 0;
}

void select_solo_other_idle(void)
{
    Pick *pick = g_mode_work.cur;

    pick->state = 4;
    pick->unk_8C = 0;
    pick->unk_88 = 0;
    pick->stage_step = 0;
}
