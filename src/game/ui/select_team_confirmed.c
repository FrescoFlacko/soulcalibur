/* @unit 8c0e4760-8c0e5260 -round=zero -speed */
/* Character select: the last steps of a team battle. */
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

/* The step of a player whose team is complete. Cancel takes back the last member, or all random ones. Once the
 * other player is ready as well, both teams go into g_battle_mode_work, where random members become real ones, and
 * the stage is chosen by the loser or by chance. */
void select_team_confirmed(void)
{
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;

    pick->state = 0;
    pick->unk_8C = 0;
    pick->unk_88 = 1;
    pick->unk_90 = 0;
    pick->stage_step = 0;
    /* Cancel. */
    if (select_input_cancel() != 0) {
        if (pick->random_start >= 0) {
            unsigned int i;

            for (i = pick->random_start; i < 8; i++) {
                pick->fighters[i] = -1;
                pick->costumes[i] = pick->side;
                pick->weapons[i] = pick->side;
                pick->metal_flags[i] = 0;
            }
            pick->count = pick->random_start;
        } else {
            pick->count--;
            pick->fighters[pick->count] = -1;
            pick->costumes[pick->count] = pick->side;
            pick->weapons[pick->count] = pick->side;
            pick->metal_flags[pick->count] = 0;
        }
        pick->random_start = -1;
        pick->func = select_team_choose_members;
        return;
    }
    if (other->state == 0 || other->state == 4) {
        /* Both are ready: store this player's team. */
        int side = pick->side;
        int i;

        g_battle_mode_work.n[side] = pick->size;
        g_battle_mode_work.damage_dealt[side] = 0.0f;
        g_battle_mode_work.ring_outs[side] = 0;
        if (pick->random_start == 0)
            g_battle_mode_work.random_start[side] = 1;
        else if (pick->random_start > 0)
            g_battle_mode_work.random_start[side] = pick->random_start;
        else
            g_battle_mode_work.random_start[side] = 9;
        for (i = 0; i < 8; i++) {
            if (pick->fighters[i] == 0) {
                select_pick_random_character();
                pick->fighters[i] = pick->fighter;
                pick->costumes[i] = pick->costume;
                pick->weapons[i] = pick->weapon;
                pick->fighter = 0;
            }
            g_battle_mode_work.fighter[side][i] = pick->fighters[i];
            g_battle_mode_work.costume[side][i] = pick->costumes[i];
            g_battle_mode_work.weapons[side][i] =
                select_resolve_weapon(pick->fighters[i], pick->costumes[i], pick->weapons[i]);
            g_battle_mode_work.bout_opponents[side][i] = -1;
            g_battle_mode_work.bout_results[side][i] = 0;
            if (pick->metal_flags[i] == 1)
                g_battle_mode_work.costume[side][i] |= 0x80000000;
        }
        /* The other team; without a second player it is a random one. */
        side = 1 - side;
        if (other->state == 0) {
            g_battle_mode_work.n[side] = other->size;
            g_battle_mode_work.damage_dealt[side] = 0.0f;
            g_battle_mode_work.ring_outs[side] = 0;
            if (other->random_start == 0)
                g_battle_mode_work.random_start[side] = 1;
            else if (other->random_start >= 0)
                g_battle_mode_work.random_start[side] = other->random_start;
            else
                g_battle_mode_work.random_start[side] = 9;
            if (0) /* SHC regalloc barrier */ {
                other->state = 100;
                other->state = 101;
                other->state = 102;
                other->state = 103;
                other->state = 104;
                other->state = 105;
                other->state = 106;
                other->state = 107;
                other->state = 108;
                other->state = 109;
                other->state = 110;
                other->state = 111;
                other->state = 112;
                other->state = 113;
                other->state = 114;
                other->state = 115;
                other->state = 116;
                other->state = 117;
                other->state = 118;
                other->state = 119;
                other->state = 120;
                other->state = 121;
                other->state = 122;
                other->state = 123;
                other->state = 124;
                other->state = 125;
            }
            for (i = 0; i < 8; i++) {
                if (other->fighters[i] == 0) {
                    g_mode_work.cur = other;
                    g_mode_work.other = pick;
                    select_pick_random_character();
                    other->fighters[i] = other->fighter;
                    other->costumes[i] = other->costume;
                    other->weapons[i] = other->weapon;
                    other->fighter = 0;
                    g_mode_work.cur = pick;
                    g_mode_work.other = other;
                }
                g_battle_mode_work.fighter[side][i] = other->fighters[i];
                g_battle_mode_work.costume[side][i] = other->costumes[i];
                g_battle_mode_work.weapons[side][i] = select_resolve_weapon(
                    other->fighters[i], other->costumes[i], other->weapons[i]);
                g_battle_mode_work.bout_opponents[side][i] = -1;
                g_battle_mode_work.bout_results[side][i] = 0;
                if (other->metal_flags[i] == 1)
                    g_battle_mode_work.costume[side][i] |= 0x80000000;
            }
            if (g_match.unk_154 != 0) {
                other->func = select_team_choose_stage;
                g_mode_work.stage = 0;
                g_mode_work.unk_050 = 0;
            } else {
                other->func = select_team_done;
                g_mode_work.wait_time = 1;
                stage_pick_random_released();
            }
        } else {
            select_build_random_team();
            stage_pick_random_released();
            g_mode_work.wait_time = 1;
        }
        pick->func = select_team_done;
    }
}

void select_team_choose_stage(void)
{
    Select *select = &g_mode_work;
    register Pick *pick = select->cur;

    pick->state = 6;
    pick->unk_8C = 0;
    pick->unk_88 = 1;
    pick->unk_90 = 0;
    pick->stage_step = 1;
    if (select_input_stage() != 0) {
        pick->func = select_team_done;
        select->wait_time = 1;
        pick->stage_step = 2;
    }
}

void select_team_done(void)
{
    Pick *pick = g_mode_work.cur;

    pick->unk_8C = 0;
    pick->unk_88 = 1;
    pick->unk_90 = 0;
}
