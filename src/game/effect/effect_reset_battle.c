/* @unit 8c013e80-8c013f00 -round=zero -speed */
/* Clears what a fight leaves behind: brightness, flash, vibration, effects and subtitles. */
#include "game/fighter.h"

extern Fighter g_fighters[2];
typedef struct {
    char pad_0000[0x2F4];
    float brightness;
    char pad_2F8[0xC];
    float scene_brightness;
} ViewState;
extern ViewState g_system;
extern void flash_light_reset(void);
extern void vibration_cancel(Fighter *obj);
extern void effect_pool_init(void);
extern void subtitle_clear(void);

void effect_reset_battle(void)
{
    g_system.scene_brightness = g_system.brightness = 1.0f;
    g_fighters[0].dim_state = 0;
    g_fighters[0].dim_target = 0.0f;
    g_fighters[0].dim_level = 0.0f;
    g_fighters[1].dim_state = 0;
    g_fighters[1].dim_target = 0.0f;
    g_fighters[1].dim_level = 0.0f;
    flash_light_reset();
    vibration_cancel(&g_fighters[0]);
    vibration_cancel(&g_fighters[1]);
    effect_pool_init();
    subtitle_clear();
}

void noop_stub_hit_resolve(void)
{
}
