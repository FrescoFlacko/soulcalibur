/* @unit 8c023780-8c023b00 -round=zero -speed */
/* Replay: steps the recording and applies it to the fighters. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"
extern GameState g_match;
extern Fighter g_fighters[2];
extern float g_replay_played_frames;
extern float g_replay_play_position;
extern float g_replay_play_length;
extern float g_replay_play_speed;
extern float g_replay_blend;
extern int g_replay_new_frame;
extern int g_system_paused;
extern float njFraction(float x);
extern System g_system;
extern Replay *g_work_ram;
extern void pose_unpack_snapshot_lerp(Fighter *f, RecPart *a, RecPart *b, float t);
extern void fighter_start_move();
extern void fighter_update_attack_phase();
extern void face_update();

#define SPEED_EASE 0.125f
#define SPEED_SLOW 0.6f
#define SPEED_FAST 1.2f
#define SPEED_USUAL 0.8f
#define REPLAY_FRAMES 600
#define REPLAY_FRAMES_F 600.0f
#define REPLAY_LONGEST 0xea24 /* 59,940 frames: 999 seconds */

int replay_advance(void)
{
    GameState *game = &g_match;
    Fighter *f = &g_fighters[game->winner_side];
    float ease = SPEED_EASE;
    float rate = g_replay_play_speed;
    if (game->rule == SC_RULE_PRACTICE) {
        int pad = *game->pad[f->side];
        if (pad & SC_PAD_L)
            g_replay_play_speed += (SPEED_SLOW - rate) * ease;
        if (pad & SC_PAD_R)
            g_replay_play_speed += (SPEED_FAST - g_replay_play_speed) * ease;
    } else {
        g_replay_play_speed +=
            ((f->buttons_held.i_7888 & SC_BTN_GUARD ? 1.0f : SPEED_USUAL) - rate) * ease;
    }
    game->replay_play_index = (int)g_replay_play_position;
    g_replay_blend = njFraction(g_replay_play_position);
    if (!g_system_paused) {
        g_replay_play_position += g_replay_play_speed;
        g_replay_played_frames += g_replay_play_speed;
    }
    if (g_replay_play_position >= REPLAY_FRAMES_F)
        g_replay_play_position -= REPLAY_FRAMES_F;
    if (g_replay_play_position < 0.0f)
        g_replay_play_position += REPLAY_FRAMES_F;
    if ((int)g_replay_play_position != game->replay_play_index || !game->scene_time)
        g_replay_new_frame = 1;
    else
        g_replay_new_frame = 0;
    if (!(g_replay_played_frames < g_replay_play_length) || g_match.scene_time >= REPLAY_LONGEST)
        return 0;
    return 1;
}

/* Record of a fighter: the move, then the frame in quarters with two flags above it. */
#define MOVE_BANK_SHIFT 12
#define FRAME_BITS 0xff
#define FRAME_SHIFT 8
#define RECORD_RINGOUT 0x8000
#define RECORD_BELOW_RING 0x4000

void replay_apply_fighter(Fighter *f)
{
    GameState *game = &g_match;
    int side = f->side;
    int n;
    Replay *replay;
    Rec *rec;
    RecPart *part;
    RecPart *next;
    int key;
    int move;
    unsigned short flags;
    Fighter *opp;
    rec = &(replay = g_work_ram)->rec[n = game->replay_play_index];
    part = &rec->part[side];
    key = f->move_bank << MOVE_BANK_SHIFT | f->move_number;
    if (0)
        key = side; /* SHC regalloc barrier */
    move = part->move;
    if (0)
        move = n; /* SHC regalloc barrier */
    if (0)
        n = move; /* SHC regalloc barrier */
    flags = part->frame;
    if (0)
        part++; /* SHC regalloc barrier */
    if (++n >= REPLAY_FRAMES)
        n = 0;
    if (0)
        move++; /* SHC regalloc barrier */
    rec = &replay->rec[n];
    next = &rec->part[side];
    if (!game->scene_time || move != key)
        fighter_start_move(f);
    f->frame = (float)((flags & FRAME_BITS) << FRAME_SHIFT) / SC_FIXED_ONE;
    f->tick = (int)f->frame;
    if (flags & RECORD_RINGOUT) {
        f->ringout_phase = SC_RINGOUT_FALL_MOVE;
        f->ringout_state = 1;
    } else {
        f->ringout_phase = SC_RINGOUT_NONE;
        f->ringout_state = 0;
    }
    f->ground_height = flags & RECORD_BELOW_RING ? game->ground_level : 0.0f;
    if (0) {
        side = 0;
        part = 0;
    } /* SHC regalloc barrier */
    fighter_update_attack_phase(f);
    opp = f->opponent;
    opp->incoming_attack = f->attack;
    opp->hit_sound = f->attack_sound;
    opp->hit_sound_variant = f->attack_sound_variant;
    opp->hit_sound_count = f->attack_sound_count;
    pose_unpack_snapshot_lerp(f, part, next, g_replay_blend);
    g_system.hits[side] = g_system.fighter_draw_flags[side];
    f->ring_edge_mode = 0;
    face_update(f);
}
