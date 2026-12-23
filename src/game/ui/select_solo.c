/* @unit 8c0e5260-8c0e53c0 -round=zero -speed */
#include "game/select.h"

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
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;

    p->state = 4;
    p->unk_8C = 0;
    p->unk_88 = 0;
    p->unk_90 = 0;
    p->stage_step = 0;
    if (g_fighters[p->side].control_type == 0 && g_mode_work.last_control_type[p->side]) {
        p->flags |= 4;
        p->flags |= 1;
        p->func = select_solo_choose;
        p->state = 3;
        q->func = select_solo_other_idle;
        p->unk_98 = 20;
        q->unk_98 = 20;
    }
}

void select_solo_choose(void)
{
    Pick *p = g_mode_work.cur;

    p->state = 3;
    p->unk_88 = 1;
    p->unk_8C = 1;
    p->stage_step = 0;
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        select_input_weapon();
        return;
    }
    select_store_pick_to_fighter(p, &g_fighters[p->side]);
    stage_pick_random_released();
    g_mode_work.wait_time = 1;
    p->func = select_solo_done;
}

void select_solo_done(void)
{
    Pick *p = g_mode_work.cur;

    p->state = 0;
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->stage_step = 0;
}

void select_solo_other_idle(void)
{
    Pick *p = g_mode_work.cur;

    p->state = 4;
    p->unk_8C = 0;
    p->unk_88 = 0;
    p->stage_step = 0;
}
