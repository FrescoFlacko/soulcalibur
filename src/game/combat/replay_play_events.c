/* @unit 8c023b00-8c023ca0 @fill NOP:00 -round=zero -speed */
#include "game/battle.h"

extern Fighter g_fighters[2];
extern int g_replay_frame_index, g_replay_new_frame;
extern Replay *g_work_ram;
extern void effect_replay_record(int cmd);
extern void motion_run_op(Fighter *f, int op, int arg);
extern void charge_update(Fighter *f);
extern void weapon_update_form(Fighter *f);

void replay_play_events(void)
{
    Fighter *f;
    int k;
    Rec *rec = &g_work_ram->rec[g_replay_frame_index];
    int id = rec->event;

    if (g_replay_new_frame == 0)
        return;
    g_fighters[0].charge_state = g_fighters[1].charge_state = 0;
    g_fighters[0].charge_level = g_fighters[1].charge_level = 0.0f;
    if (id != 0xffff) {
        int *cmd = &g_work_ram->event[id & 0xfff];
        int n = id >> 12;
        int i;

        for (i = 0; i < n; i++) {
            int w = *cmd;
            int op;

            if (w & 0x80000000)
                effect_replay_record(w);
            else {
                if (w & 0x40000000)
                    f = &g_fighters[1];
                else
                    f = &g_fighters[0];
                op = w >> 16 & 0xff;
                motion_run_op(f, op, w & 0xffff);
            }
            cmd++;
            if (cmd == &g_work_ram->event[4096])
                cmd = &g_work_ram->event[0];
        }
    }
    charge_update(&g_fighters[0]);
    charge_update(&g_fighters[1]);
    for (k = 0; k < 2; k++) {
        f = &g_fighters[k];
        if (f->style == 11 && f->move_number == 0x181)
            f->visible_parts = 0;
        switch (f->style) {
        case 5:
            weapon_update_form(f);
            break;
        case 11:
        case 4:
            break;
        }
    }
}
