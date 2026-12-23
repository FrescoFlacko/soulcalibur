/* @unit 8c0e53c0-8c0e5720 -round=zero -speed */
#include "game/select.h"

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
        p->func = select_practice_choose_self;
        p->state = 3;
        q->func = select_practice_idle;
        q->flags = 0;
        q->unk_8C = 0;
        q->unk_88 = 0;
        q->unk_90 = 0;
        q->stage_step = 0;
        p->unk_98 = 20;
    }
}

void select_practice_choose_self(void)
{
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;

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
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->stage_step = 0;
    p->func = select_practice_idle;
    q->func = select_practice_choose_opponent;
    q->state = 3;
    q->flags |= 4;
    p->pad->trigger = 0;
    q->unk_98 = 0;
    if (select_is_pick_usable() == 0)
        q->costume = 1 - q->costume;
}

void select_practice_choose_opponent(void)
{
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;

    p->state = 3;
    p->unk_88 = 1;
    p->unk_8C = 1;
    p->stage_step = 0;
    p->pad = q->pad;
    if (select_input_cancel()) {
        p->unk_88 = 0;
        p->unk_8C = 0;
        p->stage_step = 0;
        p->func = select_practice_idle;
        q->func = select_practice_choose_self;
        p->flags = 0;
        return;
    }
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        select_input_weapon();
        return;
    }
    select_store_pick_to_fighter(p, &g_fighters[p->side]);
    if (g_match.unk_154) {
        g_mode_work.stage = 0;
        g_mode_work.unk_050 = 0;
        q->func = select_practice_choose_stage;
    } else {
        q->func = select_practice_idle;
        stage_pick_random_released();
        g_mode_work.wait_time = 1;
        q->stage_step = 0;
    }
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->stage_step = 0;
    p->func = select_practice_idle;
}

void select_practice_choose_stage(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;

    p->state = 6;
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->stage_step = 1;
    if (select_input_stage()) {
        p->func = select_practice_done;
        s->wait_time = 1;
        p->stage_step = 2;
    }
}

void select_practice_done(void)
{
    Pick *p = g_mode_work.cur;

    p->state = 0;
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->stage_step = 2;
}

void select_practice_idle(void)
{
    Pick *p = g_mode_work.cur;

    p->state = 0;
}
