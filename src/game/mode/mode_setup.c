/* @unit 8c0332a0-8c0335c0 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern float g_start_prompt_text;
extern unsigned char g_start_prompt_texts[];
#define SET_SYS_MODE(n) { int mode = (n); sys->start_prompt = mode; g_start_prompt_text = g_start_prompt_texts[mode]; }
#define SET_MODE(n) { int mode = (n); g_system.start_prompt = mode; g_start_prompt_text = g_start_prompt_texts[mode]; }

extern int g_reset_target;
extern int g_autoload_size;
extern void game_reset_scene();
extern void mode_change();
extern void enbu_init_order(void);
extern void input_set_soft_reset_enabled();
extern void game_reset_session(void);
extern void fade_start();
extern void game_load_common_data_start(void);
extern int game_load_common_data_update(void);
extern void screen_set_visible();
extern void mode_return_to_scene();
extern void save_autoload_start(void);
extern int save_autoload_run(void);
extern void save_autosave_start(void);
extern int save_autosave_run(void);
extern void menu_prepare_title(void);
extern void save_release_start(void);

void mode_change_to_setup(void)
{
    game_reset_scene(0);
    mode_change(4);
    SET_MODE(-1);
    enbu_init_order();
    g_system.attract_count = 0;
}

void mode_change_to_attract(void)
{
    int n;
    input_set_soft_reset_enabled(1);
    game_reset_session();
    if ((g_system.attract_count++) & 1)
        n = 18;
    else
        n = 70;
    input_set_soft_reset_enabled(-1);
    mode_change(n);
    fade_start(5, 30);
}

void mode_setup_init(void)
{
    input_set_soft_reset_enabled(1);
    SET_MODE(-1);
    game_load_common_data_start();
    mode_change(5);
}

void mode_setup_update(void)
{
    if (game_load_common_data_update()) {
        System *sys;

        mode_change(30);
        sys = &g_system;
        if (sys->common_data_end > 0x1dac00)
            sys->load_error = 3;
    }
}

void mode_reset_init(void)
{
    screen_set_visible(1);
    game_reset_scene(0);
    SET_MODE(-1);
    mode_change(41);
}

void mode_reset_update(void)
{
    System *sys = &g_system;

    if (sys->mode_time > 2) {
        game_reset_scene(g_reset_target);
        if (sys->settings_changed) {
            SET_SYS_MODE(-1);
            mode_return_to_scene(sys->mode);
            mode_change(52);
        }
    }
}

void mode_autoload_init(void)
{
    save_autoload_start();
    SET_MODE(-1);
    fade_start(5, 20);
    mode_change(31);
}

void mode_autoload_update(void)
{
    if (save_autoload_run()) {
        mode_change_to_attract();
        if (g_autoload_size) {
            mode_return_to_scene(g_system.mode);
            mode_change(52);
        }
    }
}

void mode_autosave_init(void)
{
    save_autosave_start();
    mode_change(33);
}

void mode_autosave_update(void)
{
    if (save_autosave_run()) {
        System *sys;

        if (g_autoload_size) {
            mode_change(52);
            return;
        }
        sys = &g_system;
        mode_change(sys->return_mode);
        game_reset_session();
        switch (sys->mode) {
        case 8:
            menu_prepare_title();
            break;
        case 10:
            sys->play_kind = 5;
            break;
        }
        input_set_soft_reset_enabled(1);
    }
}

void mode_release_init(void)
{
    save_release_start();
    mode_change(53);
}
