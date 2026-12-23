/* @unit 8c031800-8c032640 -round=zero -speed */
#include "game/game_state.h"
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
extern int g_pause_menu_handle, g_soft_reset_requested, g_reset_target, g_pause_menu_type, g_pause_release_pending;
typedef struct { int state, pick, unk_08, unk_0C; } Choice;
extern Choice g_menu_choice;
extern int g_pause_menu_window_by_type[];
typedef struct { int n; } Mode;
extern Mode g_match_scene;
extern int g_practice_block_pad, g_system_mode, g_system_pause_player_bit;
typedef struct { char bytes[56]; } MenuDef;
extern MenuDef g_pause_menu_windows[];
extern char k_fmt_controller_removed_line1[], k_fmt_controller_removed_line2[], k_fmt_player_pause[];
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
typedef struct { float x, y, w, h, z; } Box;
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

void mode_change(unsigned int n)
{
    System *sys = &g_system;
    if (!(n & 1))
        sys->previous_main_mode = sys->mode;
    sys->previous_mode = sys->mode;
    sys->mode = n;
    sys->mode_time = -1;
    effect_set_pool_active(0);
    g_fighters[0].hud_text_x = 140.0f;
    g_fighters[1].hud_text_x = 500.0f;
    switch (n) {
    case 21:
    case 23:
    case 45:
        effect_set_pool_active(1);
        break;
    case 1:
        effect_set_pool_active(1);
    case 0:
        sys->play_kind = 1;
        break;
    case 14:
    case 15:
        sys->play_kind = 3;
        sys->stage_on = 0;
        sys->pause_allowed = 0;
        g_fighters[0].hud_text_x = 160.0f;
        g_fighters[1].hud_text_x = 480.0f;
        break;
    case 10:
    case 11:
    case 22:
    case 30:
    case 31:
    case 32:
    case 33:
    case 36:
    case 37:
    case 42:
    case 43:
    case 44:
    case 70:
    case 71:
        break;
    case 48:
    case 49:
        sys->play_kind = 4;
        break;
    case 46:
    case 47:
        sys->pause_allowed = 0;
        break;
    case 60:
    case 61:
    case 62:
    case 63:
        sys->play_kind = 3;
        break;
    case 16:
    case 17:
        sys->pause_allowed = 0;
        g_camera_state.mode = 24;
        break;
    case 38:
    case 39:
        sys->pause_allowed = 0;
        break;
    default:
        sys->play_kind = 0;
        g_camera_state.mode = 24;
        break;
    }
}

void mode_set_return_mode(int n)
{
    g_system_return_mode = n;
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
    Pose *p;
    int i;
    if (g_system.paused == 0) {
        int odd = g_system.frame & 1;
        for (i = 0; i < 2; i++) {
            Fighter *f = &g_fighters[i];
            f->last_root_matrix = f->root_matrix;
            f->last_pose_matrices = f->pose_matrices;
            model_flip_pose_buffers(i, odd);
            f->root_matrix = &g_fighter_models[i].cur->root[1];
            f->pose_matrices = (MtxPair *)g_fighter_models[i].cur;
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

void input_set_soft_reset_enabled(int n)
{
    g_system.soft_reset_enabled = n;
}

void game_exit_if_requested(void)
{
    if (g_system.exit_requested)
        game_exit_to_system();
}

void game_check_disc_open(void)
{
    int n = gdFsGetDrvStat();
    System *sys = &g_system;
    if (n == 6)
        sys->exit_requested = 1;
    if (sys->unk_01EC != 2 && sys->exit_requested)
        game_exit_to_system();
}
typedef struct { short button[4]; int pad_0008[2]; } PadWork;

/* Watches the pads for a reset: A, B, X, Y and Start together. Says if it left the scene. */
int input_check_soft_reset(int unused) {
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
                if (down & 0x8000)
                    if ((on & 0x360) == 0x360)
                        g_soft_reset_requested = 1;
            }
            if (0) i = 0; /* SHC regalloc barrier */
        } else if (sys->soft_reset_enabled) {
            if (g_soft_reset_requested != 0) {
                g_soft_reset_requested = 0;
                g_reset_target = 1;
                mode_change(40);
            }
            for (i = 0; i < 2; i++) {
                unsigned short *pad = g_match.pad[i];
                unsigned short on = pad[0];
                unsigned short down = pad[1];
                if (down & 0x8000) {
                    switch (sys->build_type) {
                    default:
                        if ((on & 0x360) == 0x360) {
                            if (sys->play_kind) {
                                int k;
                                PadWork *p = (PadWork *)sys;
                                k = 0;
                                do {
                                    p->button[3] = 0;
                                    p->button[1] = 0;
                                    p->button[0] = 0;
                                    if (0) sys->exit_requested = 0x360; /* SHC regalloc barrier */
                                    if (77) ; else sys->exit_requested = 0x360;
                                    p++;
                                    k++;
                                } while (k < 5);
                                g_reset_target = 1;
                                sys->settings_changed = 0;
                                mode_change(40);
                            } else {
                                game_exit_to_system();
                                if (0) sys->exit_requested = 0x360; /* SHC regalloc barrier */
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
    kmSetPixelClipping(0, 0, 640, 480);
    switch (mode) {
    case 1:
        menu_prepare_title();
        mode_change(8);
        break;
    case 2:
        switch (g_system.build_type) {
        default:
            mode_change(2);
            break;
        case 15:
        case 12:
            menu_prepare_title();
            mode_change(8);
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
void pause_update(void) {
    System *sys = &g_system;
    GameState *gs = &g_match;
    int i;
    Fighter *two;
    int mode;
    Fighter *base;
    int order;
    int both = 0;
    Fighter *f;
    Fighter *one;
    int allowed;
    int check = 0;
    int state;
    mode = sys->pause_allowed;
    if ((gs->rule == 6) && g_practice_block_pad) {
        unsigned short *pad = gs->pad[3];
        pad[1] = (pad[0] = (pad[3] = 0));
    }
    if (g_pause_menu_handle == -1)
        g_menu_choice.state = 0;
    else
        g_menu_choice = menu_window_update(g_pause_menu_handle, 2100.0f);
    if ((state = sys->mode) != 1 || g_match_scene.n == 1 || g_match_scene.n == 15)
        allowed = 1;
    else
        allowed = 0;
    switch (state) {
    case 15:
        check = 1;
        break;
    case 44:
        mode = 0;
        break;
    case 45:
        if (sys->exit_state == 0)
            check = 1;
        break;
    case 61:
    case 63:
        check = 1;
        mode = -1;
        break;
    case 1:
        switch (gs->scene) {
        case 15:
            if (sys->exit_state == 0) {
                mode = -1;
                check = 1;
            }
            break;
        case 1:
            check = 1;
            break;
        }
        break;
    }
    sys->missing_pads = 0;
    base = g_fighters;
    if (mode) {
        order = g_pause_menu_window_by_type[sys->pause_menu_type];
        f = base;
        if (((mode == 1) && (gs->rule == 12)) && (sys->mode == 1))
            both = 1;
        while (0) ; /* SHC regalloc barrier */
        one = base++;
        two = base;
        i = 0;
        while (i < 2) {
            int bit = 1 << i;
            unsigned short *pad = gs->pad[i];
            int down = pad[1];
            int held;
            while (0) ; /* SHC regalloc barrier */
            if ((f->control_type == 0) || (both && (f == gs->menu_fighter))) {
                if (check && (sys->fade_kind == 0)) {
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
                held = 0x8000 & down;
                switch (g_menu_choice.state) {
                case 0:
                    sys->pause_menu_open = 0;
                    g_pause_menu_handle = -1;
                    if (held && allowed) {
                        int n;
                        while (0) ; /* SHC regalloc barrier */
                        n = order;
                        if (0) i = n; /* SHC regalloc barrier */
                        if (77) ; else g_reset_target = i;
                        if (g_pause_menu_type)
                            n = i + n;
                        g_pause_menu_handle = menu_window_open(&g_pause_menu_windows[n], 0, -1, pad);
                        g_menu_choice.state = 1;
                        vibration_cancel(one);
                        vibration_cancel(two);
                    }
                    if (g_pause_menu_handle != -1) {
                        sys->pause_player_bit = bit;
                        sys->pause_player = i;
                        sys->pause_view = 0;
                    }
                    break;
                case 2:
                    if (held && (g_system_pause_player_bit & bit))
                        menu_window_close(g_pause_menu_handle);
                default:
                    if ((gs->rule == 13) && (g_system_mode == 1)) {
                        sys->pause_menu_open = 0;
                    }
                    else
                    {
                        sys->pause_menu_open = 1;
                        if (sys->pause_player != 2) {
                            input_clear_fighter(f);
                            f->gamepad_held[3] = 0;
                            f->gamepad_held[1] = 0;
                            f->gamepad_held[0] = 0;
                        }
                    }
                    break;
                }
            }
            else if (sys->pause_player_bit == bit) {
                menu_window_close(g_pause_menu_handle);
                sys->pause_menu_open = 0;
            }
            i++, f++;
        }
    }
    sys->paused = 0;
    if (sys->missing_pads) {
        Box box;
        sys->paused = 1;
        text_printf_centered(320.0f, 140.0f, k_fmt_controller_removed_line1, 5000.0f, 0xffe8e8e8);
        text_printf_centered(320.0f, 156.0f, k_fmt_controller_removed_line2, 5000.0f, 0xffe8e8e8);
        box.x = 0.0f;
        box.w = 640.0f;
        box.z = 4000.0f;
        box.y = 132.0f;
        box.h = 48.0f;
        render_fill_box(&box, 0xa0000000, 2);
    }
    else if (sys->pause_delay > 0) {
        sys->paused = -1;
        sys->pause_delay--;
    }
    else
    {
        if (sys->pause_menu_open) {
            switch (sys->pause_view) {
            case 0:
                sys->paused = 1;
                break;
            case 1:
                if ((sys->unk_0042 & 0x3f60) == 0)
                    sys->paused = 1;
                break;
            case 2:
                sys->paused = sys->frame & 7;
                break;
            case 3:
                sys->pause_time = 0;
                sys->paused = 0;
                goto done;
            }
            if (sys->unk_00F8 != -1) {
                switch (gs->rule) {
                case 6:
                case 8:
                    break;
                default:
                    if ((sys->mode == 1) && (g_match_scene.n == 1)) {
                        int slot = sys->pause_player;
                        if (slot < 2) {
                            Fighter *who = &g_fighters[slot];
                            int x;
                            while (0) ; /* SHC regalloc barrier */
                            if (who->on_right_side == 0)
                                x = 120;
                            else
                                x = 520;
                            text_printf_centered((float) x, 140.0f, k_fmt_player_pause, 0xffe8e8e8, 2000.00013f, 0, who->player_number);
                        }
                    }
                    break;
                }
            }
        }
        else
        {
            if (0) gs->rule = -1; /* SHC regalloc barrier */
            sys->pause_time = 0;
            sys->paused = 0;
        }
    done:
        if (g_pause_release_pending && (gs->gamepad_pressed == 0)) {
            if (0) ; /* SHC regalloc barrier */
            sys->paused = -1;
        }
    }
    gs->paused = sys->paused;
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
