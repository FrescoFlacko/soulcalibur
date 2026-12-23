/* @unit 8c0338e0-8c0339c0 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern Fighter g_fighters[2];
extern float g_start_prompt_text;
extern unsigned char g_start_prompt_texts[];
#define SET_SYS_MODE(n) { int mode = (n); sys->start_prompt = mode; g_start_prompt_text = g_start_prompt_texts[mode]; }
#define SET_MODE(n) { int mode = (n); g_system.unk_00F4 = mode; g_start_prompt_text = g_start_prompt_texts[mode]; }
extern void menu_title_start(void);
extern void mode_change();
extern int menu_title_update(void);
extern void demo_pick_fighters(void);
extern void fighter_invalidate_loaded_files();

void mode_title_init(void)
{
    System *sys = &g_system;

    SET_SYS_MODE(1);
    g_start_prompt_text = 21.0f;
    menu_title_start();
    mode_change(9);
    if (sys->build_type == 15) {
        SET_SYS_MODE(-1);
    }
}

void mode_title_update(void)
{
    if (menu_title_update()) {
        demo_pick_fighters();
        fighter_invalidate_loaded_files(&g_fighters[0]);
        fighter_invalidate_loaded_files(&g_fighters[1]);
        if (g_system.build_type == 15)
            mode_change(22);
    }
}
