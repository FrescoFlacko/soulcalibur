/* @unit 8c023b00-8c023ca0 @fill NOP:00 -round=zero -speed */
/* Replay: repeats the recorded sounds and effects of a frame. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern Fighter g_fighters[2];
extern int g_replay_frame_index, g_replay_new_frame;
extern Replay *g_work_ram;
extern void effect_replay_record(int cmd);
extern void motion_run_op(Fighter *f, int op, int arg);
extern void charge_update(Fighter *f);
extern void weapon_update_form(Fighter *f);

/* An event list: the number of events above bit 12, the position in the ring of 4096 below. */
#define NO_EVENTS 0xffff
#define EVENT_INDEX_MASK 0xfff
#define EVENT_COUNT_SHIFT 12

/* An event: an effect record, or a motion operation with its fighter, number and argument. */
#define EVENT_IS_EFFECT 0x80000000
#define EVENT_SECOND_FIGHTER 0x40000000
#define EVENT_OP_SHIFT 16
#define EVENT_OP_MASK 0xff
#define EVENT_ARG_MASK 0xffff
#define IVY_WHIP_MOVE 0x181

void replay_play_events(void)
{
    Fighter *f;
    int k;
    Rec *rec = &g_work_ram->rec[g_replay_frame_index];
    int id = rec->event;

    if (g_replay_new_frame == 0)
        return;
    g_fighters[0].charge_state = g_fighters[1].charge_state = SC_CHARGE_IDLE;
    g_fighters[0].charge_level = g_fighters[1].charge_level = 0.0f;
    if (id != NO_EVENTS) {
        int *event = &g_work_ram->event[id & EVENT_INDEX_MASK];
        int left = id >> EVENT_COUNT_SHIFT;
        int i;

        for (i = 0; i < left; i++) {
            int w = *event;
            int event_op;

            if (w & EVENT_IS_EFFECT)
                effect_replay_record(w);
            else {
                if (w & EVENT_SECOND_FIGHTER)
                    f = &g_fighters[1];
                else
                    f = &g_fighters[0];
                event_op = w >> EVENT_OP_SHIFT & EVENT_OP_MASK;
                motion_run_op(f, event_op, w & EVENT_ARG_MASK);
            }
            event++;
            if (event == &g_work_ram->event[4096])
                event = &g_work_ram->event[0];
        }
    }
    charge_update(&g_fighters[0]);
    charge_update(&g_fighters[1]);
    for (k = 0; k < 2; k++) {
        f = &g_fighters[k];
        if (f->style == SC_CHAR_IVY && f->move_number == IVY_WHIP_MOVE)
            f->visible_parts = 0;
        switch (f->style) {
        case SC_CHAR_VOLDO:
            weapon_update_form(f);
            break;
        case SC_CHAR_IVY:
        case SC_CHAR_MAXI:
            break;
        }
    }
}
