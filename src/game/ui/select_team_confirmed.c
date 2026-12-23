/* @unit 8c0e4760-8c0e5260 -round=zero -speed */
#include "game/select.h"

extern Teams g_battle_mode_work;
extern void select_pick_random_character(void);
extern void select_build_random_team(void);
extern int select_resolve_weapon(int fighter, int costume, int weapon);
extern int select_input_cancel(void);
extern int select_input_stage(void);
extern void select_team_choose_members(void);

void select_team_choose_stage(void);
void select_team_done(void);

void select_team_confirmed(void)
{
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;

    p->state = 0;
    p->unk_8C = 0;
    p->unk_88 = 1;
    p->unk_90 = 0;
    p->stage_step = 0;
    if (select_input_cancel() != 0) {
        if (p->random_start >= 0) {
            unsigned int i;

            for (i = p->random_start; i < 8; i++) {
                p->fighters[i] = -1;
                p->costumes[i] = p->side;
                p->weapons[i] = p->side;
                p->metal_flags[i] = 0;
            }
            p->count = p->random_start;
        } else {
            p->count--;
            p->fighters[p->count] = -1;
            p->costumes[p->count] = p->side;
            p->weapons[p->count] = p->side;
            p->metal_flags[p->count] = 0;
        }
        p->random_start = -1;
        p->func = select_team_choose_members;
        return;
    }
    if (q->state == 0 || q->state == 4) {
        int side = p->side;
        int i;

        g_battle_mode_work.n[side] = p->size;
        g_battle_mode_work.damage_dealt[side] = 0.0f;
        g_battle_mode_work.ring_outs[side] = 0;
        if (p->random_start == 0)
            g_battle_mode_work.random_start[side] = 1;
        else if (p->random_start > 0)
            g_battle_mode_work.random_start[side] = p->random_start;
        else
            g_battle_mode_work.random_start[side] = 9;
        for (i = 0; i < 8; i++) {
            if (p->fighters[i] == 0) {
                select_pick_random_character();
                p->fighters[i] = p->fighter;
                p->costumes[i] = p->costume;
                p->weapons[i] = p->weapon;
                p->fighter = 0;
            }
            g_battle_mode_work.fighter[side][i] = p->fighters[i];
            g_battle_mode_work.costume[side][i] = p->costumes[i];
            g_battle_mode_work.weapons[side][i] = select_resolve_weapon(p->fighters[i], p->costumes[i], p->weapons[i]);
            g_battle_mode_work.bout_opponents[side][i] = -1;
            g_battle_mode_work.bout_results[side][i] = 0;
            if (p->metal_flags[i] == 1)
                g_battle_mode_work.costume[side][i] |= 0x80000000;
        }
        side = 1 - side;
        if (q->state == 0) {
            g_battle_mode_work.n[side] = q->size;
            g_battle_mode_work.damage_dealt[side] = 0.0f;
            g_battle_mode_work.ring_outs[side] = 0;
            if (q->random_start == 0)
                g_battle_mode_work.random_start[side] = 1;
            else if (q->random_start >= 0)
                g_battle_mode_work.random_start[side] = q->random_start;
            else
                g_battle_mode_work.random_start[side] = 9;
            if (0) /* SHC regalloc barrier */ { q->state = 100; q->state = 101; q->state = 102; q->state = 103; q->state = 104; q->state = 105; q->state = 106; q->state = 107; q->state = 108; q->state = 109; q->state = 110; q->state = 111; q->state = 112; q->state = 113; q->state = 114; q->state = 115; q->state = 116; q->state = 117; q->state = 118; q->state = 119; q->state = 120; q->state = 121; q->state = 122; q->state = 123; q->state = 124; q->state = 125; }
            for (i = 0; i < 8; i++) {
                if (q->fighters[i] == 0) {
                    g_mode_work.cur = q;
                    g_mode_work.other = p;
                    select_pick_random_character();
                    q->fighters[i] = q->fighter;
                    q->costumes[i] = q->costume;
                    q->weapons[i] = q->weapon;
                    q->fighter = 0;
                    g_mode_work.cur = p;
                    g_mode_work.other = q;
                }
                g_battle_mode_work.fighter[side][i] = q->fighters[i];
                g_battle_mode_work.costume[side][i] = q->costumes[i];
                g_battle_mode_work.weapons[side][i] = select_resolve_weapon(q->fighters[i], q->costumes[i], q->weapons[i]);
                g_battle_mode_work.bout_opponents[side][i] = -1;
                g_battle_mode_work.bout_results[side][i] = 0;
                if (q->metal_flags[i] == 1)
                    g_battle_mode_work.costume[side][i] |= 0x80000000;
            }
            if (g_match.unk_154 != 0) {
                q->func = select_team_choose_stage;
                g_mode_work.stage = 0;
                g_mode_work.unk_050 = 0;
            } else {
                q->func = select_team_done;
                g_mode_work.wait_time = 1;
                stage_pick_random_released();
            }
        } else {
            select_build_random_team();
            stage_pick_random_released();
            g_mode_work.wait_time = 1;
        }
        p->func = select_team_done;
    }
}

void select_team_choose_stage(void)
{
    Select *s = &g_mode_work;
    register Pick *p = s->cur;

    p->state = 6;
    p->unk_8C = 0;
    p->unk_88 = 1;
    p->unk_90 = 0;
    p->stage_step = 1;
    if (select_input_stage() != 0) {
        p->func = select_team_done;
        s->wait_time = 1;
        p->stage_step = 2;
    }
}

void select_team_done(void)
{
    Pick *p = g_mode_work.cur;

    p->unk_8C = 0;
    p->unk_88 = 1;
    p->unk_90 = 0;
}
