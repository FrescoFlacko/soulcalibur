/* @unit 8c0ee260-8c0ee500 @fill nop:00 -round=zero -speed */
/* Character select: one frame of the mode. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

typedef struct {
    int pad;
    int unk_04[3];
    void (*step)(void);
    char unk_14[0x9C - 0x14];
} Side;

typedef struct {
    char unk_000[0x4C];
    int time_left;
    int timer_on;
    int frame;
    char unk_058[0x60 - 0x58];
    int exit_timer;
    Side side[2];
    Side *cur;
    Side *other;
    char unk_1A4[0x1B4 - 0x1A4];
    int stage;
    int variant;
    char unk_1BC[0x96C - 0x1BC];
    int stages[20];
    char unk_9BC[0x9D0 - 0x9BC];
    int draw_background_on;
} SelectWork;

typedef struct {
    char unk_000[0xB4];
    int mode_time;
    char unk_0B8[0x118 - 0xB8];
    int paused;
    int pause_state;
    char unk_120[0x138 - 0x120];
    int pause_allowed;
} SysWork;

typedef struct {
    int pads[25];
    int mode;
} GameMode;

extern SelectWork g_mode_work;
extern SysWork g_system;
extern GameMode g_match;
extern int g_system_paused;
extern int g_stage_id;
extern int g_match_rule;
extern int g_mission_cursor_y;
extern int rand(void);
extern int stage_get_variant_id(int stage, int variant);
extern void stage_pick_random_released(void);
extern void save_mark_stage_seen(int n);
extern void select_build_team_icons(void);
extern void select_record_character_use(void);
extern void pause_menu_close(void);
extern void select_draw_overlay(void);
extern void select_draw_character_grid(void);
extern void select_draw_background(void);
extern void select_load_stage_previews_step(void);
extern void bgm_fade_out(int n);
extern void fade_start(int a, int b);
extern void bgm_stop(void);
extern void mission_request_data_load(void);

/* Runs one frame of the character select and returns 1 when it is over. That is 50 frames after both players have
 * finished, when the stage is fixed and the use of the characters is counted. */
int select_update(void)
{
    int i, stage_index, can_exit;

    if (g_system.mode_time < 20)
        g_system.pause_allowed = 0;
    if (g_mode_work.exit_timer > 50) {
        Fighter *fighter;
        int size;

        can_exit = g_mode_work.exit_timer > 50 ? 1 : 0;
        stage_index = g_mode_work.stage;
        if (stage_index != -1) {
            if (stage_index == 0) {
                stage_pick_random_released();
            } else {
                int id = stage_get_variant_id(g_mode_work.stages[stage_index], g_mode_work.variant);

                save_mark_stage_seen(id);
                g_stage_id = id;
            }
        }
        if (g_match_rule == SC_RULE_TEAM_BATTLE)
            select_build_team_icons();
        select_record_character_use();
        size = 0x86DC;
        fighter = g_fighters;
        while (fighter < &g_fighters[2]) {
            fighter->tumble_matrix;
            fighter = (Fighter *)((char *)fighter + size);
            fighter->tumble_matrix;
            fighter = (Fighter *)((char *)fighter + size);
        }
        return 1;
    }
    /* The time limit. */
    if (g_mode_work.exit_timer == 0 && g_mission_cursor_y == 1 && g_system_paused == 0)
        g_mode_work.time_left--;
    if (g_mode_work.time_left < 0)
        g_mode_work.time_left = 0;
    if (g_mode_work.exit_timer > 0 && g_system_paused == 0)
        g_mode_work.exit_timer++;
    if (g_system.paused == 0)
        g_mode_work.frame--;
    for (i = 0; i < 2; i++) {
        /* One step for each player. */
        Side *player = &g_mode_work.side[i];

        g_mode_work.cur = player;
        g_mode_work.other = g_mode_work.side + (1 - i);
        player->pad = g_match.pads[i];
        if (player->step)
            g_mode_work.side[i].step();
    }
    /* Pause only while the players can choose. */
    if (g_mode_work.exit_timer) {
        g_system.pause_allowed = 0;
        pause_menu_close();
        g_system.paused = 0;
        g_system.pause_state = 0;
    } else if (g_system.mode_time < 20) {
        g_system.pause_allowed = 0;
    } else {
        g_system.pause_allowed = 1;
    }
    select_draw_overlay();
    select_draw_character_grid();
    if (g_mode_work.draw_background_on)
        select_draw_background();
    select_load_stage_previews_step();
    if (g_mode_work.exit_timer == 20)
        bgm_fade_out(333);
    if (g_mode_work.exit_timer == 40) {
        fade_start(SC_FADE_TO_BLACK, 10);
        bgm_stop();
        if (g_match_rule == SC_RULE_MISSION)
            mission_request_data_load();
    }
    rand();
    return 0;
}
