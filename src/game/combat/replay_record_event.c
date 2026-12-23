/* @unit 8c0233c0-8c023460 -round=zero -speed */
#include "game/battle.h"

extern GameState g_match;
extern int g_replay_frame_event_count;
extern Replay *g_work_ram;

void replay_record_event(Fighter *f, unsigned int input)
{
    unsigned int key;

    if (g_replay_frame_event_count >= 16)
        return;
    if (input & 0x80000000)
        *g_match.event = input;
    else {
        key = 0;
        if (f->side)
            key = 0x40000000;
        key |= input;
        *g_match.event = key;
    }
    g_replay_frame_event_count++;
    g_match.replay_event_index++;
    g_match.event++;
    if (g_match.replay_event_index >= 4096) {
        g_match.replay_event_index = 0;
        g_match.event = g_work_ram->event;
    }
}
