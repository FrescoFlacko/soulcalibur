/* @unit 8c0db380-8c0db460 -round=zero -speed */
/* Opening: the turning, flickering glow behind Nightmare. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

typedef struct {
    char pad_00[8];
    float rot_z;
    char pad_0C[0x18 - 0x0C];
    unsigned char blue, green, red, alpha;
    unsigned char offset_blue, offset_green, offset_red, offset_alpha;
    char pad_20[0x98 - 0x20];
    float phase;
    char pad_9C[0xAC - 0x9C];
    float spin;
} GlowWork;

extern float rand_lfsr_unit(void);
extern float math_floor(float x);

void opening_animate_nightmare_glow_task(void)
{
    GlowWork *w = (GlowWork *)g_task_current_work;
    float bright, excess;

    w->rot_z += 0.888f;
    w->phase += rand_lfsr_unit() * 0.5f;
    w->phase -= math_floor(w->phase);
    bright = (math_sin_turns(w->phase) + 1.0f) * 48.0f + 192.0f;
    if (bright > SC_COLOR_MAX_F) {
        excess = bright - SC_COLOR_MAX_F;
        bright = SC_COLOR_MAX_F;
    } else {
        excess = 0.0f;
    }
    w->red = w->green = w->blue = (int)bright;
    w->offset_red = w->offset_green = w->offset_blue = (int)excess;
}
