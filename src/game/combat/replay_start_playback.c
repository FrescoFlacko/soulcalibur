/* @unit 8c023580-8c023780 @fill NOP:00 -round=zero -speed */
#include "game/combat.h"

extern GameState g_match;
extern Fighter g_fighters[2];
extern float g_replay_played_frames;
extern float g_replay_play_position;
extern float g_replay_play_length;
extern float g_replay_play_speed;
extern int g_replay_frame_event_count;
extern int g_replay_frame_event_start;

#define MIN(a, b) ((b) < (a) ? (b) : (a))
extern void fighter_reset_move_queue();
extern void fighter_clear_buffered_move();
extern void fighter_ringout_reset();
extern void fighter_reset_action_state();
extern void weapon_reset_form();
extern void weapon_set_visible_parts();
extern void vibration_cancel();
extern void round_set_scene();

void replay_end_frame(void)
{
    GameState *gs = &g_match;
    int n = g_replay_frame_event_count;
    Rec *rec = gs->record;

    if (!n)
        rec->event = 0xffff;
    else
        rec->event = n << 12 | g_replay_frame_event_start;
    gs->replay_length += 1.0f;
    gs->replay_position += 1.0f;
    if (gs->replay_position >= 600.0f)
        gs->replay_position = 0.0f;
}

void replay_start_playback(int mode)
{
    Fighter *f;

    g_match.replay_mode = mode;
    g_replay_played_frames = 0.0f;
    switch (g_match.replay_mode) {
    case 0:
        g_replay_play_length = MIN(g_match.replay_length, 300.0f) + -1.0f;
        g_replay_play_position = g_match.replay_position - g_replay_play_length + 1.0f;
        break;
    case 1:
        g_replay_play_length = MIN(g_match.replay_length, 120.0f) + -1.0f;
        g_replay_play_position = g_match.replay_position - g_replay_play_length + 1.0f;
        break;
    }
    if (g_replay_play_position < 0.0f)
        g_replay_play_position += 600.0f;
    g_match.replay_play_index = (int)g_replay_play_position;
    g_replay_play_speed = 0.8f;
    for (f = g_fighters; f <= &g_fighters[1]; f++) {
        fighter_reset_move_queue(f);
        fighter_clear_buffered_move(f);
        fighter_ringout_reset(f);
        fighter_reset_action_state(f);
        weapon_reset_form(f);
        weapon_set_visible_parts(f, -1);
        vibration_cancel(f);
    }
    round_set_scene(23);
    g_fighters[0].input_enabled = g_fighters[1].input_enabled = 0;
    g_match.replay_recording = 0;
}
