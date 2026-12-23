/* @unit 8c013e20-8c013e80 -round=zero -speed */
#include "game/fighter.h"

extern int g_system_effects_on;
extern struct { char pad_00000[0x7AFE0]; int effect_pool; } *g_work_ram;
extern int *g_effect_pool;
extern void effect_pool_init(void);
extern void effect_pool_disable(void);

void effect_set_pool_active(int mode)
{
    g_system_effects_on = mode;
    switch (mode) {
    case 1:
        g_effect_pool = &g_work_ram->effect_pool;
        effect_pool_init();
        break;
    case -1:
        break;
    case 0:
        effect_pool_disable();
        g_effect_pool = 0;
        break;
    }
}
