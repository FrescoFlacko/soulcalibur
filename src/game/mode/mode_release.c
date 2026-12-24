/* @unit 8c0335c0-8c033640 -round=zero -speed */
/* Mode RELEASE: frees everything, then enters the return mode. Also the Namco logo mode. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern System g_system;
extern float g_start_prompt_text;
extern unsigned char g_start_prompt_texts[];
#define SET_SYS_MODE(n)                                   \
    {                                                     \
        int mode = (n);                                   \
        sys->unk_00F4 = mode;                             \
        g_start_prompt_text = g_start_prompt_texts[mode]; \
    }
#define SET_MODE(n)                                       \
    {                                                     \
        int mode = (n);                                   \
        g_system.start_prompt = mode;                     \
        g_start_prompt_text = g_start_prompt_texts[mode]; \
    }
extern void save_release_run(void);
extern void mode_namco_logo_start(void);
extern void mode_change();
extern int mode_namco_logo_update(void);

void mode_release_update(void)
{
    save_release_run();
}

void mode_namco_init(void)
{
    mode_namco_logo_start();
    SET_MODE(2);
    mode_change(SC_MODE_NAMCO_LOGO);
}

void mode_namco_update(void)
{
    if (mode_namco_logo_update())
        mode_change(SC_MODE_ENBU_INIT);
}

void mode_titlelogo_init_stub(void)
{
}

void mode_titlelogo_update_stub(void)
{
}
