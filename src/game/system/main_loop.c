/* @unit 8c031800-8c032640 -round=zero -speed */
/* The main loop: runs the current mode, changes modes, and handles pause, soft reset and the
   disc lid. */
#include "game/game_state.h"
#include "game/sc_ui_defs.h"

#define RESET_TO_TITLE 1 /* where game_reset_scene() goes to */
#define RESET_TO_START 2 /* the title or the character select, by the build */

extern Fighter g_fighters[2];
extern System g_system;
extern int effect_set_pool_active(int n);
extern Camera g_camera_state;
extern int g_system_return_mode;
extern void save_tick_play_time(void);
extern void (*g_mode_table[])(void);
extern void model_flip_pose_buffers(int n0, int n1);
extern void vmu_lcd_update(void);
extern Model g_fighter_models[2];
extern void game_exit_to_system(void);
extern int gdFsGetDrvStat(void);
extern GameState g_match;
extern int g_pause_menu_handle, g_soft_reset_requested, g_reset_target, g_pause_menu_type,
    g_pause_release_pending;
typedef struct {
    int state, pick, unk_08, unk_0C;
} Choice;
extern Choice g_menu_choice;
extern int g_pause_menu_window_by_type[];
typedef struct {
    int n;
} Mode;
extern Mode g_match_scene;
extern int g_practice_block_pad, g_system_mode, g_system_pause_player_bit;
typedef struct {
    char bytes[56];
} MenuDef;
extern MenuDef g_pause_menu_windows[];
extern char k_fmt_controller_removed_line1[], k_fmt_controller_removed_line2[],
    k_fmt_player_pause[];
extern void screen_wipe_update(void);
extern void hud_draw_start_prompt(void);
extern void camera_update(void);
extern void camera_build_view_matrix(void);
extern void fighter_draw_all(void);
extern void stage_apply_draw_flags(void);
extern void hud_draw_info_text(void);
extern void color_clamp_apply(void);
extern void message_draw_all(void);
extern void caption_update_all(void);
extern void file_queue_abort(void);
extern void battle_exit_cancel(void);
extern void game_reset_session(void);
extern void showcase_unlock_pad(void);
extern void menu_window_clear_all(void);
extern void help_init(void);
extern void message_clear_all(void);
extern void caption_clear_from(int n);
extern void color_clamp_reset(void);
extern void kmSetPixelClipping(int x0, int y0, int x1, int y1);
extern void menu_prepare_title(void);
extern void menu_window_close(int slot);
extern Choice menu_window_update(int slot, float z);
extern int input_get_player_port(int n);
extern int menu_window_open(MenuDef *def, int a, int b, unsigned short *pad);
extern void vibration_cancel(Fighter *f);
extern void input_clear_fighter(Fighter *f);
extern void text_printf_centered(float x, float y, char *fmt, ...);
typedef struct {
    float x, y, w, h, z;
} Box;
extern void render_fill_box(Box *box, int color, int n);
void mode_run_current(void);
void game_begin_frame(void);
void game_check_disc_open(void);
void mode_change(unsigned int n);
int input_check_soft_reset(int n);
void pause_update(void);

int game_update_frame(void)
{
    screen_wipe_update();
    pause_update();
    game_begin_frame();
    hud_draw_start_prompt();
    input_check_soft_reset(0);
    mode_run_current();
    camera_update();
    camera_build_view_matrix();
    fighter_draw_all();
    stage_apply_draw_flags();
    hud_draw_info_text();
    color_clamp_apply();
    message_draw_all();
    caption_update_all();
    vmu_lcd_update();
    return 0;
}

/* Changes to a new mode. Even modes are the set-up of the odd mode that follows them, so entering one means
 * leaving a main mode, which is remembered. Each mode sets what it needs: the effects, whether the game can be
 * paused, and what the game is doing in general (play_kind). */
void mode_change(unsigned int mode)
{
    System *sys = &g_system;
    if (!(mode & 1))
        sys->previous_main_mode = sys->mode;
    sys->previous_mode = sys->mode;
    sys->mode = mode;
    sys->mode_time = -1;
    effect_set_pool_active(0);
    g_fighters[0].hud_text_x = 140.0f;
    g_fighters[1].hud_text_x = 500.0f;
    switch (mode) {
    case SC_MODE_DEMO:
    case SC_MODE_ENBU:
    case SC_MODE_ENBU_THEATER:
        effect_set_pool_active(1);
        break;
    case SC_MODE_GAME:
        effect_set_pool_active(1);
    case SC_MODE_GAME_INIT:
        sys->play_kind = SC_PLAY_IN_GAME;
        break;
    case SC_MODE_CHARACTER_SELECT_INIT:
    case SC_MODE_CHARACTER_SELECT:
        sys->play_kind = SC_PLAY_SELECT;
        sys->stage_on = 0;
        sys->pause_allowed = 0;
        g_fighters[0].hud_text_x = 160.0f;
        g_fighters[1].hud_text_x = 480.0f;
        break;
    case SC_MODE_GAME_START_INIT:
    case SC_MODE_GAME_START:
    case SC_MODE_ENBU_INIT:
    case SC_MODE_AUTOLOAD_INIT:
    case SC_MODE_AUTOLOAD:
    case SC_MODE_AUTOSAVE_INIT:
    case SC_MODE_AUTOSAVE:
    case SC_MODE_ENDING_INIT:
    case SC_MODE_ENDING:
    case SC_MODE_ENDING_THEATER_INIT:
    case SC_MODE_ENDING_THEATER:
    case SC_MODE_ENBU_THEATER_INIT:
    case SC_MODE_OPENING_INIT:
    case SC_MODE_OPENING:
        break;
    case SC_MODE_OPTION_INIT:
    case SC_MODE_OPTION:
        sys->play_kind = SC_PLAY_OPTION;
        break;
    case SC_MODE_OPENING_THEATER_INIT:
    case SC_MODE_OPENING_THEATER:
        sys->pause_allowed = 0;
        break;
    case SC_MODE_GALLERY_INIT:
    case SC_MODE_GALLERY:
    case SC_MODE_MISSION_INIT:
    case SC_MODE_MISSION:
        sys->play_kind = SC_PLAY_SELECT;
        break;
    case SC_MODE_DATA_READ_INIT:
    case SC_MODE_DATA_READ:
        sys->pause_allowed = 0;
        g_camera_state.mode = SC_CAM_OFF;
        break;
    case SC_MODE_RESULT_INIT:
    case SC_MODE_RESULT:
        sys->pause_allowed = 0;
        break;
    default:
        sys->play_kind = SC_PLAY_ATTRACT;
        g_camera_state.mode = SC_CAM_OFF;
        break;
    }
}

void mode_set_return_mode(int mode)
{
    g_system_return_mode = mode;
}

void mode_run_current(void)
{
    System *sys = &g_system;
    g_mode_table[sys->mode]();
    save_tick_play_time();
    if (sys->paused == 0)
        sys->mode_time++;
}

void game_begin_frame(void)
{
    Pose *pose;
    int i;
    if (g_system.paused == 0) {
        int odd = g_system.frame & 1;
        for (i = 0; i < 2; i++) {
            Fighter *fighter = &g_fighters[i];
            fighter->last_root_matrix = fighter->root_matrix;
            fighter->last_pose_matrices = fighter->pose_matrices;
            model_flip_pose_buffers(i, odd);
            fighter->root_matrix = &g_fighter_models[i].cur->root[1];
            fighter->pose_matrices = (MtxPair *)g_fighter_models[i].cur;
        }
    }
    g_system.frame++;
    g_system.frame_bit_1 = g_system.frame & 1;
    g_system.frame_bit_2 = g_system.frame & 2;
    g_system.frame_bit_4 = g_system.frame & 4;
    g_system.frame_bit_8 = g_system.frame & 8;
    g_system.frame_bit_16 = g_system.frame & 16;
    g_system.frame_bit_32 = g_system.frame & 32;
}

void game_update_frame_tail(void)
{
    vmu_lcd_update();
}

void input_set_soft_reset_enabled(int enabled)
{
    g_system.soft_reset_enabled = enabled;
}

void game_exit_if_requested(void)
{
    if (g_system.exit_requested)
        game_exit_to_system();
}

void game_check_disc_open(void)
{
    int drive_status = gdFsGetDrvStat();
    System *sys = &g_system;
    if (drive_status == 6)
        sys->exit_requested = 1;
    if (sys->unk_01EC != 2 && sys->exit_requested)
        game_exit_to_system();
}
typedef struct {
    short button[4];
    int pad_0008[2];
} PadWork;

/* Watches the pads for a reset: A, B, X, Y and Start together. Says if it left the scene. */
int input_check_soft_reset(int unused)
{
    System *sys;
    int i;
    game_check_disc_open();
    sys = &g_system;
    if (sys->exit_requested == 0) {
        if (sys->unk_01EC == 2) {
            for (i = 0; i < 2; i++) {
                unsigned short *pad = g_match.pad[i];
                unsigned short on = pad[0];
                unsigned short down = pad[1];
                if (down & SC_PAD_START)
                    if ((on & SC_PAD_FACE) == SC_PAD_FACE)
                        g_soft_reset_requested = 1;
            }
            if (0)
                i = 0; /* SHC regalloc barrier */
        } else if (sys->soft_reset_enabled) {
            if (g_soft_reset_requested != 0) {
                g_soft_reset_requested = 0;
                g_reset_target = RESET_TO_TITLE;
                mode_change(SC_MODE_RESET_INIT);
            }
            for (i = 0; i < 2; i++) {
                unsigned short *pad = g_match.pad[i];
                unsigned short on = pad[0];
                unsigned short down = pad[1];
                if (down & SC_PAD_START) {
                    switch (sys->build_type) {
                    default:
                        if ((on & SC_PAD_FACE) == SC_PAD_FACE) {
                            if (sys->play_kind) {
                                int k;
                                PadWork *pad_work = (PadWork *)sys;
                                k = 0;
                                do {
                                    pad_work->button[3] = 0;
                                    pad_work->button[1] = 0;
                                    pad_work->button[0] = 0;
                                    if (0)
                                        sys->exit_requested = 0x360; /* SHC regalloc barrier */
                                    if (77)
                                        ;
                                    else
                                        sys->exit_requested = 0x360; /* SHC regalloc barrier */
                                    pad_work++;
                                    k++;
                                } while (k < 5);
                                g_reset_target = RESET_TO_TITLE;
                                sys->settings_changed = 0;
                                mode_change(SC_MODE_RESET_INIT);
                            } else {
                                game_exit_to_system();
                                if (0)
                                    sys->exit_requested = 0x360; /* SHC regalloc barrier */
                            }
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

void input_request_soft_reset(void)
{
    g_soft_reset_requested = 1;
}

void game_reset_scene(int mode)
{
    int i;
    g_system.start_prompt = 1;
    file_queue_abort();
    battle_exit_cancel();
    game_reset_session();
    showcase_unlock_pad();
    menu_window_clear_all();
    help_init();
    g_pause_menu_handle = -1;
    *(int *)((&g_pause_menu_windows[2])->bytes + 52) = 0;
    message_clear_all();
    caption_clear_from(4);
    color_clamp_reset();
    g_system.active_stage_draw_flags = 0;
    for (i = 0; i < 2; i++)
        g_system.unk_0154[i] = 0;
    kmSetPixelClipping(0, 0, SC_SCREEN_WIDTH, SC_SCREEN_HEIGHT);
    switch (mode) {
    case RESET_TO_TITLE:
        menu_prepare_title();
        mode_change(SC_MODE_TITLE_INIT);
        break;
    case RESET_TO_START:
        switch (g_system.build_type) {
        default:
            mode_change(SC_MODE_SELECT_INIT);
            break;
        case 15:
        case 12:
            menu_prepare_title();
            mode_change(SC_MODE_TITLE_INIT);
            break;
        }
        break;
    }
}

void pause_menu_close(void)
{
    menu_window_close(g_pause_menu_handle);
    g_pause_menu_handle = -1;
    g_system.paused = g_system.pause_menu_open = 0;
}

/* Works out if the game is paused, and who paused it. */
void pause_update(void)
{
    System *sys = &g_system;
    GameState *game = &g_match;
    int i;
    Fighter *two;
    int mode;
    Fighter *base;
    int order;
    int both = 0;
    Fighter *fighter;
    Fighter *one;
    int allowed;
    int check = 0;
    int state;
    mode = sys->pause_allowed;
    if ((game->rule == SC_RULE_PRACTICE) && g_practice_block_pad) {
        unsigned short *pad = game->pad[3];
        pad[1] = (pad[0] = (pad[3] = 0));
    }
    /* Read the choice made in the open pause menu. */
    if (g_pause_menu_handle == -1)
        g_menu_choice.state = 0;
    else
        g_menu_choice = menu_window_update(g_pause_menu_handle, SC_WINDOW_DEPTH_FRONT);
    if ((state = sys->mode) != 1 || g_match_scene.n == SC_SCENE_FIGHT ||
        g_match_scene.n == SC_SCENE_PROFILE)
        allowed = 1;
    else
        allowed = 0;
    /* Which modes check for missing controllers and allow pausing. */
    switch (state) {
    case SC_MODE_CHARACTER_SELECT:
        check = 1;
        break;
    case SC_MODE_ENBU_THEATER_INIT:
        mode = 0;
        break;
    case SC_MODE_ENBU_THEATER:
        if (sys->exit_state == 0)
            check = 1;
        break;
    case SC_MODE_GALLERY:
    case SC_MODE_MISSION:
        check = 1;
        mode = -1;
        break;
    case SC_MODE_GAME:
        switch (game->scene) {
        case SC_SCENE_PROFILE:
            if (sys->exit_state == 0) {
                mode = -1;
                check = 1;
            }
            break;
        case SC_SCENE_FIGHT:
            check = 1;
            break;
        }
        break;
    }
    sys->missing_pads = 0;
    base = g_fighters;
    if (mode) {
        order = g_pause_menu_window_by_type[sys->pause_menu_type];
        fighter = base;
        if (((mode == 1) && (game->rule == SC_RULE_BATTLE_THEATER)) && (sys->mode == SC_MODE_GAME))
            both = 1;
        while (0)
            ; /* SHC regalloc barrier */
        one = base++;
        two = base;
        i = 0;
        /* Each player: look for a missing controller, then open or close the menu. */
        while (i < 2) {
            int bit = 1 << i;
            unsigned short *pad = game->pad[i];
            int down = pad[1];
            int held;
            while (0)
                ; /* SHC regalloc barrier */
            if ((fighter->control_type == SC_CONTROL_HUMAN) ||
                (both && (fighter == game->menu_fighter))) {
                if (check && (sys->fade_kind == SC_FADE_NONE)) {
                    int who;
                    if (sys->ports_swapped == 0)
                        who = i;
                    else
                        who = 1 - i;
                    if (input_get_player_port(who) < 0)
                        sys->missing_pads |= 1 << i;
                }
                if (mode == -1)
                    break;
                held = SC_PAD_START & down;
                switch (g_menu_choice.state) {
                case SC_WINDOW_FREE:
                    sys->pause_menu_open = 0;
                    g_pause_menu_handle = -1;
                    if (held && allowed) {
                        int player;
                        while (0)
                            ; /* SHC regalloc barrier */
                        player = order;
                        if (0)
                            i = player; /* SHC regalloc barrier */
                        if (77)
                            ;
                        else
                            g_reset_target = i; /* SHC regalloc barrier */
                        if (g_pause_menu_type)
                            player = i + player;
                        g_pause_menu_handle =
                            menu_window_open(&g_pause_menu_windows[player], 0, -1, pad);
                        g_menu_choice.state = 1;
                        vibration_cancel(one);
                        vibration_cancel(two);
                    }
                    if (g_pause_menu_handle != -1) {
                        sys->pause_player_bit = bit;
                        sys->pause_player = i;
                        sys->pause_view = SC_PAUSE_VIEW_STILL;
                    }
                    break;
                case SC_WINDOW_ACTIVE:
                    if (held && (g_system_pause_player_bit & bit))
                        menu_window_close(g_pause_menu_handle);
                default:
                    if ((game->rule == SC_RULE_CHARACTER_PROFILES) &&
                        (g_system_mode == SC_MODE_GAME)) {
                        sys->pause_menu_open = 0;
                    } else {
                        sys->pause_menu_open = 1;
                        if (sys->pause_player != 2) {
                            input_clear_fighter(fighter);
                            fighter->gamepad_held[3] = 0;
                            fighter->gamepad_held[1] = 0;
                            fighter->gamepad_held[0] = 0;
                        }
                    }
                    break;
                }
            } else if (sys->pause_player_bit == bit) {
                menu_window_close(g_pause_menu_handle);
                sys->pause_menu_open = 0;
            }
            i++, fighter++;
        }
    }
    /* Decide whether the game stands still this frame. */
    sys->paused = 0;
    if (sys->missing_pads) {
        Box box;
        sys->paused = 1;
        text_printf_centered(SC_SCREEN_CENTER_X, 140.0f, k_fmt_controller_removed_line1, 5000.0f,
                             SC_COLOR_WHITE);
        text_printf_centered(SC_SCREEN_CENTER_X, 156.0f, k_fmt_controller_removed_line2, 5000.0f,
                             SC_COLOR_WHITE);
        box.x = 0.0f;
        box.w = SC_SCREEN_WIDTH_F;
        box.z = 4000.0f;
        box.y = 132.0f;
        box.h = 48.0f;
        render_fill_box(&box, 0xa0000000, SC_LIST_TRANSLUCENT);
    } else if (sys->pause_delay > 0) {
        sys->paused = -1;
        sys->pause_delay--;
    } else {
        if (sys->pause_menu_open) {
            /* How the picture behaves behind the pause menu. */
            switch (sys->pause_view) {
            case SC_PAUSE_VIEW_STILL:
                sys->paused = 1;
                break;
            case SC_PAUSE_VIEW_HOLD:
                if ((sys->unk_0042 & 0x3f60) == 0)
                    sys->paused = 1;
                break;
            case SC_PAUSE_VIEW_SLOW:
                sys->paused = sys->frame & 7;
                break;
            case SC_PAUSE_VIEW_RUNNING:
                sys->pause_time = 0;
                sys->paused = 0;
                goto done;
            }
            if (sys->unk_00F8 != -1) {
                switch (game->rule) {
                case SC_RULE_PRACTICE:
                case SC_RULE_MISSION:
                    break;
                default:
                    if ((sys->mode == SC_MODE_GAME) && (g_match_scene.n == SC_SCENE_FIGHT)) {
                        int slot = sys->pause_player;
                        if (slot < 2) {
                            Fighter *who = &g_fighters[slot];
                            int x;
                            while (0)
                                ; /* SHC regalloc barrier */
                            if (who->on_right_side == 0)
                                x = 120;
                            else
                                x = 520;
                            text_printf_centered((float)x, 140.0f, k_fmt_player_pause,
                                                 SC_COLOR_WHITE, 2000.00013f, 0,
                                                 who->player_number);
                        }
                    }
                    break;
                }
            }
        } else {
            if (0)
                game->rule = -1; /* SHC regalloc barrier */
            sys->pause_time = 0;
            sys->paused = 0;
        }
    done:
        /* A pending release also holds the game while no button is pressed. */
        if (g_pause_release_pending && (game->gamepad_pressed == 0)) {
            if (0)
                ; /* SHC regalloc barrier */
            sys->paused = -1;
        }
    }
    /* Count paused frames and game frames separately. */
    game->paused = sys->paused;
    if (sys->paused)
        sys->pause_time++;
    else
        sys->game_frame++;
}

void pause_noop_stub(void)
{
}

void pause_reset(void)
{
    System *sys = &g_system;
    sys->pause_player = 0;
    sys->pause_delay = 0;
    sys->pause_menu_open = 0;
    sys->missing_pads = 0;
    g_pause_release_pending = 0;
}
