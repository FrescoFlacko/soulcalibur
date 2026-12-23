/* @unit 8c023780-8c023b00 -round=zero -speed */
#include "game/battle.h"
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
int replay_advance(void)
{
    GameState *gs = &g_match;
    Fighter *f = &g_fighters[gs->winner_side];
    float k = 0.125f;
    float rate = g_replay_play_speed;
    if (gs->rule == 6) {
        int pad = *gs->pad[f->side];
        if (pad & 4)
            g_replay_play_speed += (0.6f - rate) * k;
        if (pad & 8)
            g_replay_play_speed += (1.2f - g_replay_play_speed) * k;
    } else {
        g_replay_play_speed += ((f->buttons_held.i_7888 & 0x40 ? 1.0f : 0.8f) - rate) * k;
    }
    gs->replay_play_index = (int)g_replay_play_position;
    g_replay_blend = njFraction(g_replay_play_position);
    if (!g_system_paused) {
        g_replay_play_position += g_replay_play_speed;
        g_replay_played_frames += g_replay_play_speed;
    }
    if (g_replay_play_position >= 600.0f)
        g_replay_play_position -= 600.0f;
    if (g_replay_play_position < 0.0f)
        g_replay_play_position += 600.0f;
    if ((int)g_replay_play_position != gs->replay_play_index || !gs->scene_time)
        g_replay_new_frame = 1;
    else
        g_replay_new_frame = 0;
    if (!(g_replay_played_frames < g_replay_play_length) || g_match.scene_time >= 0xea24)
        return 0;
    return 1;
}
void replay_apply_fighter(Fighter *f)
{
    GameState *gs = &g_match;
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
    rec = &(replay = g_work_ram)->rec[n = gs->replay_play_index];
    part = &rec->part[side];
    key = f->move_bank << 12 | f->move_number;
    if (0) key = side; /* SHC regalloc barrier */
    move = part->move;
    if (0) move = n; /* SHC regalloc barrier */
    if (0) n = move;
    flags = part->frame;
    if (0) part++; /* SHC regalloc barrier */
    if (++n >= 600)
        n = 0;
    if (0) move++; /* SHC regalloc barrier */
    rec = &replay->rec[n];
    next = &rec->part[side];
    if (!gs->scene_time || move != key)
        fighter_start_move(f);
    f->frame = (float)((flags & 0xff) << 8) / 4096.0f;
    f->tick = (int)f->frame;
    if (flags & 0x8000) {
        f->ringout_phase = 5;
        f->ringout_state = 1;
    } else {
        f->ringout_phase = 0;
        f->ringout_state = 0;
    }
    f->ground_height = flags & 0x4000 ? gs->ground_level : 0.0f;
    if (0) { side = 0; part = 0; } /* SHC regalloc barrier */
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
