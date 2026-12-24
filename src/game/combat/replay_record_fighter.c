/* @unit 8c023460-8c023580 -round=zero -speed */
/* Replay: records both fighters' poses each frame. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern Replay *g_work_ram;
extern int g_replay_frame_event_count;
extern int g_replay_frame_event_start;
extern void pose_pack_snapshot();

void replay_begin_frame(void);

void replay_reset(void)
{
    GameState *game = &g_match;

    game->replay_position = game->replay_length = 0.0f;
    game->replay_event_index = 0;
    replay_begin_frame();
}

void replay_begin_frame(void)
{
    GameState *game = &g_match;

    game->record = &g_work_ram->rec[(int)game->replay_position];
    game->event = &g_work_ram->event[game->replay_event_index];
    g_replay_frame_event_start = game->replay_event_index;
    g_replay_frame_event_count = 0;
}

#define MOVE_BANK_SHIFT 12
#define MOVE_NUMBER_MASK 0xfff
#define FRAME_SHIFT 8
#define RECORD_RINGOUT 0x8000
#define RECORD_BELOW_RING 0x4000

void replay_record_fighter(Fighter *f)
{
    RecPart *part = &g_match.record->part[f->side];
    int packed;

    part->move = f->move_bank << MOVE_BANK_SHIFT | f->move_number & MOVE_NUMBER_MASK;
    packed = (int)(f->frame * SC_FIXED_ONE) >> FRAME_SHIFT;
    if (f->ringout_phase > 1)
        packed |= RECORD_RINGOUT;
    if (f->ground_height < 0.0f)
        packed |= RECORD_BELOW_RING;
    part->frame = packed;
    pose_pack_snapshot(f, part);
}
