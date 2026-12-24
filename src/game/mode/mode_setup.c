/* @unit 8c0332a0-8c0335c0 -round=zero -speed */
/* The modes of start-up: SETUP, RESET, AUTOLOAD and AUTOSAVE. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern System g_system;
extern float g_start_prompt_text;
extern unsigned char g_start_prompt_texts[];
#define SET_SYS_MODE(n)                                   \
    {                                                     \
        int mode = (n);                                   \
        sys->start_prompt = mode;                         \
        g_start_prompt_text = g_start_prompt_texts[mode]; \
    }
#define SET_MODE(n)                                       \
    {                                                     \
        int mode = (n);                                   \
        g_system.start_prompt = mode;                     \
        g_start_prompt_text = g_start_prompt_texts[mode]; \
    }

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
    mode_change(SC_MODE_SETUP_INIT);
    SET_MODE(-1);
    enbu_init_order();
    g_system.attract_count = 0;
}

#define ATTRACT_FADE_FRAMES 30
#define MOST_COMMON_DATA 0x1dac00
#define ERROR_COMMON_DATA_TOO_BIG 3
#define AUTOLOAD_FADE_FRAMES 20

void mode_change_to_attract(void)
{
    int next_mode;
    input_set_soft_reset_enabled(1);
    game_reset_session();
    if ((g_system.attract_count++) & 1)
        next_mode = SC_MODE_NAMCO_LOGO_INIT;
    else
        next_mode = SC_MODE_OPENING_INIT;
    input_set_soft_reset_enabled(-1);
    mode_change(next_mode);
    fade_start(SC_FADE_FROM_BLACK, ATTRACT_FADE_FRAMES);
}

void mode_setup_init(void)
{
    input_set_soft_reset_enabled(1);
    SET_MODE(-1);
    game_load_common_data_start();
    mode_change(SC_MODE_SETUP);
}

void mode_setup_update(void)
{
    if (game_load_common_data_update()) {
        System *sys;

        mode_change(SC_MODE_AUTOLOAD_INIT);
        sys = &g_system;
        if (sys->common_data_end > MOST_COMMON_DATA)
            sys->load_error = ERROR_COMMON_DATA_TOO_BIG;
    }
}

void mode_reset_init(void)
{
    screen_set_visible(1);
    game_reset_scene(0);
    SET_MODE(-1);
    mode_change(SC_MODE_RESET);
}

void mode_reset_update(void)
{
    System *sys = &g_system;

    if (sys->mode_time > 2) {
        game_reset_scene(g_reset_target);
        if (sys->settings_changed) {
            SET_SYS_MODE(-1);
            mode_return_to_scene(sys->mode);
            mode_change(SC_MODE_RELEASE_INIT);
        }
    }
}

void mode_autoload_init(void)
{
    save_autoload_start();
    SET_MODE(-1);
    fade_start(SC_FADE_FROM_BLACK, AUTOLOAD_FADE_FRAMES);
    mode_change(SC_MODE_AUTOLOAD);
}

void mode_autoload_update(void)
{
    if (save_autoload_run()) {
        mode_change_to_attract();
        if (g_autoload_size) {
            mode_return_to_scene(g_system.mode);
            mode_change(SC_MODE_RELEASE_INIT);
        }
    }
}

void mode_autosave_init(void)
{
    save_autosave_start();
    mode_change(SC_MODE_AUTOSAVE);
}

void mode_autosave_update(void)
{
    if (save_autosave_run()) {
        System *sys;

        if (g_autoload_size) {
            mode_change(SC_MODE_RELEASE_INIT);
            return;
        }
        sys = &g_system;
        mode_change(sys->return_mode);
        game_reset_session();
        switch (sys->mode) {
        case SC_MODE_TITLE_INIT:
            menu_prepare_title();
            break;
        case SC_MODE_GAME_START_INIT:
            sys->play_kind = SC_PLAY_MENU;
            break;
        }
        input_set_soft_reset_enabled(1);
    }
}

void mode_release_init(void)
{
    save_release_start();
    mode_change(SC_MODE_RELEASE);
}
