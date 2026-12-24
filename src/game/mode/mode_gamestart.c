/* @unit 8c0339c0-8c033b00 -round=zero -speed */
/* Mode GAMESTART: the main menu, left for the title after a minute without input. */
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
        g_system.unk_00F4 = mode;                         \
        g_start_prompt_text = g_start_prompt_texts[mode]; \
    }

extern int g_gamestart_idle_frames;
extern void input_set_soft_reset_enabled();
extern void fade_start();
extern void menu_main_start(void);
extern void mode_change();
extern int menu_main_update(void);

#define ENTRY_FADE_FRAMES 1000
#define IDLE_FRAMES 3600
#define FADE_FRAMES 40

void mode_gamestart_init(void)
{
    System *sys;

    input_set_soft_reset_enabled(-1);
    sys = &g_system;
    SET_SYS_MODE(-1);
    g_gamestart_idle_frames = 0;
    if (sys->previous_main_mode != SC_MODE_TITLE) {
        switch (sys->mode_time) {
        case 0:
            fade_start(SC_FADE_CLAMP_FROM_BLACK, ENTRY_FADE_FRAMES);
            break;
        case 2:
            menu_main_start();
            mode_change(SC_MODE_GAME_START);
            break;
        }
    } else {
        menu_main_start();
        mode_change(SC_MODE_GAME_START);
    }
}

typedef struct {
    short held;
    short pressed;
} Buttons;
extern Buttons g_system_pad_merged[];

void mode_gamestart_update(void)
{
    if (g_system_pad_merged[0].pressed)
        g_gamestart_idle_frames = 0;
    if (++g_gamestart_idle_frames > IDLE_FRAMES) {
        fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
        mode_change(SC_MODE_TITLE_INIT);
        return;
    }
    if (menu_main_update())
        mode_change(g_system.return_mode);
}
