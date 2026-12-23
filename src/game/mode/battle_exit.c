/* @unit 8c039ee0-8c03a800 @fill NOP:00 -round=zero -speed */
typedef struct {
    char pad_0000[0xB4];
    int mode_time;
    char pad_00B8[0x60];
    int paused;
    char pad_011C[0x1C];
    int pause_allowed;
    char pad_013C[0x184];
    int select_load_buffer;
    char pad_02C4[0x8C];
    int load_error;
    int select_load_done;
    int exit_target;
    int exit_state;
    int exit_changes_mode;
    int exit_timer;
    char pad_0368[0x110];
    int select_data_ready;
} System;
typedef struct {
    char pad_0000[0x5C30];
    int character;
    int unk_5C34;
    int costume;
    char pad_5C3C[0x80];
    int moveset;
    char pad_5CC0[0x54];
    int body_load_status;
    int unk_5D18;
    int motion_load_status;
    int unk_5D20;
    int weapon_load_status;
    char pad_5D28[0x1C];
    int weapon_variant;
    char pad_5D48[0x2994];
} Fighter;
typedef struct { int unk_00; char name[7][64]; int color[7]; } Loader;

extern System g_system;
extern Fighter g_fighters[2];
extern int g_replay_recording, g_select_archive, g_stage_id, g_work_ram, g_menu_player;
extern char k_fmt_dataread_read_skip[];
extern void bgm_stop(void);
extern void file_queue_abort(void);
extern void effect_pool_disable(void);
extern int archive_read_all(int, int, int, int, int *);
extern void fighter_invalidate_body_file(Fighter *);
extern void fighter_invalidate_move_and_weapon_files(Fighter *);
extern int sprintf(char *buf, char *fmt, ...);
extern void effect_set_pool_active(int);
extern void menu_window_close(int);
extern void bgm_fade_out(int);
extern void bgm_fade_in(int);
extern void fade_start(int, int);
extern void mission_request_data_load(void);
extern void mode_init_battle(int);
extern void fighter_clear_skin_overrides(void);
extern void mode_change(int);
extern void ending_load_start(Fighter *);
extern int ending_load_poll(void);
extern void bgm_restore_volume(void);
extern Loader g_mode_work;
extern int g_stage_base_index;
extern char k_fmt_dataread_file_path[];
extern void scroll_draw(void);
extern void kmSetPixelClipping(int, int, int, int);
extern void versus_screen_update(void);
extern void fighter_set_character(int, int, int);
extern int fighter_body_file_path(int, int, int);
extern int fighter_motion_file_path(int, int);
extern int fighter_weapon_file_path(int, int, int);
extern int fighter_load(int, int, int, int);
extern int stage_load(int);
extern void stage_reset_file_source(void);
extern int stage_file_path(int);
void mode_dataread_set_item_status(int kind, int *col, char *buf, int arg);
extern int round_get_first_scene(void);
extern void bgm_play(int);
extern int rand(void);
extern void screen_wipe_start_preset(int);

int mode_dataread_run(void)
{
    int done = 0;

    if (g_system.mode_time <= 48)
        scroll_draw();
    if (g_system.mode_time >= 48 && g_system.mode_time <= 52)
        kmSetPixelClipping(0, 0, 0, 0);
    versus_screen_update();
    switch (g_system.mode_time) {
    case 42:
        fighter_set_character(0, g_fighters[0].character, g_fighters[0].costume);
        fighter_set_character(1, g_fighters[1].character, g_fighters[1].costume);
        sprintf(g_mode_work.name[0], k_fmt_dataread_file_path, fighter_body_file_path(0, g_fighters[0].character, g_fighters[0].costume));
        sprintf(g_mode_work.name[1], k_fmt_dataread_file_path, fighter_motion_file_path(0, g_fighters[0].moveset));
        sprintf(g_mode_work.name[2], k_fmt_dataread_file_path, fighter_weapon_file_path(0, g_fighters[0].moveset, g_fighters[0].weapon_variant));
        break;
    case 44:
        if (!fighter_load(0, g_fighters[0].character, g_fighters[0].costume, 0))
            return;
        if (g_system.load_error)
            return;
        mode_dataread_set_item_status(g_fighters[0].body_load_status, &g_mode_work.color[0], g_mode_work.name[0], fighter_body_file_path(0, g_fighters[0].character, g_fighters[0].costume));
        mode_dataread_set_item_status(g_fighters[0].motion_load_status, &g_mode_work.color[1], g_mode_work.name[1], fighter_motion_file_path(0, g_fighters[0].moveset));
        mode_dataread_set_item_status(g_fighters[0].weapon_load_status, &g_mode_work.color[2], g_mode_work.name[2], fighter_weapon_file_path(0, g_fighters[0].moveset, g_fighters[0].weapon_variant));
        sprintf(g_mode_work.name[3], k_fmt_dataread_file_path, fighter_body_file_path(1, g_fighters[1].character, g_fighters[1].costume));
        sprintf(g_mode_work.name[4], k_fmt_dataread_file_path, fighter_motion_file_path(1, g_fighters[1].moveset));
        sprintf(g_mode_work.name[5], k_fmt_dataread_file_path, fighter_weapon_file_path(1, g_fighters[1].moveset, g_fighters[1].weapon_variant));
        break;
    case 46:
        if (!fighter_load(1, g_fighters[1].character, g_fighters[1].costume, 0))
            return;
        if (g_system.load_error)
            return;
        mode_dataread_set_item_status(g_fighters[1].body_load_status, &g_mode_work.color[3], g_mode_work.name[3], fighter_body_file_path(1, g_fighters[1].character, g_fighters[1].costume));
        mode_dataread_set_item_status(g_fighters[1].motion_load_status, &g_mode_work.color[4], g_mode_work.name[4], fighter_motion_file_path(1, g_fighters[1].moveset));
        mode_dataread_set_item_status(g_fighters[1].weapon_load_status, &g_mode_work.color[5], g_mode_work.name[5], fighter_weapon_file_path(1, g_fighters[1].moveset, g_fighters[1].weapon_variant));
        stage_reset_file_source();
        sprintf(g_mode_work.name[6], k_fmt_dataread_file_path, stage_file_path(g_stage_id));
        break;
    case 48:
        if (!stage_load(g_stage_id))
            return;
        if (g_system.load_error)
            return;
        g_mode_work.color[6] = 0xfff0f0f0;
        break;
    case 50:
        if (round_get_first_scene() != 9) {
            bgm_play(g_stage_base_index);
            bgm_fade_in(0);
        }
        break;
    case 52:
        screen_wipe_start_preset((int)((rand() & 0x7fff) * 0.000244140625f));
        done = 1;
        break;
    }
    return done;
}

void select_load_data_start(int buf)
{
    buf = (buf + 31) & ~31;
    g_system.select_load_buffer = buf;
    if (g_system.select_data_ready == 0) {
        g_system.select_load_done = 0;
        bgm_stop();
        file_queue_abort();
        effect_pool_disable();
        g_replay_recording = 0;
        g_select_archive = archive_read_all(1, 0, buf, 0, &g_system.select_load_done);
        fighter_invalidate_body_file(&g_fighters[0]);
        fighter_invalidate_move_and_weapon_files(&g_fighters[0]);
        fighter_invalidate_body_file(&g_fighters[1]);
        fighter_invalidate_move_and_weapon_files(&g_fighters[1]);
    } else
        g_system.select_load_done = 1;
}

void mode_dataread_set_item_status(int kind, int *col, char *buf, int arg)
{
    switch (kind) {
    case 0:
        *col = 0xffe80000;
        break;
    case 1:
        *col = 0xffe8e8e8;
        break;
    case 2:
        *col = 0xff00e8e8;
        sprintf(buf, k_fmt_dataread_read_skip, arg);
        break;
    }
}

void battle_exit_clear(void)
{
    g_system.exit_state = 0;
    g_system.exit_changes_mode = 0;
}

void battle_exit_to_select(int id)
{
    g_system.exit_state = 1;
    g_system.exit_changes_mode = 1;
    g_system.exit_target = 0;
    g_system.exit_timer = g_system.exit_timer > 120 ? 120 : g_system.exit_timer;
    g_system.exit_timer = g_system.exit_timer < 64 ? 64 : g_system.exit_timer;
    if (g_stage_id == 12) {
    }
    effect_set_pool_active(0);
    menu_window_close(id);
}

void battle_exit_to_mission_menu(int id)
{
    g_system.exit_state = 1;
    g_system.exit_changes_mode = 0;
    g_system.exit_target = 1;
    g_system.exit_timer = g_system.exit_timer > 120 ? 120 : g_system.exit_timer;
    g_system.exit_timer = g_system.exit_timer < 64 ? 64 : g_system.exit_timer;
    menu_window_close(id);
}

void battle_exit_to_ending(void)
{
    g_system.exit_state = 7;
    g_system.exit_timer = 120;
}

void battle_exit_cancel(void)
{
    g_system.exit_state = 0;
    g_system.exit_changes_mode = 0;
    bgm_stop();
    file_queue_abort();
}

int battle_exit_update(void)
{
    int state, t;

    if (g_system.exit_state == 0)
        return 0;
    if (g_system.paused != 0)
        return 0;
    g_system.exit_timer--;
    t = g_system.exit_timer;
    state = g_system.exit_state;
    if (state < 7) {
        if (t <= 120 && state == 1) {
            bgm_fade_out(800);
            effect_set_pool_active(-1);
            g_system.exit_state = 2;
        }
        if (t <= 64 && state == 2) {
            effect_set_pool_active(0);
            fade_start(6, 64);
            g_system.pause_allowed = 0;
            g_system.exit_state = 3;
        }
        if (t <= 62 && state == 3) {
            bgm_stop();
            file_queue_abort();
            g_system.exit_state = 4;
        }
        if (t <= 60 && state == 4) {
            switch (g_system.exit_target) {
            case 0:
                if (g_system.select_data_ready == 0)
                    select_load_data_start(g_work_ram);
                break;
            case 1:
                mission_request_data_load();
                break;
            }
            g_system.exit_state = 5;
        }
        if (t == 0) {
            if (g_system.exit_changes_mode != 0) {
                bgm_fade_out(0);
                bgm_fade_in(0);
                mode_init_battle(g_menu_player);
                fighter_clear_skin_overrides();
                mode_change(14);
            }
            g_system.exit_state = 6;
            return 1;
        }
    } else {
        if (t <= 120 && state == 7) {
            bgm_fade_out(480);
            fade_start(6, 64);
            g_system.exit_state = 8;
        }
        if (t <= 90 && state == 8) {
            bgm_stop();
            file_queue_abort();
            g_system.exit_state = 9;
        }
        if (t <= 88 && state == 9) {
            ending_load_start(g_fighters);
            g_system.exit_state = 10;
        }
        if (t <= 0 && state == 10) {
            if (ending_load_poll()) {
                bgm_restore_volume();
                bgm_fade_out(0);
                bgm_fade_in(0);
                file_queue_abort();
                effect_set_pool_active(0);
                mode_change(42);
                g_system.exit_state = 0;
                return 1;
            }
        }
    }
    return 0;
}
