/* @unit 8c0233c0-8c023460 -round=zero -speed */
/* Replay: records one sound or effect. */
#include "game/battle.h"

extern GameState g_match;
extern int g_replay_frame_event_count;
extern Replay *g_work_ram;

#define MAX_FRAME_EVENTS 16
#define EVENT_IS_EFFECT 0x80000000
#define EVENT_SECOND_FIGHTER 0x40000000
#define EVENT_BUFFER_SIZE 4096

void replay_record_event(Fighter *f, unsigned int input)
{
    unsigned int key;

    if (g_replay_frame_event_count >= MAX_FRAME_EVENTS)
        return;
    if (input & EVENT_IS_EFFECT)
        *g_match.event = input;
    else {
        key = 0;
        if (f->side)
            key = EVENT_SECOND_FIGHTER;
        key |= input;
        *g_match.event = key;
    }
    g_replay_frame_event_count++;
    g_match.replay_event_index++;
    g_match.event++;
    if (g_match.replay_event_index >= EVENT_BUFFER_SIZE) {
        g_match.replay_event_index = 0;
        g_match.event = g_work_ram->event;
    }
}
