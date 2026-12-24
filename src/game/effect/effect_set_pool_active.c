/* @unit 8c013e20-8c013e80 -round=zero -speed */
/* Turns the effect pool on or off. */
#include "game/fighter.h"

#define POOL_ON 1
#define POOL_OFF 0
#define POOL_KEEP -1 /* only changes the flag */

extern int g_system_effects_on;
extern struct {
    char pad_00000[0x7AFE0];
    int effect_pool;
} * g_work_ram;
extern int *g_effect_pool;
extern void effect_pool_init(void);
extern void effect_pool_disable(void);

void effect_set_pool_active(int mode)
{
    g_system_effects_on = mode;
    switch (mode) {
    case POOL_ON:
        g_effect_pool = &g_work_ram->effect_pool;
        effect_pool_init();
        break;
    case POOL_KEEP:
        break;
    case POOL_OFF:
        effect_pool_disable();
        g_effect_pool = 0;
        break;
    }
}
