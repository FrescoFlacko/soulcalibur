/* @unit 8c023460-8c023580 -round=zero -speed */
#include "game/fighter.h"

extern GameState g_match;
extern Replay *g_work_ram;
extern int g_replay_frame_event_count;
extern int g_replay_frame_event_start;
extern void pose_pack_snapshot();

void replay_begin_frame(void);

void replay_reset(void)
{
    GameState *gs = &g_match;

    gs->replay_position = gs->replay_length = 0.0f;
    gs->replay_event_index = 0;
    replay_begin_frame();
}

void replay_begin_frame(void)
{
    GameState *gs = &g_match;

    gs->record = &g_work_ram->rec[(int)gs->replay_position];
    gs->event = &g_work_ram->event[gs->replay_event_index];
    g_replay_frame_event_start = gs->replay_event_index;
    g_replay_frame_event_count = 0;
}

void replay_record_fighter(Fighter *f)
{
    RecPart *part = &g_match.record->part[f->side];
    int n;

    part->move = f->move_bank << 12 | f->move_number & 0xfff;
    n = (int)(f->frame * 4096.0f) >> 8;
    if (f->ringout_phase > 1)
        n |= 0x8000;
    if (f->ground_height < 0.0f)
        n |= 0x4000;
    part->frame = n;
    pose_pack_snapshot(f, part);
}
